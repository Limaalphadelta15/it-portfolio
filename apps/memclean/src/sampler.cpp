#include "sampler.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QRegularExpression>
#include <unistd.h>

namespace {

QByteArray readAll(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return file.readAll();
}

qint64 readNumber(const QString &path, qint64 fallback = 0) {
    bool ok = false;
    const qint64 value = readAll(path).trimmed().toLongLong(&ok);
    return ok ? value : fallback;
}

// Reverse-DNS ids (org.telegram.desktop, org.kde.kdeconnect.daemon) name the
// app in their last segment that isn't a generic word.
QString lastUsefulSegment(const QString &id) {
    if (id.count('.') < 2)
        return id;
    QStringList parts = id.split('.');
    static const QStringList generic{"desktop", "daemon", "app", "application", "registry"};
    while (parts.size() > 1 && generic.contains(parts.last().toLower()))
        parts.removeLast();
    return parts.last();
}

} // namespace

Sampler::Sampler(const QString &appSlice, const QString &proc, const QString &powerSupply)
    : m_appSlice(appSlice.isEmpty() ? findAppSlice(proc) : appSlice), m_proc(proc), m_power(powerSupply) {}

// The user's systemd manager owns user@UID.service/app.slice; find it from our
// own cgroup rather than assuming the UID or the layout.
QString Sampler::findAppSlice(const QString &proc, const QString &cgroupMount) {
    const QString self = QString::fromUtf8(readAll(proc + "/self/cgroup"));
    static const QRegularExpression manager(R"(^0::(.*/user@\d+\.service))", QRegularExpression::MultilineOption);
    const auto match = manager.match(self);
    if (match.hasMatch())
        return cgroupMount + match.captured(1) + "/app.slice";
    return cgroupMount + QString("/user.slice/user-%1.slice/user@%1.service/app.slice").arg(getuid());
}

QString Sampler::unescapeUnit(const QString &unit) {
    QString out;
    for (int i = 0; i < unit.size(); ++i) {
        if (unit[i] == '\\' && i + 3 < unit.size() && unit[i + 1] == 'x') {
            bool ok = false;
            const int code = unit.mid(i + 2, 2).toInt(&ok, 16);
            if (ok) {
                out += QChar(code);
                i += 3;
                continue;
            }
        }
        out += unit[i];
    }
    return out;
}

qint64 Sampler::readKey(const QString &text, const QString &key) {
    const QRegularExpression expression("^" + QRegularExpression::escape(key) + R"([:\s]+(\d+))",
                                        QRegularExpression::MultilineOption);
    const auto match = expression.match(text);
    return match.hasMatch() ? match.captured(1).toLongLong() : 0;
}

// Names people know, for commands and identifiers that are not.
QString Sampler::prettyName(const QString &raw) {
    static const QHash<QString, QString> known{
        {"claude-desktop", "Claude"}, {"claude", "Claude"}, {"1password", "1Password"},
        {"chromium", "Chromium"}, {"chrome", "Chrome"}, {"firefox", "Firefox"}, {"telegram-desktop", "Telegram"},
        {"telegram-deskto", "Telegram"}, {"spotify", "Spotify"}, {"code", "VS Code"}, {"cursor", "Cursor"},
        {"obsidian", "Obsidian"}, {"kdeconnectd", "KDE Connect"}, {"superwhisper", "Superwhisper"},
        {"discord", "Discord"}, {"nautilus", "Files"}, {"perplexity", "Perplexity"}, {"kitty", "Kitty"},
        {"alacritty", "Alacritty"}, {"ghostty", "Ghostty"}, {"nvim", "Neovim"}, {"mpv", "mpv"},
        {"virt-manager", "Virt Manager"}, {"rustdesk", "RustDesk"}, {"anydesk", "AnyDesk"},
        {"iptvnator", "IPTVnator"}, {"steam", "Steam"}, {"signal-desktop", "Signal"}, {"slack", "Slack"},
        {"libreoffice", "LibreOffice"}, {"gimp", "GIMP"}, {"obs", "OBS Studio"}, {"memclean", "Memclean"},
        {"udiskie", "udiskie"}, {"fcitx5", "Fcitx5"}, {"at-spi2-registr", "Accessibility bus"},
        {"xdg-desktop-portal-gtk", "Portal (GTK)"}, {"xdg-desktop-por", "Portal (GTK)"},
        {"onepassword", "1Password"}, {"kdeconnect", "KDE Connect"}, {"atspi", "Accessibility bus"},
        {"telegram", "Telegram"}, {"whatsapp", "WhatsApp"}, {"youtube", "YouTube"}, {"github", "GitHub"},
        {"chatgpt", "ChatGPT"}, {"hey", "HEY"}, {"x", "X"}, {"zoom", "Zoom"},
        {"zen-bin", "Zen Browser"}, {"zen", "Zen Browser"}, {"steamwebhelper", "Steam"}, {"dconf", "dconf"},
        {"dconf-service", "dconf"}, {"gnome-keyring-d", "Keyring"}, {"gnome-keyring-daemon", "Keyring"},
    };
    const QString key = raw.toLower();
    if (known.contains(key))
        return known.value(key);
    if (raw.isEmpty())
        return raw;
    return raw[0].toUpper() + raw.mid(1);
}

// app-Hyprland-claude\x2ddesktop-ae663184.scope -> Claude
// app-com.anthropic.Claude-396004.scope         -> Claude
// app-org.kde.kdeconnect.daemon@autostart.service -> KDE Connect (via kdeconnect)
// kitty-413610-0.scope                          -> Kitty
// superwhisper.service                          -> Superwhisper
QString Sampler::nameFromUnit(const QString &escapedUnit) {
    QString unit = unescapeUnit(escapedUnit);
    unit.remove(QRegularExpression(R"(\.(scope|service|slice)$)"));
    unit.remove(QRegularExpression(R"(@.*$)"));
    if (unit.startsWith("dbus-:")) // dbus-:1.24-org.a11y.atspi.Registry
        unit = unit.section('-', 2);
    if (unit.startsWith("app-")) {
        unit = unit.mid(4);
        // A launcher prefix such as Hyprland- or flatpak-.
        static const QRegularExpression launcher(R"(^(Hyprland|flatpak|gnome|kde|uwsm|niri|sway)-)");
        unit.remove(launcher);
    }
    // Trailing invocation ids: -ae663184, -396004, -413610-0.
    static const QRegularExpression suffix(R"((-[0-9a-f]{8}|-\d+(-\d+)?)$)");
    unit.remove(suffix);
    unit = lastUsefulSegment(unit);
    return prettyName(unit);
}

// Omarchy web apps are Chromium windows classed chrome-web.whatsapp.com__-Default.
QString Sampler::nameFromWindowClass(const QString &windowClass) {
    static const QRegularExpression webapp(R"(^(?:chrome|brave|msedge)-([^_]+)__)");
    const auto match = webapp.match(windowClass);
    if (match.hasMatch()) {
        QStringList labels = match.captured(1).split('.');
        static const QStringList prefixes{"www", "web", "app", "m", "chat", "open"};
        while (labels.size() > 2 && prefixes.contains(labels.first()))
            labels.removeFirst();
        return prettyName(labels.first());
    }
    return prettyName(lastUsefulSegment(windowClass));
}

QList<AppSample> Sampler::apps() const {
    QList<AppSample> out;
    collect(m_appSlice, out);
    return out;
}

void Sampler::collect(const QString &directory, QList<AppSample> &out) const {
    const QDir dir(directory);
    for (const QString &child : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QString path = dir.filePath(child);
        if (child.endsWith(".slice")) {
            collect(path, out);
            continue;
        }
        // A unit's own leaf processes, plus any nested cgroups it made.
        QList<int> pids;
        const auto addPids = [&](const QString &cgroup) {
            for (const auto &line : readAll(cgroup + "/cgroup.procs").split('\n'))
                if (const int pid = line.toInt(); pid > 0)
                    pids << pid;
        };
        addPids(path);
        QDir nested(path);
        for (const QString &sub : nested.entryList(QDir::Dirs | QDir::NoDotAndDotDot))
            addPids(nested.filePath(sub));
        if (pids.isEmpty())
            continue;

        AppSample app;
        app.path = path;
        app.unit = unescapeUnit(child);
        app.pids = pids;
        app.memory = readNumber(path + "/memory.current");
        app.swap = readNumber(path + "/memory.swap.current");
        app.cpuUsec = readKey(QString::fromUtf8(readAll(path + "/cpu.stat")), "usage_usec");
        app.frozen = readKey(QString::fromUtf8(readAll(path + "/cgroup.events")), "frozen") == 1;
        app.service = child.endsWith(".service") && !child.contains("@autostart") && !child.startsWith("app-");

        // The largest process names the app better than a launcher would
        // (gtk-launch, xdg-terminal-exec, a shell).
        qint64 biggest = -1;
        for (int pid : pids) {
            const auto statm = readAll(m_proc + QString("/%1/statm").arg(pid)).split(' ');
            const qint64 resident = statm.size() > 1 ? statm[1].toLongLong() : 0;
            if (resident > biggest) {
                biggest = resident;
                app.mainComm = QString::fromUtf8(readAll(m_proc + QString("/%1/comm").arg(pid))).trimmed();
            }
        }

        static const QRegularExpression terminalTab(R"(^kitty-\d+-\d+\.scope$)");
        static const QStringList launchers{"gtk-launch", "xdg-terminal-exec", "Xdg-terminal-exec", "Gtk-launch"};
        const QString fromUnit = nameFromUnit(child);
        if (terminalTab.match(child).hasMatch())
            app.name = QString("Kitty · %1").arg(app.mainComm);
        else if (launchers.contains(fromUnit) && !app.mainComm.isEmpty())
            app.name = prettyName(app.mainComm);
        else
            app.name = fromUnit;
        out << app;
    }
}

QString Sampler::cgroupOf(int pid) const {
    const QString text = QString::fromUtf8(readAll(m_proc + QString("/%1/cgroup").arg(pid)));
    static const QRegularExpression unified(R"(^0::(.*)$)", QRegularExpression::MultilineOption);
    const auto match = unified.match(text);
    if (!match.hasMatch())
        return {};
    // The app.slice path is /sys/fs/cgroup/<cgroup path>; keep the same mount.
    const int at = m_appSlice.indexOf("/user.slice/");
    const QString mount = at >= 0 ? m_appSlice.left(at) : "/sys/fs/cgroup";
    return mount + match.captured(1);
}

SystemSample Sampler::system() const {
    SystemSample s;
    const QString meminfo = QString::fromUtf8(readAll(m_proc + "/meminfo"));
    s.memTotal = readKey(meminfo, "MemTotal") * 1024;
    s.memAvailable = readKey(meminfo, "MemAvailable") * 1024;
    s.swapTotal = readKey(meminfo, "SwapTotal") * 1024;
    s.swapFree = readKey(meminfo, "SwapFree") * 1024;

    // cpu  user nice system idle iowait irq softirq steal
    const QList<QByteArray> cpu = readAll(m_proc + "/stat").split('\n').value(0).simplified().split(' ');
    for (int i = 1; i < cpu.size() && i <= 8; ++i) {
        const qint64 value = cpu[i].toLongLong();
        s.cpuTotal += value;
        if (i != 4 && i != 5)
            s.cpuBusy += value;
    }

    static const QRegularExpression psi(R"(^some avg10=([\d.]+))", QRegularExpression::MultilineOption);
    const auto pressure = psi.match(QString::fromUtf8(readAll(m_proc + "/pressure/memory")));
    s.memoryPressure = pressure.hasMatch() ? pressure.captured(1).toDouble() : 0;

    const QDir power(m_power);
    for (const QString &supply : power.entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::System)) {
        const QString base = power.filePath(supply);
        const QString type = QString::fromUtf8(readAll(base + "/type")).trimmed();
        // Mice and headsets report "scope: Device"; only the laptop's own counts.
        const QString scope = QString::fromUtf8(readAll(base + "/scope")).trimmed();
        if (type != "Battery" || scope == "Device" || !QFileInfo::exists(base + "/capacity"))
            continue;
        s.hasBattery = true;
        s.batteryPercent = int(readNumber(base + "/capacity", -1));
        s.onBattery = QString::fromUtf8(readAll(base + "/status")).trimmed() == "Discharging";
        // Some batteries report power, others current; both in micro units.
        double watts = readNumber(base + "/power_now") / 1e6;
        if (watts <= 0)
            watts = readNumber(base + "/current_now") / 1e6 * readNumber(base + "/voltage_now") / 1e6;
        double energy = readNumber(base + "/energy_now") / 1e6;
        if (energy <= 0)
            energy = readNumber(base + "/charge_now") / 1e6 * readNumber(base + "/voltage_now") / 1e6;
        s.watts = s.onBattery ? watts : 0;
        s.energyWh = energy;
        break;
    }
    return s;
}

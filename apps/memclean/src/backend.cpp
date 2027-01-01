#include "backend.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QStandardPaths>
#include <QtConcurrent/QtConcurrent>
#include <algorithm>
#include <cerrno>
#include <fcntl.h>
#include <signal.h>
#include <unistd.h>

namespace {

constexpr int kTickMs = 2000;
constexpr int kHistory = 90;                 // three minutes of samples
constexpr double kRunawayCpu = 30;           // percent of one core
constexpr qint64 kRunawayAfter = 120000;     // sustained for two minutes
constexpr qint64 kBackgroundAfter = 180000;  // unfocused for three minutes
constexpr qint64 kRenotify = 30 * 60000;
constexpr double kPressureHigh = 10;         // PSI some avg10, percent
constexpr int kLowBattery = 25;

void push(QVariantList &history, double value) {
    history << value;
    while (history.size() > kHistory)
        history.removeFirst();
}

qint64 readCurrent(const QString &path) {
    QFile file(path + "/memory.current");
    return file.open(QIODevice::ReadOnly) ? file.readAll().trimmed().toLongLong() : 0;
}

} // namespace

Backend::Backend(Sampler sampler, const QString &settingsFile, bool desktop, QObject *parent)
    : QObject(parent),
      m_sampler(std::move(sampler)),
      m_settings(settingsFile.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) +
                                              "/memclean/settings.ini"
                                        : settingsFile,
                 QSettings::IniFormat),
      m_desktop(desktop) {
    m_uptime.start();
    m_clock = [this] { return m_uptime.elapsed(); };
    m_autopilot = std::clamp(m_settings.value("autopilot", int(Advise)).toInt(), 0, 2);
    m_sortKey = m_settings.value("sort", "impact").toString();
    m_ownCgroup = m_sampler.cgroupOf(getpid());

    if (m_desktop) {
        connect(&m_hyprctl, &QProcess::finished, this, [this] { readWindows(m_hyprctl.readAllStandardOutput()); });
        connect(&m_profileProcess, &QProcess::finished, this, [this](int code) {
            const QString profile = QString::fromUtf8(m_profileProcess.readAllStandardOutput()).trimmed();
            if (code == 0 && !profile.isEmpty() && profile != m_powerProfile) {
                m_powerProfile = profile;
                emit powerProfileChanged();
            }
        });
        connectEvents();
        refreshWindows();
        refreshPowerProfile();
        m_timer.setInterval(kTickMs);
        connect(&m_timer, &QTimer::timeout, this, &Backend::refresh);
        m_timer.start();
    }
    refresh();
}

Backend::~Backend() {
    for (QProcess *process : {&m_hyprctl, &m_profileProcess})
        if (process->state() != QProcess::NotRunning) {
            process->kill();
            process->waitForFinished(500);
        }
}

// Energy impact, like a battery meter's: CPU dominates what an app costs, and
// memory it holds costs a little (it keeps RAM refreshed and others swapping).
double Backend::impact(double cpuPercentOfCore, qint64 memoryBytes) {
    return cpuPercentOfCore + 2.0 * double(memoryBytes) / (1024.0 * 1024 * 1024);
}

double Backend::minutesLeft(double energyWh, double watts) {
    return watts > 0.1 ? energyWh / watts * 60 : -1;
}

// Terminals hold shells and agents (this very app may be one of them), and
// services are the desktop's plumbing; neither should be closed by a sweep.
bool Backend::defaultProtected(const AppSample &app) {
    if (app.service)
        return true;
    static const QStringList keep{"Kitty", "Alacritty", "Ghostty", "Foot", "Wezterm", "Konsole",
                                  "1Password", "Memclean", "Superwhisper", "Keyring", "Fcitx5"};
    for (const auto &name : keep)
        if (app.name.startsWith(name, Qt::CaseInsensitive))
            return true;
    return false;
}

const AppSample *Backend::find(const QString &id) const {
    for (const auto &app : m_apps)
        if (app.path == id)
            return &app;
    return nullptr;
}

QString Backend::appName(const QString &id) const {
    const AppSample *app = find(id);
    return app ? app->name : QFileInfo(id).fileName();
}

bool Backend::isProtected(const QString &id) const {
    const AppSample *app = find(id);
    if (!app)
        return true;
    if (!m_ownCgroup.isEmpty() && (m_ownCgroup == id || m_ownCgroup.startsWith(id + "/")))
        return true;
    const QVariant stored = m_settings.value("protect/" + app->name);
    return stored.isValid() ? stored.toBool() : defaultProtected(*app);
}

bool Backend::isBackground(const QString &id) const {
    if (id == m_focused)
        return false;
    const Track track = m_tracks.value(id);
    return track.lastFocus == 0 || now() - track.lastFocus > kBackgroundAfter;
}

void Backend::setFocused(const QString &id) {
    m_focused = id;
    if (id.isEmpty())
        return;
    m_tracks[id].lastFocus = now();
    // Focusing a frozen app wakes it, so freezing never strands a window.
    if (const AppSample *app = find(id); app && app->frozen) {
        setFrozen(id, false);
        addLog(tr("Woke %1 because you switched to it").arg(app->name));
    }
}

void Backend::refresh() {
    sample();
    buildRows();
    emit sampled();
}

void Backend::sample() {
    const SystemSample s = m_sampler.system();
    QList<AppSample> apps = m_sampler.apps();

    m_error.clear();
    if (!QFileInfo::exists(m_sampler.appSlice()))
        m_error = tr("Can't find your apps' cgroups at %1. Memclean needs systemd's unified cgroup hierarchy.")
                      .arg(m_sampler.appSlice());

    const qint64 ticks = sysconf(_SC_CLK_TCK) > 0 ? sysconf(_SC_CLK_TCK) : 100;
    const double elapsedUsec = m_haveLast ? double(s.cpuTotal - m_last.cpuTotal) * 1e6 / ticks /
                                                std::max<long>(1, sysconf(_SC_NPROCESSORS_ONLN))
                                          : 0;
    const double busyUsec = m_haveLast ? double(s.cpuBusy - m_last.cpuBusy) * 1e6 / ticks : 0;
    const double cpuPercent = m_haveLast && s.cpuTotal > m_last.cpuTotal
                                  ? 100.0 * double(s.cpuBusy - m_last.cpuBusy) / double(s.cpuTotal - m_last.cpuTotal)
                                  : 0;

    // The drain no app causes (screen, Wi-Fi, idle chips) is about the
    // lowest draw seen; what's above it is shared out by CPU time.
    if (s.onBattery && s.watts > 0)
        m_baselineWatts = m_baselineWatts < 0 ? s.watts * 0.6 : std::min(m_baselineWatts, s.watts);
    const double dynamicWatts = s.onBattery && s.watts > 0 ? std::max(0.0, s.watts - std::max(0.0, m_baselineWatts)) : 0;

    for (auto &app : apps)
        if (m_windowNames.contains(app.path))
            app.name = m_windowNames.value(app.path);

    QSet<QString> seen;
    for (const auto &app : apps) {
        seen.insert(app.path);
        Track &track = m_tracks[app.path];
        if (track.lastCpuUsec >= 0 && elapsedUsec > 0) {
            const double used = std::max<qint64>(0, app.cpuUsec - track.lastCpuUsec);
            const double percent = 100.0 * used / elapsedUsec;
            // Smooth over a few samples so a single burst doesn't reorder the list.
            track.cpu = track.cpu * 0.5 + percent * 0.5;
            track.watts = busyUsec > 0 ? dynamicWatts * std::min(1.0, used / busyUsec) : 0;
        }
        track.lastCpuUsec = app.cpuUsec;
    }
    for (auto it = m_tracks.begin(); it != m_tracks.end();)
        it = seen.contains(it.key()) ? std::next(it) : m_tracks.erase(it);

    m_apps = apps;
    if (!m_focused.isEmpty())
        m_tracks[m_focused].lastFocus = now();

    const double usedPercent = s.memTotal > 0 ? 100.0 * double(s.memTotal - s.memAvailable) / double(s.memTotal) : 0;
    push(m_memoryHistory, usedPercent);
    push(m_cpuHistory, cpuPercent);
    push(m_powerHistory, s.watts);

    m_system = {
        {"memTotal", double(s.memTotal)},
        {"memUsed", double(s.memTotal - s.memAvailable)},
        {"memPercent", usedPercent},
        {"swapUsed", double(s.swapTotal - s.swapFree)},
        {"swapTotal", double(s.swapTotal)},
        {"cpuPercent", cpuPercent},
        {"pressure", s.memoryPressure},
        {"hasBattery", s.hasBattery},
        {"onBattery", s.onBattery},
        {"battery", s.batteryPercent},
        {"watts", s.watts},
        {"minutesLeft", s.onBattery ? minutesLeft(s.energyWh, s.watts) : -1.0},
        {"cores", int(sysconf(_SC_NPROCESSORS_ONLN))},
    };

    if (m_haveLast && m_autopilot != Off)
        runAutopilot(s);
    m_wasOnBattery = s.onBattery;
    m_last = s;
    m_haveLast = true;

    if (m_desktop)
        refreshWindows();
}

void Backend::buildRows() {
    struct Row { QVariantMap map; double impact; double memory; };
    QList<Row> rows;
    const SystemSample &s = m_last;
    const double drain = s.watts;
    for (const auto &app : m_apps) {
        const Track track = m_tracks.value(app.path);
        const auto windows = m_windows.value(app.path);
        const double score = impact(track.cpu, app.memory);
        const bool stuck = track.closeAsked > 0 && now() - track.closeAsked > 8000;
        QString title = windows.isEmpty() ? QString() : windows.first().title;
        const int cores = std::max<long>(1, sysconf(_SC_NPROCESSORS_ONLN));
        rows << Row{QVariantMap{
                        {"id", app.path},
                        {"name", app.name},
                        {"detail", title.isEmpty() ? app.mainComm : title},
                        {"memory", double(app.memory)},
                        {"swap", double(app.swap)},
                        {"cpu", track.cpu / cores},
                        {"watts", track.watts},
                        {"gainMinutes", s.onBattery && drain - track.watts > 0.5
                                            ? minutesLeft(s.energyWh, drain - track.watts) - minutesLeft(s.energyWh, drain)
                                            : 0.0},
                        {"impact", score},
                        {"processes", app.pids.size()},
                        {"windows", windows.size()},
                        {"frozen", app.frozen},
                        {"protected", isProtected(app.path)},
                        {"service", app.service},
                        {"focused", app.path == m_focused},
                        {"background", isBackground(app.path)},
                        {"closing", track.closeAsked > 0},
                        {"stuck", stuck},
                        {"runaway", track.hotSince > 0 && now() - track.hotSince > kRunawayAfter},
                    },
                    score, double(app.memory)};
    }
    const bool byMemory = m_sortKey == "memory";
    std::stable_sort(rows.begin(), rows.end(), [byMemory](const Row &a, const Row &b) {
        return byMemory ? a.memory > b.memory : a.impact > b.impact;
    });
    m_rows.clear();
    double maxImpact = 1, maxMemory = 1;
    for (const auto &row : rows) {
        maxImpact = std::max(maxImpact, row.impact);
        maxMemory = std::max(maxMemory, row.memory);
    }
    for (auto &row : rows) {
        row.map["impactShare"] = row.impact / maxImpact;
        row.map["memoryShare"] = row.memory / maxMemory;
        m_rows << row.map;
    }

    // One line saying the most useful thing to do right now.
    QVariantMap topMap;
    for (const auto &row : std::as_const(m_rows)) {
        const QVariantMap map = row.toMap();
        if (!map["protected"].toBool() && map["background"].toBool() && !map["frozen"].toBool()) {
            topMap = map;
            break;
        }
    }
    const QVariantMap *top = topMap.isEmpty() ? nullptr : &topMap;
    const double available = s.memTotal > 0 ? double(s.memAvailable) / double(s.memTotal) : 1;
    if (!m_error.isEmpty())
        m_insight = m_error;
    else if (top && (s.memoryPressure >= kPressureHigh || available < 0.1))
        m_insight = tr("Memory is tight. %1 is holding %2 in the background. Press Space to trim idle apps.")
                        .arg((*top)["name"].toString(), formatBytes((*top)["memory"].toDouble()));
    else if (top && s.onBattery && (*top)["watts"].toDouble() >= 0.5)
        m_insight = tr("Closing %1 would save about %2 W, roughly %3 more minutes of battery.")
                        .arg((*top)["name"].toString(),
                             QLocale().toString((*top)["watts"].toDouble(), 'f', 1),
                             QLocale().toString(qRound((*top)["gainMinutes"].toDouble())));
    else if (top && (*top)["cpu"].toDouble() * m_system["cores"].toInt() >= 20)
        m_insight = tr("%1 is busy in the background (%2% CPU). Press F to freeze it until you need it.")
                        .arg((*top)["name"].toString(), QLocale().toString((*top)["cpu"].toDouble(), 'f', 1));
    else if (s.onBattery && m_powerProfile == "performance")
        m_insight = tr("On battery in Performance mode. Space switches to Balanced.");
    else
        m_insight = tr("All calm. Nothing is wasting energy right now.");
}

QString Backend::formatBytes(double bytes) const {
    const QLocale locale;
    if (bytes >= 1024.0 * 1024 * 1024)
        return locale.toString(bytes / (1024.0 * 1024 * 1024), 'f', 1) + " GB";
    if (bytes >= 1024.0 * 1024)
        return locale.toString(qRound(bytes / (1024.0 * 1024))) + " MB";
    return locale.toString(qRound(bytes / 1024.0)) + " KB";
}

void Backend::addLog(const QString &text) {
    m_log.prepend(QVariantMap{{"time", QLocale().toString(QTime::currentTime(), QLocale::ShortFormat)}, {"text", text}});
    while (m_log.size() > 60)
        m_log.removeLast();
    emit logChanged();
}

void Backend::setAutopilot(int mode) {
    mode = std::clamp(mode, 0, 2);
    if (mode == m_autopilot)
        return;
    m_autopilot = mode;
    m_settings.setValue("autopilot", mode);
    emit autopilotChanged();
    addLog(mode == Off ? tr("Autopilot off") : mode == Advise ? tr("Autopilot advises: it notifies, you decide")
                                                              : tr("Autopilot acts: it freezes, trims, and saves power by itself"));
}

void Backend::setSortKey(const QString &key) {
    if (key == m_sortKey || (key != "impact" && key != "memory"))
        return;
    m_sortKey = key;
    m_settings.setValue("sort", key);
    emit sortKeyChanged();
    buildRows();
    emit sampled();
}

bool Backend::writeControl(const QString &id, const QString &file, const QByteArray &value) {
    QFile control(id + "/" + file);
    if (!control.open(QIODevice::WriteOnly) || control.write(value) != value.size()) {
        addLog(tr("Couldn't change %1: %2").arg(appName(id), control.errorString()));
        return false;
    }
    return true;
}

void Backend::setFrozen(const QString &id, bool frozen, bool automatic) {
    if (!writeControl(id, "cgroup.freeze", frozen ? "1" : "0"))
        return;
    m_tracks[id].autoFrozen = frozen && automatic;
    for (auto &app : m_apps)
        if (app.path == id)
            app.frozen = frozen;
}

void Backend::toggleFreeze(const QString &id) {
    const AppSample *app = find(id);
    if (!app)
        return;
    if (!app->frozen && id == m_ownCgroup) {
        addLog(tr("Memclean can't freeze itself"));
        return;
    }
    const bool freeze = !app->frozen;
    const QString name = app->name;
    setFrozen(id, freeze);
    addLog(freeze ? tr("Froze %1. It uses no CPU until you switch to it or press F again").arg(name)
                  : tr("Thawed %1").arg(name));
    buildRows();
    emit sampled();
}

// Closing asks first, the way the user would: Hyprland closes each window
// (so apps can ask about unsaved work), and windowless apps get SIGTERM.
void Backend::close(const QString &id) {
    const AppSample *app = find(id);
    if (!app)
        return;
    if (id == m_ownCgroup || m_ownCgroup.startsWith(id + "/")) {
        addLog(tr("%1 runs Memclean itself; press Q to quit instead").arg(app->name));
        return;
    }
    if (app->frozen)
        setFrozen(id, false);
    const auto windows = m_windows.value(id);
    if (m_desktop && !windows.isEmpty()) {
        for (const auto &window : windows)
            QProcess::startDetached("hyprctl", {"dispatch", "closewindow", "address:" + window.address});
    } else {
        for (int pid : app->pids)
            ::kill(pid, SIGTERM);
    }
    m_tracks[id].closeAsked = now();
    addLog(tr("Asked %1 to close").arg(app->name));
    buildRows();
    emit sampled();
}

void Backend::forceClose(const QString &id) {
    const AppSample *app = find(id);
    if (!app || id == m_ownCgroup || m_ownCgroup.startsWith(id + "/"))
        return;
    const QString name = app->name;
    if (writeControl(id, "cgroup.kill", "1"))
        addLog(tr("Force-closed %1").arg(name));
    refresh();
}

void Backend::toggleProtect(const QString &id) {
    const AppSample *app = find(id);
    if (!app)
        return;
    const bool protect = !isProtected(id);
    if (protect == defaultProtected(*app))
        m_settings.remove("protect/" + app->name);
    else
        m_settings.setValue("protect/" + app->name, protect);
    addLog(protect ? tr("%1 is protected: Autopilot and sweeps leave it alone").arg(app->name)
                   : tr("%1 is no longer protected").arg(app->name));
    buildRows();
    emit sampled();
}

QVariantList Backend::hogs() const {
    QVariantList out;
    for (const auto &row : m_rows) {
        const QVariantMap map = row.toMap();
        if (map["protected"].toBool() || map["focused"].toBool() || map["impact"].toDouble() < 1)
            continue;
        out << map;
        if (out.size() == 3)
            break;
    }
    return out;
}

void Backend::closeApps(const QStringList &ids) {
    for (const auto &id : ids)
        close(id);
}

void Backend::trim(const QString &id) {
    if (find(id))
        reclaim({id}, 0.5, true);
}

// memory.reclaim asks the kernel to push an app's coldest pages out of RAM,
// into compressed zram swap here, without the app noticing beyond a short
// fault if it touches them again. The write blocks while it works, so it
// runs off the UI thread.
void Backend::reclaim(const QStringList &ids, double fraction, bool announce) {
    if (m_busy || ids.isEmpty())
        return;
    m_busy = true;
    emit busyChanged();

    struct Job { QString id, name; qint64 target; };
    QList<Job> jobs;
    for (const auto &id : ids)
        if (const AppSample *app = find(id); app && !app->frozen)
            jobs << Job{id, app->name, qint64(double(app->memory) * fraction)};

    auto *watcher = new QFutureWatcher<QList<QPair<QString, qint64>>>(this);
    connect(watcher, &QFutureWatcherBase::finished, this, [this, watcher, announce] {
        const auto results = watcher->result();
        watcher->deleteLater();
        qint64 total = 0;
        for (const auto &[name, freed] : results) {
            total += freed;
            if (announce && results.size() == 1)
                addLog(tr("Trimmed %1: moved %2 of idle memory to compressed swap").arg(name, formatBytes(freed)));
        }
        if (results.size() > 1 || !announce)
            addLog(tr("Trimmed %n idle apps, freeing %1 of RAM", "", int(results.size())).arg(formatBytes(total)));
        m_busy = false;
        emit busyChanged();
        refresh();
    });
    watcher->setFuture(QtConcurrent::run([jobs] {
        QList<QPair<QString, qint64>> results;
        for (const auto &job : jobs) {
            if (job.target < 4 * 1024 * 1024)
                continue;
            const qint64 before = readCurrent(job.id);
            const QByteArray amount = QByteArray::number(job.target);
            const int fd = ::open(QFile::encodeName(job.id + "/memory.reclaim").constData(), O_WRONLY | O_CLOEXEC);
            if (fd >= 0) {
                // EAGAIN means it reclaimed less than asked, which is fine.
                (void)!::write(fd, amount.constData(), size_t(amount.size()));
                ::close(fd);
            }
            results << qMakePair(job.name, std::max<qint64>(0, before - readCurrent(job.id)));
        }
        return results;
    }));
}

// Space: trim every unprotected app you aren't using, and on battery leave
// Performance mode.
void Backend::optimise() {
    QStringList idle;
    for (const auto &app : std::as_const(m_apps))
        if (!isProtected(app.path) && isBackground(app.path) && !app.frozen)
            idle << app.path;
    if (m_last.onBattery && m_powerProfile == "performance")
        setPowerProfile("balanced", tr("you're on battery"));
    if (idle.isEmpty()) {
        addLog(tr("Nothing idle to trim right now"));
        return;
    }
    reclaim(idle, 0.4, false);
}

void Backend::runAutopilot(const SystemSample &s) {
    // Runaways: an app you haven't looked at for a while, burning CPU for minutes.
    for (const auto &app : std::as_const(m_apps)) {
        Track &track = m_tracks[app.path];
        const bool hot = !app.frozen && track.cpu >= kRunawayCpu && isBackground(app.path) && !isProtected(app.path);
        if (!hot) {
            track.hotSince = 0;
            continue;
        }
        if (track.hotSince == 0)
            track.hotSince = now();
        if (now() - track.hotSince < kRunawayAfter || (track.notified && now() - track.notified < kRenotify))
            continue;
        track.notified = now();
        const QString cpu = QLocale().toString(track.cpu, 'f', 0);
        if (m_autopilot == Act && m_windows.contains(app.path)) {
            setFrozen(app.path, true, true);
            addLog(tr("Autopilot froze %1: %2% of a core in the background for minutes").arg(app.name, cpu));
            notify(app.path, tr("Froze %1").arg(app.name),
                   tr("It was using %1% of a core in the background. Switch to it to wake it.").arg(cpu), false);
        } else {
            addLog(tr("%1 has used %2% of a core in the background for minutes").arg(app.name, cpu));
            notify(app.path, tr("%1 is draining power").arg(app.name),
                   tr("It has used %1% of a core in the background for minutes.").arg(cpu), true);
        }
    }

    // Memory pressure: tasks are stalling on memory.
    const double available = s.memTotal > 0 ? double(s.memAvailable) / double(s.memTotal) : 1;
    if (s.memoryPressure >= kPressureHigh || available < 0.08) {
        QStringList idle;
        QString biggest;
        qint64 biggestMemory = 0;
        for (const auto &app : std::as_const(m_apps))
            if (!isProtected(app.path) && isBackground(app.path) && !app.frozen) {
                idle << app.path;
                if (app.memory > biggestMemory) {
                    biggestMemory = app.memory;
                    biggest = app.path;
                }
            }
        if (m_autopilot == Act && !idle.isEmpty() && now() - m_lastTrim > 120000) {
            m_lastTrim = now();
            addLog(tr("Autopilot: memory is under pressure, trimming idle apps"));
            reclaim(idle, 0.4, false);
        } else if (m_autopilot == Advise && !biggest.isEmpty() && now() - m_lastPressureNote > 10 * 60000) {
            m_lastPressureNote = now();
            notify(biggest, tr("Memory is running low"),
                   tr("%1 holds %2 in the background.").arg(appName(biggest), formatBytes(double(biggestMemory))), true);
        }
    }

    // Power: leave Performance on battery, go to Power Saver when low, and put
    // back what you had when the charger returns.
    if (m_powerProfile.isEmpty())
        return;
    if (s.onBattery && !m_wasOnBattery) {
        m_profileBeforeBattery = m_powerProfile;
        if (m_powerProfile == "performance") {
            if (m_autopilot == Act)
                setPowerProfile("balanced", tr("you unplugged"));
            else
                notify({}, tr("Running on battery in Performance mode"), tr("Open Memclean and press Space to switch to Balanced."), false);
        }
    }
    if (s.onBattery && s.batteryPercent >= 0 && s.batteryPercent <= kLowBattery && m_powerProfile != "power-saver" &&
        m_autopilot == Act)
        setPowerProfile("power-saver", tr("battery is at %1%").arg(s.batteryPercent));
    if (!s.onBattery && m_wasOnBattery && m_autopilot == Act && !m_profileBeforeBattery.isEmpty() &&
        m_profileBeforeBattery != m_powerProfile) {
        setPowerProfile(m_profileBeforeBattery, tr("the charger is back"));
        m_profileBeforeBattery.clear();
    }
}

void Backend::notify(const QString &id, const QString &title, const QString &body, bool offerActions) {
    if (!m_desktop)
        return;
    QStringList args{"-a", "Memclean", "-i", "memclean"};
    if (offerActions && !id.isEmpty()) {
        args << "-A" << "freeze=" + tr("Freeze") << "-A" << "close=" + tr("Close");
    }
    args << title << body;
    auto *process = new QProcess(this);
    connect(process, &QProcess::finished, this, [this, process, id] {
        const QString action = QString::fromUtf8(process->readAllStandardOutput()).trimmed();
        process->deleteLater();
        if (action == "freeze" && find(id) && !find(id)->frozen)
            toggleFreeze(id);
        else if (action == "close")
            close(id);
    });
    process->start("notify-send", args);
}

void Backend::refreshPowerProfile() {
    if (m_profileProcess.state() == QProcess::NotRunning)
        m_profileProcess.start("powerprofilesctl", {"get"});
}

void Backend::setPowerProfile(const QString &profile, const QString &why) {
    if (QProcess::execute("powerprofilesctl", {"set", profile}) != 0) {
        addLog(tr("Couldn't switch the power profile to %1").arg(profile));
        return;
    }
    m_powerProfile = profile;
    emit powerProfileChanged();
    addLog(tr("Power profile set to %1 because %2").arg(profile, why));
}

void Backend::refreshWindows() {
    static int ticks = 0;
    if (++ticks % 5 == 0)
        refreshPowerProfile();
    if (m_hyprctl.state() == QProcess::NotRunning && !qEnvironmentVariableIsEmpty("HYPRLAND_INSTANCE_SIGNATURE"))
        m_hyprctl.start("hyprctl", {"-j", "clients"});
}

void Backend::readWindows(const QByteArray &json) {
    m_windows.clear();
    m_addressToApp.clear();
    QString focused;
    for (const auto &value : QJsonDocument::fromJson(json).array()) {
        const QJsonObject client = value.toObject();
        Window window{client["address"].toString(), client["class"].toString(), client["title"].toString(),
                      client["pid"].toInt()};
        const QString cgroup = m_sampler.cgroupOf(window.pid);
        for (const auto &app : std::as_const(m_apps)) {
            if (cgroup == app.path || cgroup.startsWith(app.path + "/")) {
                m_windows[app.path] << window;
                m_addressToApp.insert(window.address.toLower().remove("0x"), app.path);
                if (client["focusHistoryID"].toInt(-1) == 0)
                    focused = app.path;
                break;
            }
        }
    }
    // Window classes name apps better than unit names (web apps especially).
    m_windowNames.clear();
    for (auto &app : m_apps) {
        const auto windows = m_windows.value(app.path);
        if (!windows.isEmpty() && !windows.first().cls.isEmpty() && !app.name.startsWith("Kitty")) {
            app.name = Sampler::nameFromWindowClass(windows.first().cls);
            m_windowNames.insert(app.path, app.name);
        }
    }
    if (focused != m_focused)
        setFocused(focused);
}

// Hyprland's event socket says the moment focus moves, so a frozen app wakes
// before the user notices rather than on the next sample.
void Backend::connectEvents() {
    const QString path = qEnvironmentVariable("XDG_RUNTIME_DIR") + "/hypr/" +
                         qEnvironmentVariable("HYPRLAND_INSTANCE_SIGNATURE") + "/.socket2.sock";
    if (!QFileInfo::exists(path))
        return;
    connect(&m_events, &QLocalSocket::readyRead, this, &Backend::onEvent);
    m_events.connectToServer(path, QIODevice::ReadOnly);
}

void Backend::onEvent() {
    m_eventBuffer += m_events.readAll();
    int newline;
    bool changed = false;
    while ((newline = m_eventBuffer.indexOf('\n')) >= 0) {
        const QByteArray line = m_eventBuffer.left(newline);
        m_eventBuffer.remove(0, newline + 1);
        if (line.startsWith("activewindowv2>>")) {
            const QString address = QString::fromUtf8(line.mid(16)).toLower().remove("0x");
            const QString id = m_addressToApp.value(address);
            if (id != m_focused) {
                setFocused(id);
                changed = true;
            }
        } else if (line.startsWith("openwindow>>") || line.startsWith("closewindow>>")) {
            refreshWindows();
        }
    }
    if (changed) {
        buildRows();
        emit sampled();
    }
}

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>
#include <unistd.h>

#include "backend.h"
#include "sampler.h"
#include "theme.h"
#include "translator.h"

// A fake /sys/fs/cgroup, /proc, and power_supply tree, so the sampler and the
// backend run against known numbers instead of this machine.
class FakeSystem {
public:
    FakeSystem() {
        slice = dir.path() + "/cgroup/user.slice/user-1000.slice/user@1000.service/app.slice";
        proc = dir.path() + "/proc";
        power = dir.path() + "/power";
        write(proc + "/meminfo", "MemTotal: 8000000 kB\nMemAvailable: 2000000 kB\nSwapTotal: 1000 kB\nSwapFree: 1000 kB\n");
        write(proc + "/stat", "cpu  100 0 100 800 0 0 0 0 0 0\n");
        write(proc + "/pressure/memory", "some avg10=1.50 avg60=0.00 avg300=0.00 total=1\n");
        write(power + "/BAT0/type", "Battery\n");
        write(power + "/BAT0/capacity", "80\n");
        write(power + "/BAT0/status", "Discharging\n");
        write(power + "/BAT0/power_now", "10000000\n");
        write(power + "/BAT0/energy_now", "40000000\n");
        write(power + "/hidpp_battery_0/type", "Battery\n");
        write(power + "/hidpp_battery_0/scope", "Device\n");
        write(power + "/hidpp_battery_0/capacity", "5\n");
    }

    QString addApp(const QString &relative, qint64 memory, qint64 cpuUsec, QList<int> pids, const QString &comm) {
        const QString path = slice + "/" + relative;
        QStringList lines;
        for (int pid : pids) {
            lines << QString::number(pid);
            write(proc + QString("/%1/comm").arg(pid), comm.toUtf8() + "\n");
            write(proc + QString("/%1/statm").arg(pid), "1000 500 0\n");
            write(proc + QString("/%1/cgroup").arg(pid), "0::" + path.mid((dir.path() + "/cgroup").size()).toUtf8() + "\n");
        }
        write(path + "/cgroup.procs", lines.join('\n').toUtf8() + "\n");
        write(path + "/memory.current", QByteArray::number(memory));
        write(path + "/cpu.stat", "usage_usec " + QByteArray::number(cpuUsec) + "\n");
        write(path + "/cgroup.events", "populated 1\nfrozen 0\n");
        write(path + "/cgroup.freeze", "0\n");
        return path;
    }

    void tick(qint64 jiffiesBusy, qint64 jiffiesIdle) {
        write(proc + "/stat", QString("cpu  %1 0 0 %2 0 0 0 0 0 0\n").arg(jiffiesBusy).arg(jiffiesIdle).toUtf8());
    }

    static void write(const QString &path, const QByteArray &data) {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write(data);
    }

    Sampler sampler() const { return Sampler(slice, proc, power); }

    QTemporaryDir dir;
    QString slice, proc, power;
};

class MemcleanTests : public QObject {
    Q_OBJECT

private slots:
    void namesComeFromUnits()
    {
        QCOMPARE(Sampler::nameFromUnit("app-Hyprland-claude\\x2ddesktop-ae663184.scope"), QString("Claude"));
        QCOMPARE(Sampler::nameFromUnit("app-com.anthropic.Claude-396004.scope"), QString("Claude"));
        QCOMPARE(Sampler::nameFromUnit("app-com.onepassword.OnePassword@autostart.service"), QString("1Password"));
        QCOMPARE(Sampler::nameFromUnit("app-org.kde.kdeconnect.daemon@autostart.service"), QString("KDE Connect"));
        QCOMPARE(Sampler::nameFromUnit("superwhisper.service"), QString("Superwhisper"));
        QCOMPARE(Sampler::nameFromUnit("dbus-:1.24-org.a11y.atspi.Registry@0.service"), QString("Accessibility bus"));
        QCOMPARE(Sampler::nameFromUnit("app-Hyprland-firefox-1a2b3c4d.scope"), QString("Firefox"));
    }

    void namesComeFromWebAppWindows()
    {
        QCOMPARE(Sampler::nameFromWindowClass("chrome-web.whatsapp.com__-Default"), QString("WhatsApp"));
        QCOMPARE(Sampler::nameFromWindowClass("chrome-discord.com__app-Default"), QString("Discord"));
        QCOMPARE(Sampler::nameFromWindowClass("firefox"), QString("Firefox"));
        QCOMPARE(Sampler::nameFromWindowClass("org.telegram.desktop"), QString("Telegram"));
    }

    void samplerReadsAppsAndSystem()
    {
        FakeSystem fake;
        fake.addApp("app-graphical.slice/app-Hyprland-firefox-1a2b3c4d.scope", 500 << 20, 1000, {10, 11}, "firefox");
        fake.addApp("app-graphical.slice/kitty-42-0.scope", 50 << 20, 10, {20}, "claude");
        fake.addApp("superwhisper.service", 80 << 20, 10, {30}, "superwhisper");
        QDir().mkpath(fake.slice + "/empty.service");

        const auto apps = fake.sampler().apps();
        QCOMPARE(apps.size(), 3);
        QStringList names;
        for (const auto &app : apps)
            names << app.name;
        QVERIFY(names.contains("Firefox"));
        QVERIFY(names.contains("Kitty · claude"));
        QVERIFY(names.contains("Superwhisper"));
        for (const auto &app : apps)
            if (app.name == "Firefox") {
                QCOMPARE(app.memory, qint64(500) << 20);
                QCOMPARE(app.pids.size(), 2);
                QVERIFY(!app.service);
            } else if (app.name == "Superwhisper") {
                QVERIFY(app.service);
            }

        const SystemSample s = fake.sampler().system();
        QCOMPARE(s.memTotal, qint64(8000000) * 1024);
        QCOMPARE(s.cpuBusy, qint64(200));
        QCOMPARE(s.cpuTotal, qint64(1000));
        QCOMPARE(s.memoryPressure, 1.5);
        QVERIFY(s.onBattery);
        QCOMPARE(s.batteryPercent, 80); // the laptop's battery, not the mouse's
        QCOMPARE(s.watts, 10.0);
        QCOMPARE(s.energyWh, 40.0);
    }

    void impactWeighsCpuOverMemory()
    {
        QVERIFY(Backend::impact(50, 0) > Backend::impact(0, qint64(4) << 30));
        QCOMPARE(Backend::impact(0, qint64(1) << 30), 2.0);
        QCOMPARE(Backend::minutesLeft(40, 10), 240.0);
        QCOMPARE(Backend::minutesLeft(40, 0), -1.0);
    }

    void terminalsAndServicesAreProtected()
    {
        FakeSystem fake;
        const QString firefox = fake.addApp("app-Hyprland-firefox-1a2b3c4d.scope", 100 << 20, 0, {10}, "firefox");
        const QString kitty = fake.addApp("kitty-42-0.scope", 50 << 20, 0, {20}, "claude");
        const QString service = fake.addApp("superwhisper.service", 50 << 20, 0, {30}, "superwhisper");
        QTemporaryDir settings;
        Backend backend(fake.sampler(), settings.filePath("s.ini"), false);
        QVERIFY(!backend.isProtected(firefox));
        QVERIFY(backend.isProtected(kitty));
        QVERIFY(backend.isProtected(service));

        backend.toggleProtect(firefox);
        QVERIFY(backend.isProtected(firefox));
        Backend reopened(fake.sampler(), settings.filePath("s.ini"), false);
        QVERIFY(reopened.isProtected(firefox));
    }

    void cpuIsMeasuredPerApp()
    {
        FakeSystem fake;
        const QString busy = fake.addApp("app-Hyprland-firefox-1a2b3c4d.scope", 100 << 20, 0, {10}, "firefox");
        fake.addApp("app-Hyprland-mpv-1a2b3c4e.scope", 100 << 20, 0, {11}, "mpv");
        QTemporaryDir settings;
        fake.tick(0, 0);
        Backend backend(fake.sampler(), settings.filePath("s.ini"), false);

        // One second passes on every core; Firefox used a full core of it.
        const long cores = sysconf(_SC_NPROCESSORS_ONLN), hz = sysconf(_SC_CLK_TCK);
        fake.tick(hz, hz * (cores - 1));
        FakeSystem::write(busy + "/cpu.stat", "usage_usec 1000000\n");
        backend.refresh();

        const QVariantMap top = backend.apps().first().toMap();
        QCOMPARE(top["name"].toString(), QString("Firefox"));
        // Smoothed halfway toward 100% of one core, shown as a share of all cores.
        QVERIFY(qAbs(top["cpu"].toDouble() - 50.0 / cores) < 0.01);
        // On battery the drain above the baseline is shared out by CPU time.
        QVERIFY(top["watts"].toDouble() > 0);
    }

    void freezingWritesTheCgroup()
    {
        FakeSystem fake;
        const QString app = fake.addApp("app-Hyprland-firefox-1a2b3c4d.scope", 100 << 20, 0, {10}, "firefox");
        QTemporaryDir settings;
        Backend backend(fake.sampler(), settings.filePath("s.ini"), false);
        backend.toggleFreeze(app);
        QFile freeze(app + "/cgroup.freeze");
        QVERIFY(freeze.open(QIODevice::ReadOnly));
        QCOMPARE(freeze.readAll(), QByteArray("1"));
        QVERIFY(backend.log().first().toMap()["text"].toString().contains("Froze Firefox"));
    }

    void focusingAFrozenAppWakesIt()
    {
        FakeSystem fake;
        const QString app = fake.addApp("app-Hyprland-firefox-1a2b3c4d.scope", 100 << 20, 0, {10}, "firefox");
        FakeSystem::write(app + "/cgroup.events", "populated 1\nfrozen 1\n");
        QTemporaryDir settings;
        Backend backend(fake.sampler(), settings.filePath("s.ini"), false);
        backend.setFocused(app);
        QFile freeze(app + "/cgroup.freeze");
        QVERIFY(freeze.open(QIODevice::ReadOnly));
        QCOMPARE(freeze.readAll(), QByteArray("0"));
    }

    void hogsSkipProtectedAndFocused()
    {
        FakeSystem fake;
        const QString a = fake.addApp("app-Hyprland-firefox-1a2b3c4d.scope", qint64(2) << 30, 0, {10}, "firefox");
        const QString b = fake.addApp("app-Hyprland-spotify-1a2b3c4e.scope", qint64(1) << 30, 0, {11}, "spotify");
        fake.addApp("kitty-1-0.scope", qint64(3) << 30, 0, {12}, "claude");
        QTemporaryDir settings;
        Backend backend(fake.sampler(), settings.filePath("s.ini"), false);
        backend.setFocused(a);
        backend.refresh();
        const QVariantList hogs = backend.hogs();
        QCOMPARE(hogs.size(), 1);
        QCOMPARE(hogs.first().toMap()["id"].toString(), b);
    }

    void autopilotModePersists()
    {
        FakeSystem fake;
        QTemporaryDir settings;
        {
            Backend backend(fake.sampler(), settings.filePath("s.ini"), false);
            QCOMPARE(backend.autopilot(), int(Backend::Advise));
            backend.cycleAutopilot();
            QCOMPARE(backend.autopilot(), int(Backend::Act));
        }
        Backend reopened(fake.sampler(), settings.filePath("s.ini"), false);
        QCOMPARE(reopened.autopilot(), int(Backend::Act));
    }

    void themeFallsBack()
    {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QString("black"));
    }

    void themeReadsAccent()
    {
        QTemporaryDir dir;
        FakeSystem::write(dir.path() + "/theme/colors.toml", "accent = \"#112233\"\n");
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#112233"));
        QCOMPARE(theme.accentForeground(), QString("white"));
    }

    void translatorFallsBackToEnglish()
    {
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("en"));
        QVERIFY(translator.translate("Main", "Save").isNull());
    }

    void shippedCatalogsCoverRussian()
    {
        QTemporaryDir dir;
        FakeSystem::write(dir.path() + "/language", "ru\n");
        Translator translator(dir.path() + "/language", QFINDTESTDATA("../src/i18n"));
        QCOMPARE(translator.translate("Main", "Memory"), QString("Память"));
        QCOMPARE(translator.translate("Main", "%n apps", nullptr, 5), QString("%n приложений"));
        QCOMPARE(translator.translate("Main", "%n apps", nullptr, 21), QString("%n приложение"));
    }
};

QTEST_MAIN(MemcleanTests)
#include "memclean_tests.moc"

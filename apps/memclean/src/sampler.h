#pragma once

#include <QList>
#include <QString>
#include <QStringList>

// One app as systemd and Hyprland launch it: a scope or service under the
// user's app.slice. The kernel accounts memory and CPU per cgroup, and the
// user owns these cgroups, so they can be frozen, trimmed, and killed as a
// whole without root and without chasing child processes.
struct AppSample {
    QString path;       // absolute cgroup directory
    QString unit;       // decoded unit name, e.g. app-Hyprland-claude-desktop-ae663184.scope
    QString name;       // display name
    QString mainComm;   // command of the largest process
    qint64 memory = 0;  // memory.current, bytes
    qint64 swap = 0;    // memory.swap.current, bytes
    qint64 cpuUsec = 0; // cpu.stat usage_usec, cumulative
    QList<int> pids;
    bool frozen = false;
    bool service = false; // a background service rather than a launched app
};

struct SystemSample {
    qint64 memTotal = 0, memAvailable = 0, swapTotal = 0, swapFree = 0; // bytes
    qint64 cpuBusy = 0, cpuTotal = 0;                                   // jiffies, all cores
    double memoryPressure = 0;                                          // PSI "some" avg10, percent
    bool hasBattery = false, onBattery = false;
    int batteryPercent = -1;
    double watts = 0;       // battery discharge rate; 0 when unknown or on AC
    double energyWh = 0;    // energy left in the battery
};

class Sampler {
public:
    // Roots are parameters so tests can point them at a fake tree.
    explicit Sampler(const QString &appSlice = {}, const QString &proc = "/proc",
                     const QString &powerSupply = "/sys/class/power_supply");

    QString appSlice() const { return m_appSlice; }
    QList<AppSample> apps() const;
    SystemSample system() const;

    // The cgroup a process lives in, as an absolute directory.
    QString cgroupOf(int pid) const;

    static QString findAppSlice(const QString &proc = "/proc", const QString &cgroupMount = "/sys/fs/cgroup");
    static QString unescapeUnit(const QString &unit);
    static QString nameFromUnit(const QString &unit);
    static QString prettyName(const QString &raw);
    static QString nameFromWindowClass(const QString &windowClass);
    static qint64 readKey(const QString &text, const QString &key);

private:
    void collect(const QString &directory, QList<AppSample> &out) const;

    QString m_appSlice;
    QString m_proc;
    QString m_power;
};

#pragma once

#include <QElapsedTimer>
#include <QHash>
#include <QLocalSocket>
#include <QObject>
#include <QProcess>
#include <QSet>
#include <QSettings>
#include <QTimer>
#include <QVariantList>
#include <functional>

#include "sampler.h"

// Watches every app's memory, CPU, and share of the battery drain, and acts on
// them: closing, freezing, and trimming whole apps through their cgroups, and,
// with Autopilot on, doing so by itself when an app runs away in the
// background, memory gets tight, or the laptop goes on battery.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList apps READ apps NOTIFY sampled)
    Q_PROPERTY(QVariantMap system READ system NOTIFY sampled)
    Q_PROPERTY(QVariantList memoryHistory READ memoryHistory NOTIFY sampled)
    Q_PROPERTY(QVariantList cpuHistory READ cpuHistory NOTIFY sampled)
    Q_PROPERTY(QVariantList powerHistory READ powerHistory NOTIFY sampled)
    Q_PROPERTY(QString insight READ insight NOTIFY sampled)
    Q_PROPERTY(QString error READ error NOTIFY sampled)
    Q_PROPERTY(QVariantList log READ log NOTIFY logChanged)
    Q_PROPERTY(int autopilot READ autopilot WRITE setAutopilot NOTIFY autopilotChanged)
    Q_PROPERTY(QString sortKey READ sortKey WRITE setSortKey NOTIFY sortKeyChanged)
    Q_PROPERTY(QString powerProfile READ powerProfile NOTIFY powerProfileChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    enum Autopilot { Off = 0, Advise = 1, Act = 2 };
    Q_ENUM(Autopilot)

    // Tests pass a fake sampler and a temporary settings file, and switch off
    // the parts that talk to Hyprland, notifications, and power profiles.
    explicit Backend(Sampler sampler = Sampler(), const QString &settingsFile = {}, bool desktop = true,
                     QObject *parent = nullptr);
    ~Backend() override;

    QVariantList apps() const { return m_rows; }
    QVariantMap system() const { return m_system; }
    QVariantList memoryHistory() const { return m_memoryHistory; }
    QVariantList cpuHistory() const { return m_cpuHistory; }
    QVariantList powerHistory() const { return m_powerHistory; }
    QString insight() const { return m_insight; }
    QString error() const { return m_error; }
    QVariantList log() const { return m_log; }
    int autopilot() const { return m_autopilot; }
    void setAutopilot(int mode);
    QString sortKey() const { return m_sortKey; }
    void setSortKey(const QString &key);
    QString powerProfile() const { return m_powerProfile; }
    bool busy() const { return m_busy; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void optimise();
    Q_INVOKABLE void close(const QString &id);
    Q_INVOKABLE void forceClose(const QString &id);
    Q_INVOKABLE void toggleFreeze(const QString &id);
    Q_INVOKABLE void trim(const QString &id);
    Q_INVOKABLE void toggleProtect(const QString &id);
    Q_INVOKABLE QVariantList hogs() const;
    Q_INVOKABLE void closeApps(const QStringList &ids);
    Q_INVOKABLE void cycleAutopilot() { setAutopilot((m_autopilot + 1) % 3); }
    Q_INVOKABLE QString formatBytes(double bytes) const;

    // Pure rules, public for tests.
    static double impact(double cpuPercentOfCore, qint64 memoryBytes);
    static bool defaultProtected(const AppSample &app);
    static double minutesLeft(double energyWh, double watts);

    // Seams for tests: the clock, and which app Hyprland has focused.
    void setClock(std::function<qint64()> clock) { m_clock = std::move(clock); }
    void setFocused(const QString &id);
    bool isProtected(const QString &id) const;

signals:
    void sampled();
    void logChanged();
    void autopilotChanged();
    void sortKeyChanged();
    void powerProfileChanged();
    void busyChanged();

private:
    struct Track {
        qint64 lastCpuUsec = -1;
        double cpu = 0;          // smoothed, percent of one core
        double watts = 0;        // estimated share of the battery drain
        qint64 hotSince = 0;     // when its background CPU crossed the runaway line
        qint64 lastFocus = 0;
        qint64 notified = 0;
        qint64 closeAsked = 0;
        bool autoFrozen = false;
    };
    struct Window { QString address, cls, title; int pid = 0; };

    qint64 now() const { return m_clock(); }
    void sample();
    void buildRows();
    void runAutopilot(const SystemSample &s);
    void addLog(const QString &text);
    void notify(const QString &id, const QString &title, const QString &body, bool offerActions);
    bool writeControl(const QString &id, const QString &file, const QByteArray &value);
    void setFrozen(const QString &id, bool frozen, bool automatic = false);
    void reclaim(const QStringList &ids, double fraction, bool announce);
    void refreshWindows();
    void readWindows(const QByteArray &json);
    void connectEvents();
    void onEvent();
    void refreshPowerProfile();
    void setPowerProfile(const QString &profile, const QString &why);
    bool isBackground(const QString &id) const;
    QString appName(const QString &id) const;
    const AppSample *find(const QString &id) const;

    Sampler m_sampler;
    QSettings m_settings;
    bool m_desktop;
    std::function<qint64()> m_clock;
    QElapsedTimer m_uptime;
    QTimer m_timer;

    QList<AppSample> m_apps;
    QHash<QString, Track> m_tracks;
    QHash<QString, QList<Window>> m_windows;
    QHash<QString, QString> m_addressToApp;
    QHash<QString, QString> m_windowNames;
    QString m_focused;
    QString m_ownCgroup;

    SystemSample m_last;
    bool m_haveLast = false;
    double m_baselineWatts = -1;
    bool m_wasOnBattery = false;
    QString m_profileBeforeBattery;
    qint64 m_lastTrim = 0, m_lastPressureNote = 0;

    QVariantList m_rows;
    QVariantMap m_system;
    QVariantList m_memoryHistory, m_cpuHistory, m_powerHistory;
    QString m_insight, m_error;
    QVariantList m_log;
    int m_autopilot = Advise;
    QString m_sortKey = "impact";
    QString m_powerProfile;
    bool m_busy = false;

    QProcess m_hyprctl;
    QProcess m_profileProcess;
    QLocalSocket m_events;
    QByteArray m_eventBuffer;
};

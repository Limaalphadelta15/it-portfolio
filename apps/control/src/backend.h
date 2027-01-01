#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>

class Backend : public QObject {
    Q_OBJECT

    // Navigation & UI state
    Q_PROPERTY(QString activeCategory READ activeCategory WRITE setActiveCategory NOTIFY activeCategoryChanged)
    Q_PROPERTY(QString searchQuery READ searchQuery WRITE setSearchQuery NOTIFY searchQueryChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY historyChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY historyChanged)

    // System Overview
    Q_PROPERTY(QString hostname READ hostname NOTIFY systemInfoChanged)
    Q_PROPERTY(QString kernelVersion READ kernelVersion NOTIFY systemInfoChanged)
    Q_PROPERTY(QString cpuModel READ cpuModel NOTIFY systemInfoChanged)
    Q_PROPERTY(QString memorySummary READ memorySummary NOTIFY systemInfoChanged)
    Q_PROPERTY(QString uptimeSummary READ uptimeSummary NOTIFY systemInfoChanged)
    Q_PROPERTY(QString omarchyVersion READ omarchyVersion NOTIFY systemInfoChanged)
    Q_PROPERTY(int cpuUsagePercent READ cpuUsagePercent NOTIFY metricsChanged)
    Q_PROPERTY(int memoryUsagePercent READ memoryUsagePercent NOTIFY metricsChanged)
    Q_PROPERTY(int diskUsagePercent READ diskUsagePercent NOTIFY metricsChanged)
    Q_PROPERTY(QString loadAverage READ loadAverage NOTIFY metricsChanged)

    // Display & Night Light
    Q_PROPERTY(QVariantList monitors READ monitors NOTIFY displayChanged)
    Q_PROPERTY(int gdkScale READ gdkScale NOTIFY displayChanged)
    Q_PROPERTY(int brightness READ brightness NOTIFY displayChanged)
    Q_PROPERTY(bool nightlightEnabled READ nightlightEnabled NOTIFY displayChanged)
    Q_PROPERTY(int nightlightTemp READ nightlightTemp NOTIFY displayChanged)

    // Sound / Audio
    Q_PROPERTY(int outputVolume READ outputVolume NOTIFY audioChanged)
    Q_PROPERTY(bool outputMuted READ outputMuted NOTIFY audioChanged)
    Q_PROPERTY(int inputVolume READ inputVolume NOTIFY audioChanged)
    Q_PROPERTY(bool inputMuted READ inputMuted NOTIFY audioChanged)
    Q_PROPERTY(QVariantList audioSinks READ audioSinks NOTIFY audioChanged)
    Q_PROPERTY(QVariantList audioSources READ audioSources NOTIFY audioChanged)

    // Power & Idle
    Q_PROPERTY(QString powerProfile READ powerProfile NOTIFY powerChanged)
    Q_PROPERTY(QStringList powerProfiles READ powerProfiles CONSTANT)
    Q_PROPERTY(int screensaverTimeout READ screensaverTimeout NOTIFY shellChanged)
    Q_PROPERTY(int lockTimeout READ lockTimeout NOTIFY shellChanged)
    Q_PROPERTY(bool stayAwake READ stayAwake NOTIFY powerChanged)
    Q_PROPERTY(bool suspendEnabled READ suspendEnabled NOTIFY powerChanged)
    Q_PROPERTY(QString lidCloseAction READ lidCloseAction NOTIFY powerChanged)

    // Personalization (Themes, Fonts, Look & Feel)
    Q_PROPERTY(QStringList themes READ themes NOTIFY personalizationChanged)
    Q_PROPERTY(QString currentTheme READ currentTheme NOTIFY personalizationChanged)
    Q_PROPERTY(QStringList fonts READ fonts NOTIFY personalizationChanged)
    Q_PROPERTY(QString currentFont READ currentFont NOTIFY personalizationChanged)
    Q_PROPERTY(QString cornersMode READ cornersMode NOTIFY personalizationChanged)
    Q_PROPERTY(QString opacityMode READ opacityMode NOTIFY personalizationChanged)
    Q_PROPERTY(bool animationsEnabled READ animationsEnabled NOTIFY personalizationChanged)
    Q_PROPERTY(bool windowGapsEnabled READ windowGapsEnabled NOTIFY personalizationChanged)
    Q_PROPERTY(QString workspaceLayout READ workspaceLayout NOTIFY personalizationChanged)
    Q_PROPERTY(int gapsIn READ gapsIn NOTIFY lookAndFeelChanged)
    Q_PROPERTY(int gapsOut READ gapsOut NOTIFY lookAndFeelChanged)
    Q_PROPERTY(int borderSize READ borderSize NOTIFY lookAndFeelChanged)
    Q_PROPERTY(int rounding READ rounding NOTIFY lookAndFeelChanged)
    Q_PROPERTY(bool dimInactive READ dimInactive NOTIFY lookAndFeelChanged)
    Q_PROPERTY(double dimStrength READ dimStrength NOTIFY lookAndFeelChanged)
    Q_PROPERTY(double scrollingColumnWidth READ scrollingColumnWidth NOTIFY lookAndFeelChanged)

    // Input Devices (Mouse, Touchpad, Keyboard)
    Q_PROPERTY(double mouseSensitivity READ mouseSensitivity NOTIFY inputChanged)
    Q_PROPERTY(QString mouseAccelProfile READ mouseAccelProfile NOTIFY inputChanged)
    Q_PROPERTY(int followMouse READ followMouse NOTIFY inputChanged)
    Q_PROPERTY(bool touchpadEnabled READ touchpadEnabled NOTIFY inputChanged)
    Q_PROPERTY(bool naturalScroll READ naturalScroll NOTIFY inputChanged)
    Q_PROPERTY(double touchpadScrollFactor READ touchpadScrollFactor NOTIFY inputChanged)
    Q_PROPERTY(bool clickfingerBehavior READ clickfingerBehavior NOTIFY inputChanged)
    Q_PROPERTY(bool disableWhileTyping READ disableWhileTyping NOTIFY inputChanged)
    Q_PROPERTY(QString kbLayout READ kbLayout NOTIFY inputChanged)
    Q_PROPERTY(QString kbVariant READ kbVariant NOTIFY inputChanged)
    Q_PROPERTY(int repeatRate READ repeatRate NOTIFY inputChanged)
    Q_PROPERTY(int repeatDelay READ repeatDelay NOTIFY inputChanged)
    Q_PROPERTY(bool numlockByDefault READ numlockByDefault NOTIFY inputChanged)
    Q_PROPERTY(bool touchscreenEnabled READ touchscreenEnabled NOTIFY inputChanged)

    // Network & Bluetooth
    Q_PROPERTY(bool wifiEnabled READ wifiEnabled NOTIFY networkChanged)
    Q_PROPERTY(QString wifiStatus READ wifiStatus NOTIFY networkChanged)
    Q_PROPERTY(bool bluetoothEnabled READ bluetoothEnabled NOTIFY networkChanged)
    Q_PROPERTY(QString bluetoothStatus READ bluetoothStatus NOTIFY networkChanged)

    // Shell, Bar & Autostart
    Q_PROPERTY(bool barVisible READ barVisible NOTIFY shellChanged)
    Q_PROPERTY(QString barPosition READ barPosition NOTIFY shellChanged)
    Q_PROPERTY(QString barBackground READ barBackground NOTIFY shellChanged)
    Q_PROPERTY(QString dockPosition READ dockPosition NOTIFY shellChanged)
    Q_PROPERTY(QString clockFormat READ clockFormat NOTIFY shellChanged)
    Q_PROPERTY(bool fullscreenDesktop READ fullscreenDesktop NOTIFY shellChanged)
    Q_PROPERTY(bool doNotDisturb READ doNotDisturb NOTIFY shellChanged)
    Q_PROPERTY(bool screensaverEnabled READ screensaverEnabled NOTIFY shellChanged)
    Q_PROPERTY(bool crashCaptureEnabled READ crashCaptureEnabled NOTIFY shellChanged)
    Q_PROPERTY(QStringList autostartApps READ autostartApps NOTIFY autostartChanged)

    // Keybindings
    Q_PROPERTY(QVariantList systemKeybindings READ systemKeybindings NOTIFY keybindingsChanged)
    Q_PROPERTY(QVariantList customKeybindings READ customKeybindings NOTIFY keybindingsChanged)

    // Language & Time
    Q_PROPERTY(QVariantList availableLanguages READ availableLanguages CONSTANT)
    Q_PROPERTY(QString currentLanguage READ currentLanguage NOTIFY languageChanged)
    Q_PROPERTY(QString timezone READ timezone NOTIFY systemInfoChanged)

    // Task Manager & Windows
    Q_PROPERTY(QVariantList processes READ processes NOTIFY processesChanged)
    Q_PROPERTY(QVariantList openWindows READ openWindows NOTIFY processesChanged)

public:
    explicit Backend(const QString &configRoot = {}, const QString &stateRoot = {},
                     bool dryRun = false, QObject *parent = nullptr);

    QString activeCategory() const { return m_activeCategory; }
    void setActiveCategory(const QString &category);

    QString searchQuery() const { return m_searchQuery; }
    void setSearchQuery(const QString &query);

    QString statusMessage() const { return m_statusMessage; }
    bool canUndo() const { return !m_undoStack.isEmpty(); }
    bool canRedo() const { return !m_redoStack.isEmpty(); }

    // System Overview
    QString hostname() const { return m_hostname; }
    QString kernelVersion() const { return m_kernelVersion; }
    QString cpuModel() const { return m_cpuModel; }
    QString memorySummary() const { return m_memorySummary; }
    QString uptimeSummary() const { return m_uptimeSummary; }
    QString omarchyVersion() const { return m_omarchyVersion; }
    int cpuUsagePercent() const { return m_cpuUsagePercent; }
    int memoryUsagePercent() const { return m_memoryUsagePercent; }
    int diskUsagePercent() const { return m_diskUsagePercent; }
    QString loadAverage() const { return m_loadAverage; }

    // Display & Night Light
    QVariantList monitors() const { return m_monitors; }
    int gdkScale() const { return m_gdkScale; }
    int brightness() const { return m_brightness; }
    bool nightlightEnabled() const { return m_nightlightEnabled; }
    int nightlightTemp() const { return m_nightlightTemp; }

    // Audio
    int outputVolume() const { return m_outputVolume; }
    bool outputMuted() const { return m_outputMuted; }
    int inputVolume() const { return m_inputVolume; }
    bool inputMuted() const { return m_inputMuted; }
    QVariantList audioSinks() const { return m_audioSinks; }
    QVariantList audioSources() const { return m_audioSources; }

    // Power & Idle
    QString powerProfile() const { return m_powerProfile; }
    QStringList powerProfiles() const { return {"performance", "balanced", "power-saver"}; }
    int screensaverTimeout() const { return m_screensaverTimeout; }
    int lockTimeout() const { return m_lockTimeout; }
    bool stayAwake() const { return m_stayAwake; }
    bool suspendEnabled() const { return m_suspendEnabled; }
    QString lidCloseAction() const { return m_lidCloseAction; }

    // Personalization
    QStringList themes() const { return m_themes; }
    QString currentTheme() const { return m_currentTheme; }
    QStringList fonts() const { return m_fonts; }
    QString currentFont() const { return m_currentFont; }
    QString cornersMode() const { return m_cornersMode; }
    QString opacityMode() const { return m_opacityMode; }
    bool animationsEnabled() const { return m_animationsEnabled; }
    bool windowGapsEnabled() const { return m_windowGapsEnabled; }
    QString workspaceLayout() const { return m_workspaceLayout; }
    int gapsIn() const { return m_gapsIn; }
    int gapsOut() const { return m_gapsOut; }
    int borderSize() const { return m_borderSize; }
    int rounding() const { return m_rounding; }
    bool dimInactive() const { return m_dimInactive; }
    double dimStrength() const { return m_dimStrength; }
    double scrollingColumnWidth() const { return m_scrollingColumnWidth; }

    // Input Devices
    double mouseSensitivity() const { return m_mouseSensitivity; }
    QString mouseAccelProfile() const { return m_mouseAccelProfile; }
    int followMouse() const { return m_followMouse; }
    bool touchpadEnabled() const { return m_touchpadEnabled; }
    bool naturalScroll() const { return m_naturalScroll; }
    double touchpadScrollFactor() const { return m_touchpadScrollFactor; }
    bool clickfingerBehavior() const { return m_clickfingerBehavior; }
    bool disableWhileTyping() const { return m_disableWhileTyping; }
    QString kbLayout() const { return m_kbLayout; }
    QString kbVariant() const { return m_kbVariant; }
    int repeatRate() const { return m_repeatRate; }
    int repeatDelay() const { return m_repeatDelay; }
    bool numlockByDefault() const { return m_numlockByDefault; }
    bool touchscreenEnabled() const { return m_touchscreenEnabled; }

    // Network & Bluetooth
    bool wifiEnabled() const { return m_wifiEnabled; }
    QString wifiStatus() const { return m_wifiStatus; }
    bool bluetoothEnabled() const { return m_bluetoothEnabled; }
    QString bluetoothStatus() const { return m_bluetoothStatus; }

    // Shell, Bar & Autostart
    bool barVisible() const { return m_barVisible; }
    QString barPosition() const { return m_barPosition; }
    QString barBackground() const { return m_barBackground; }
    QString dockPosition() const { return m_dockPosition; }
    QString clockFormat() const { return m_clockFormat; }
    bool fullscreenDesktop() const { return m_fullscreenDesktop; }
    bool doNotDisturb() const { return m_doNotDisturb; }
    bool screensaverEnabled() const { return m_screensaverEnabled; }
    bool crashCaptureEnabled() const { return m_crashCaptureEnabled; }
    QStringList autostartApps() const { return m_autostartApps; }

    // Keybindings
    QVariantList systemKeybindings() const { return m_systemKeybindings; }
    QVariantList customKeybindings() const { return m_customKeybindings; }

    // Language & Time
    QVariantList availableLanguages() const { return m_availableLanguages; }
    QString currentLanguage() const { return m_currentLanguage; }
    QString timezone() const { return m_timezone; }

    // Task Manager
    QVariantList processes() const { return m_processes; }
    QVariantList openWindows() const { return m_openWindows; }

    // Actions
    Q_INVOKABLE void primaryAction();
    Q_INVOKABLE void refreshAll();
    Q_INVOKABLE void refreshProcesses();
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();

    // Display & Nightlight
    Q_INVOKABLE void setMonitorConfig(const QString &name, const QString &mode, double scale, int transform, int gdkScale);
    Q_INVOKABLE void setBrightness(int percent);
    Q_INVOKABLE void setNightlightEnabled(bool enabled);
    Q_INVOKABLE void setNightlightTemp(int kelvin);

    // Sound / Audio
    Q_INVOKABLE void setOutputVolume(int percent);
    Q_INVOKABLE void toggleOutputMute();
    Q_INVOKABLE void setInputVolume(int percent);
    Q_INVOKABLE void toggleInputMute();
    Q_INVOKABLE void setDefaultAudioSink(const QString &id, const QString &name);
    Q_INVOKABLE void setDefaultAudioSource(const QString &id, const QString &name);

    // Power & Idle
    Q_INVOKABLE void setPowerProfile(const QString &profile);
    Q_INVOKABLE void setIdleTimeouts(int screensaverSeconds, int lockSeconds);
    Q_INVOKABLE void setDisplayTimeoutPreset(int seconds);
    Q_INVOKABLE void turnOffDisplayNow();
    Q_INVOKABLE void setStayAwake(bool enabled);
    Q_INVOKABLE void setSuspendEnabled(bool enabled);
    Q_INVOKABLE void setLidCloseAction(const QString &action);

    // Personalization
    Q_INVOKABLE void setTheme(const QString &themeName);
    Q_INVOKABLE void nextWallpaper();
    Q_INVOKABLE void setFont(const QString &fontName);
    Q_INVOKABLE void setCornersMode(const QString &mode);
    Q_INVOKABLE void setOpacityMode(const QString &mode);
    Q_INVOKABLE void setAnimationsEnabled(bool enabled);
    Q_INVOKABLE void setWindowGapsEnabled(bool enabled);
    Q_INVOKABLE void setWorkspaceLayout(const QString &layout);
    Q_INVOKABLE void setLookAndFeel(int gapsIn, int gapsOut, int borderSize, int rounding,
                                    bool dimInactive, double dimStrength, double scrollingColumnWidth);

    // Input Devices
    Q_INVOKABLE void setMouseSettings(double sensitivity, const QString &accelProfile, int followMouse);
    Q_INVOKABLE void setTouchpadSettings(bool naturalScroll, double scrollFactor,
                                         bool clickfingerBehavior, bool disableWhileTyping);
    Q_INVOKABLE void setTouchpadEnabled(bool enabled);
    Q_INVOKABLE void setTouchscreenEnabled(bool enabled);
    Q_INVOKABLE void setKeyboardSettings(const QString &layout, const QString &variant,
                                         int repeatRate, int repeatDelay, bool numlockByDefault);

    // Network & Bluetooth
    Q_INVOKABLE void setWifiEnabled(bool enabled);
    Q_INVOKABLE void openNetworkPanel();
    Q_INVOKABLE void setBluetoothEnabled(bool enabled);
    Q_INVOKABLE void openBluetoothPanel();

    // Shell, Bar & Autostart
    Q_INVOKABLE void setBarVisible(bool visible);
    Q_INVOKABLE void setShellBarConfig(const QString &barPos, const QString &barBg,
                                       const QString &dockPos, const QString &clockFmt);
    Q_INVOKABLE void setFullscreenDesktop(bool enabled);
    Q_INVOKABLE void setDoNotDisturb(bool enabled);
    Q_INVOKABLE void setScreensaverEnabled(bool enabled);
    Q_INVOKABLE void setCrashCaptureEnabled(bool enabled);
    Q_INVOKABLE void addAutostartApp(const QString &command);
    Q_INVOKABLE void removeAutostartApp(const QString &command);

    // Keybindings
    Q_INVOKABLE void addCustomKeybinding(const QString &mode, const QString &keys,
                                         const QString &label, const QString &command);
    Q_INVOKABLE void removeCustomKeybinding(const QString &keys);

    // Language
    Q_INVOKABLE void setSystemLanguage(const QString &code);

    // Task Manager & System Tools
    Q_INVOKABLE bool terminateProcess(int pid, bool force = false);
    Q_INVOKABLE void closeHyprlandWindow(const QString &address);
    Q_INVOKABLE void launchSystemTool(const QString &toolName);

    // Export full status as JSON for CLI
    QVariantMap toStatusMap() const;

signals:
    void activeCategoryChanged();
    void searchQueryChanged();
    void statusMessageChanged();
    void historyChanged();
    void systemInfoChanged();
    void metricsChanged();
    void displayChanged();
    void audioChanged();
    void powerChanged();
    void personalizationChanged();
    void lookAndFeelChanged();
    void inputChanged();
    void networkChanged();
    void shellChanged();
    void autostartChanged();
    void keybindingsChanged();
    void languageChanged();
    void processesChanged();

private:
    struct FileSnapshot {
        QHash<QString, QByteArray> files;
        QString description;
    };

    void setStatus(const QString &message);
    void recordUndoSnapshot(const QString &description);
    void restoreSnapshot(const FileSnapshot &snapshot);
    QStringList trackedConfigFiles() const;
    bool writeAtomic(const QString &path, const QByteArray &content);
    QString runCommand(const QString &program, const QStringList &args, int timeoutMs = 4000) const;
    void runDetachedCommand(const QString &program, const QStringList &args) const;

    void loadSystemInfo();
    void loadMetrics();
    void loadDisplayConfig();
    void loadAudioConfig();
    void loadPowerConfig();
    void loadPersonalization();
    void loadLookAndFeelFile();
    void saveLookAndFeelFile();
    void loadInputFile();
    void saveInputFile();
    void loadNetworkAndBluetooth();
    void loadShellConfig();
    void saveShellConfig();
    void loadAutostartFile();
    void saveAutostartFile();
    void loadKeybindings();
    void saveBindingsFile();
    void loadLanguages();

    bool isToggleFilePresent(const QString &relativePath) const;
    void setToggleFile(const QString &relativePath, bool present);

    QString m_configRoot;
    QString m_stateRoot;
    bool m_dryRun = false;

    QString m_activeCategory = "system";
    QString m_searchQuery;
    QString m_statusMessage;
    QVector<FileSnapshot> m_undoStack;
    QVector<FileSnapshot> m_redoStack;

    // System Overview
    QString m_hostname;
    QString m_kernelVersion;
    QString m_cpuModel;
    QString m_memorySummary;
    QString m_uptimeSummary;
    QString m_omarchyVersion = "Omarchy Linux";
    int m_cpuUsagePercent = 0;
    int m_memoryUsagePercent = 0;
    int m_diskUsagePercent = 0;
    QString m_loadAverage = "0.00";
    quint64 m_prevCpuTotal = 0;
    quint64 m_prevCpuIdle = 0;

    // Display
    QVariantList m_monitors;
    int m_gdkScale = 2;
    int m_brightness = 100;
    bool m_nightlightEnabled = false;
    int m_nightlightTemp = 4000;

    // Audio
    int m_outputVolume = 100;
    bool m_outputMuted = false;
    int m_inputVolume = 85;
    bool m_inputMuted = false;
    QVariantList m_audioSinks;
    QVariantList m_audioSources;

    // Power
    QString m_powerProfile = "balanced";
    int m_screensaverTimeout = 150;
    int m_lockTimeout = 300;
    bool m_stayAwake = false;
    bool m_suspendEnabled = true;
    QString m_lidCloseAction = "suspend";

    // Personalization
    QStringList m_themes;
    QString m_currentTheme = "Slate Dark";
    QStringList m_fonts;
    QString m_currentFont = "JetBrainsMono Nerd Font";
    QString m_cornersMode = "theme";
    QString m_opacityMode = "transparent";
    bool m_animationsEnabled = true;
    bool m_windowGapsEnabled = true;
    QString m_workspaceLayout = "dwindle";
    int m_gapsIn = 5;
    int m_gapsOut = 10;
    int m_borderSize = 2;
    int m_rounding = 0;
    bool m_dimInactive = false;
    double m_dimStrength = 0.15;
    double m_scrollingColumnWidth = 0.49;

    // Input
    double m_mouseSensitivity = 0.0;
    QString m_mouseAccelProfile = "adaptive";
    int m_followMouse = 1;
    bool m_touchpadEnabled = true;
    bool m_naturalScroll = false;
    double m_touchpadScrollFactor = 0.4;
    bool m_clickfingerBehavior = true;
    bool m_disableWhileTyping = true;
    QString m_kbLayout = "us";
    QString m_kbVariant = "";
    int m_repeatRate = 40;
    int m_repeatDelay = 250;
    bool m_numlockByDefault = true;
    bool m_touchscreenEnabled = true;

    // Network & Bluetooth
    bool m_wifiEnabled = true;
    QString m_wifiStatus = "Connected";
    bool m_bluetoothEnabled = true;
    QString m_bluetoothStatus = "Powered on";

    // Shell & Bar
    bool m_barVisible = true;
    QString m_barPosition = "top";
    QString m_barBackground = "opaque";
    QString m_dockPosition = "bottom";
    QString m_clockFormat = "dddd HH:mm:ss";
    bool m_fullscreenDesktop = false;
    bool m_doNotDisturb = false;
    bool m_screensaverEnabled = true;
    bool m_crashCaptureEnabled = true;
    QStringList m_autostartApps;

    // Keybindings
    QVariantList m_systemKeybindings;
    QVariantList m_customKeybindings;

    // Language & Time
    QVariantList m_availableLanguages;
    QString m_currentLanguage = "en";
    QString m_timezone = "UTC";

    // Task Manager
    QVariantList m_processes;
    QVariantList m_openWindows;
};

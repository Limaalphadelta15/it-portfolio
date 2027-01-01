#include "backend.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHostInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QSysInfo>
#include <QTimeZone>
#include <csignal>

Backend::Backend(const QString &configRoot, const QString &stateRoot, bool dryRun, QObject *parent)
    : QObject(parent),
      m_configRoot(configRoot.isEmpty() ? QDir::homePath() + "/.config" : configRoot),
      m_stateRoot(stateRoot.isEmpty() ? QDir::homePath() + "/.local/state" : stateRoot),
      m_dryRun(dryRun) {
    loadLanguages();
    refreshAll();
}

void Backend::setActiveCategory(const QString &category) {
    if (category.isEmpty() || category == m_activeCategory)
        return;
    m_activeCategory = category;
    emit activeCategoryChanged();
    if (category == "tasks")
        refreshProcesses();
}

void Backend::setSearchQuery(const QString &query) {
    if (query == m_searchQuery)
        return;
    m_searchQuery = query;
    emit searchQueryChanged();
}

void Backend::setStatus(const QString &message) {
    m_statusMessage = message;
    emit statusMessageChanged();
}

QStringList Backend::trackedConfigFiles() const {
    return {
        m_configRoot + "/hypr/monitors.lua",
        m_configRoot + "/hypr/input.lua",
        m_configRoot + "/hypr/looknfeel.lua",
        m_configRoot + "/hypr/bindings.lua",
        m_configRoot + "/hypr/autostart.lua",
        m_configRoot + "/omarchy/shell.json",
        m_configRoot + "/omarchy/language",
        m_configRoot + "/omarchy/lid-action"
    };
}

void Backend::recordUndoSnapshot(const QString &description) {
    FileSnapshot snap;
    snap.description = description;
    for (const QString &path : trackedConfigFiles()) {
        QFile file(path);
        if (file.open(QIODevice::ReadOnly))
            snap.files.insert(path, file.readAll());
        else
            snap.files.insert(path, QByteArray());
    }
    m_undoStack.append(snap);
    m_redoStack.clear();
    emit historyChanged();
}

void Backend::restoreSnapshot(const FileSnapshot &snapshot) {
    for (auto it = snapshot.files.constBegin(); it != snapshot.files.constEnd(); ++it) {
        if (it.value().isEmpty() && !QFileInfo::exists(it.key()))
            continue;
        writeAtomic(it.key(), it.value());
    }
    if (!m_dryRun)
        runCommand("hyprctl", {"reload"}, 2000);
    loadDisplayConfig();
    loadLookAndFeelFile();
    loadInputFile();
    loadPowerConfig();
    loadShellConfig();
    loadAutostartFile();
    loadKeybindings();
}

void Backend::undo() {
    if (m_undoStack.isEmpty())
        return;
    FileSnapshot current;
    current.description = m_undoStack.last().description;
    for (const QString &path : trackedConfigFiles()) {
        QFile file(path);
        if (file.open(QIODevice::ReadOnly))
            current.files.insert(path, file.readAll());
        else
            current.files.insert(path, QByteArray());
    }
    m_redoStack.append(current);
    const FileSnapshot prev = m_undoStack.takeLast();
    restoreSnapshot(prev);
    emit historyChanged();
    setStatus(tr("Undid: %1").arg(prev.description));
}

void Backend::redo() {
    if (m_redoStack.isEmpty())
        return;
    FileSnapshot current;
    current.description = m_redoStack.last().description;
    for (const QString &path : trackedConfigFiles()) {
        QFile file(path);
        if (file.open(QIODevice::ReadOnly))
            current.files.insert(path, file.readAll());
        else
            current.files.insert(path, QByteArray());
    }
    m_undoStack.append(current);
    const FileSnapshot next = m_redoStack.takeLast();
    restoreSnapshot(next);
    emit historyChanged();
    setStatus(tr("Redid: %1").arg(next.description));
}

// Atomic save beside the target so interrupted writes never corrupt user config.
bool Backend::writeAtomic(const QString &path, const QByteArray &content) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile save(path);
    if (!save.open(QIODevice::WriteOnly))
        return false;
    if (save.write(content) != content.size())
        return false;
    return save.commit();
}

QString Backend::runCommand(const QString &program, const QStringList &args, int timeoutMs) const {
    if (m_dryRun)
        return {};
    QProcess proc;
    proc.start(program, args);
    if (!proc.waitForFinished(timeoutMs)) {
        proc.kill();
        proc.waitForFinished(500);
        return {};
    }
    return QString::fromUtf8(proc.readAllStandardOutput()).trimmed();
}

void Backend::runDetachedCommand(const QString &program, const QStringList &args) const {
    if (m_dryRun)
        return;
    QProcess::startDetached(program, args);
}

bool Backend::isToggleFilePresent(const QString &relativePath) const {
    return QFileInfo::exists(m_stateRoot + "/omarchy/" + relativePath);
}

void Backend::setToggleFile(const QString &relativePath, bool present) {
    const QString fullPath = m_stateRoot + "/omarchy/" + relativePath;
    if (present) {
        QDir().mkpath(QFileInfo(fullPath).absolutePath());
        QFile file(fullPath);
        if (file.open(QIODevice::WriteOnly))
            file.close();
    } else {
        QFile::remove(fullPath);
    }
}

void Backend::primaryAction() {
    refreshAll();
    setStatus(tr("Refreshed all device settings and telemetry"));
}

void Backend::refreshAll() {
    loadSystemInfo();
    loadMetrics();
    loadDisplayConfig();
    loadAudioConfig();
    loadPowerConfig();
    loadPersonalization();
    loadLookAndFeelFile();
    loadInputFile();
    loadNetworkAndBluetooth();
    loadShellConfig();
    loadAutostartFile();
    loadKeybindings();
    refreshProcesses();
}

void Backend::loadSystemInfo() {
    m_hostname = QHostInfo::localHostName();
    m_kernelVersion = QSysInfo::kernelType() + " " + QSysInfo::kernelVersion();
    m_timezone = QString::fromUtf8(QTimeZone::systemTimeZoneId());

    QFile cpuinfo("/proc/cpuinfo");
    if (cpuinfo.open(QIODevice::ReadOnly)) {
        const QStringList lines = QString::fromUtf8(cpuinfo.readAll()).split('\n');
        for (const QString &line : lines) {
            if (line.startsWith("model name")) {
                m_cpuModel = line.section(':', 1).trimmed();
                break;
            }
        }
    }
    if (m_cpuModel.isEmpty())
        m_cpuModel = QSysInfo::currentCpuArchitecture();

    QFile uptimeFile("/proc/uptime");
    if (uptimeFile.open(QIODevice::ReadOnly)) {
        const double secs = QString::fromUtf8(uptimeFile.readAll()).section(' ', 0, 0).toDouble();
        const int hours = static_cast<int>(secs) / 3600;
        const int mins = (static_cast<int>(secs) % 3600) / 60;
        m_uptimeSummary = QString("%1h %2m").arg(hours).arg(mins);
    }

    if (!m_dryRun) {
        const QString ver = runCommand("omarchy", {"version"}, 1500);
        if (!ver.isEmpty())
            m_omarchyVersion = ver.section('\n', 0, 0).trimmed();
    }

    QFile langFile(m_configRoot + "/omarchy/language");
    if (langFile.open(QIODevice::ReadOnly)) {
        const QString code = QString::fromUtf8(langFile.readLine()).trimmed();
        if (!code.isEmpty())
            m_currentLanguage = code;
    } else {
        m_currentLanguage = "en";
    }
    emit languageChanged();
    emit systemInfoChanged();
}

void Backend::loadMetrics() {
    // CPU usage from /proc/stat
    QFile statFile("/proc/stat");
    if (statFile.open(QIODevice::ReadOnly)) {
        const QString line = QString::fromUtf8(statFile.readLine());
        const QStringList parts = line.simplified().split(' ');
        if (parts.size() >= 5) {
            quint64 total = 0;
            for (int i = 1; i < parts.size(); ++i)
                total += parts[i].toULongLong();
            const quint64 idle = parts[4].toULongLong() + (parts.size() > 5 ? parts[5].toULongLong() : 0);
            if (m_prevCpuTotal > 0 && total > m_prevCpuTotal) {
                const quint64 totalDiff = total - m_prevCpuTotal;
                const quint64 idleDiff = idle - m_prevCpuIdle;
                m_cpuUsagePercent = qBound(0, static_cast<int>(100.0 * (totalDiff - idleDiff) / totalDiff), 100);
            }
            m_prevCpuTotal = total;
            m_prevCpuIdle = idle;
        }
    }

    // Memory usage from /proc/meminfo
    QFile memFile("/proc/meminfo");
    if (memFile.open(QIODevice::ReadOnly)) {
        quint64 memTotalKb = 0, memAvailKb = 0;
        const QStringList lines = QString::fromUtf8(memFile.readAll()).split('\n');
        for (const QString &line : lines) {
            if (line.startsWith("MemTotal:"))
                memTotalKb = line.simplified().section(' ', 1, 1).toULongLong();
            else if (line.startsWith("MemAvailable:"))
                memAvailKb = line.simplified().section(' ', 1, 1).toULongLong();
        }
        if (memTotalKb > 0) {
            const quint64 usedKb = memTotalKb > memAvailKb ? memTotalKb - memAvailKb : 0;
            m_memoryUsagePercent = static_cast<int>((usedKb * 100) / memTotalKb);
            const double usedGb = usedKb / (1024.0 * 1024.0);
            const double totalGb = memTotalKb / (1024.0 * 1024.0);
            m_memorySummary = QString("%1 / %2 GiB (%3%)")
                                  .arg(usedGb, 0, 'f', 1)
                                  .arg(totalGb, 0, 'f', 1)
                                  .arg(m_memoryUsagePercent);
        }
    }

    QFile loadFile("/proc/loadavg");
    if (loadFile.open(QIODevice::ReadOnly))
        m_loadAverage = QString::fromUtf8(loadFile.readAll()).section(' ', 0, 2);

    const QStorageInfo storage = QStorageInfo::root();
    if (storage.bytesTotal() > 0) {
        const qint64 used = storage.bytesTotal() - storage.bytesAvailable();
        m_diskUsagePercent = static_cast<int>((used * 100) / storage.bytesTotal());
    }

    emit metricsChanged();
    emit systemInfoChanged();
}

void Backend::loadDisplayConfig() {
    m_monitors.clear();
    QFile monFile(m_configRoot + "/hypr/monitors.lua");
    if (monFile.open(QIODevice::ReadOnly)) {
        const QString text = QString::fromUtf8(monFile.readAll());
        const QRegularExpression gdkRe(R"(local\s+omarchy_gdk_scale\s*=\s*(\d+))");
        const auto gdkMatch = gdkRe.match(text);
        if (gdkMatch.hasMatch())
            m_gdkScale = gdkMatch.captured(1).toInt();
    }

    if (!m_dryRun) {
        const QString jsonOut = runCommand("hyprctl", {"monitors", "-j"}, 2000);
        const QJsonArray arr = QJsonDocument::fromJson(jsonOut.toUtf8()).array();
        for (const QJsonValue &val : arr) {
            const QJsonObject obj = val.toObject();
            QVariantMap map;
            map["name"] = obj.value("name").toString();
            map["description"] = obj.value("description").toString();
            const int w = obj.value("width").toInt(1920);
            const int h = obj.value("height").toInt(1080);
            const double rr = obj.value("refreshRate").toDouble(60.0);
            map["mode"] = QString("%1x%2@%3").arg(w).arg(h).arg(qRound(rr));
            map["scale"] = obj.value("scale").toDouble(1.0);
            map["transform"] = obj.value("transform").toInt(0);
            map["focused"] = obj.value("focused").toBool(false);
            QStringList modes;
            for (const QJsonValue &m : obj.value("availableModes").toArray())
                modes.append(m.toString().remove("Hz"));
            if (modes.isEmpty())
                modes.append(map["mode"].toString());
            modes.removeDuplicates();
            map["availableModes"] = modes;
            m_monitors.append(map);
        }

        const QString brightOut = runCommand("brightnessctl", {"-m"}, 1500);
        if (!brightOut.isEmpty()) {
            const QStringList fields = brightOut.section('\n', 0, 0).split(',');
            if (fields.size() >= 4) {
                QString pct = fields[3];
                pct.remove('%');
                m_brightness = qBound(1, pct.toInt(), 100);
            }
        }

        const QString nlOut = runCommand("omarchy", {"toggle", "nightlight", "--status"}, 1500);
        if (!nlOut.isEmpty()) {
            const QJsonObject nlObj = QJsonDocument::fromJson(nlOut.toUtf8()).object();
            m_nightlightEnabled = nlObj.value("enabled").toBool(false);
            const int temp = nlObj.value("temperature").toInt(4000);
            if (temp >= 2000 && temp <= 6500)
                m_nightlightTemp = temp;
        }
    }

    if (m_monitors.isEmpty()) {
        QVariantMap fallback;
        fallback["name"] = "eDP-1";
        fallback["description"] = "Built-in Display";
        fallback["mode"] = "1920x1080@60";
        fallback["scale"] = 1.6;
        fallback["transform"] = 0;
        fallback["focused"] = true;
        fallback["availableModes"] = QStringList{"1920x1080@60", "1280x720@60"};
        m_monitors.append(fallback);
    }

    emit displayChanged();
}

void Backend::setMonitorConfig(const QString &name, const QString &mode, double scale, int transform, int gdkScale) {
    recordUndoSnapshot(tr("Monitor configuration (%1)").arg(name));
    m_gdkScale = qBound(1, gdkScale, 3);

    for (int i = 0; i < m_monitors.size(); ++i) {
        QVariantMap map = m_monitors[i].toMap();
        if (map["name"].toString() == name) {
            map["mode"] = mode;
            map["scale"] = scale;
            map["transform"] = transform;
            m_monitors[i] = map;
        }
    }

    QByteArray out;
    out += "-- Managed by Omarchy Control. See https://wiki.hypr.land/Configuring/Basics/Monitors/\n";
    out += "local omarchy_monitor_scale = \"auto\"\n";
    out += "hl.monitor({ output = \"\", mode = \"preferred\", position = \"auto\", scale = omarchy_monitor_scale })\n";
    for (const QVariant &v : m_monitors) {
        const QVariantMap map = v.toMap();
        const QString monName = map["name"].toString();
        const QString monMode = map["mode"].toString().isEmpty() ? "preferred" : map["mode"].toString();
        const double monScale = map["scale"].toDouble();
        const int monTransform = map["transform"].toInt();
        out += QString("hl.monitor({ output = \"%1\", mode = \"%2\", position = \"auto\", scale = %3, transform = %4 })\n")
                   .arg(monName, monMode)
                   .arg(monScale, 0, 'f', 2)
                   .arg(monTransform)
                   .toUtf8();
    }
    out += QString("\nlocal omarchy_gdk_scale = %1\nhl.env(\"GDK_SCALE\", tostring(omarchy_gdk_scale))\n")
               .arg(m_gdkScale)
               .toUtf8();

    writeAtomic(m_configRoot + "/hypr/monitors.lua", out);
    if (!m_dryRun)
        runCommand("hyprctl", {"reload"}, 2000);
    emit displayChanged();
    setStatus(tr("Applied display configuration for %1").arg(name));
}

void Backend::setBrightness(int percent) {
    m_brightness = qBound(1, percent, 100);
    if (!m_dryRun)
        runCommand("brightnessctl", {"set", QString("%1%").arg(m_brightness)}, 1500);
    emit displayChanged();
    setStatus(tr("Screen brightness set to %1%").arg(m_brightness));
}

void Backend::setNightlightEnabled(bool enabled) {
    if (m_nightlightEnabled != enabled) {
        m_nightlightEnabled = enabled;
        if (!m_dryRun)
            runCommand("omarchy", {"toggle", "nightlight"}, 3000);
        emit displayChanged();
        setStatus(enabled ? tr("Night light enabled") : tr("Night light disabled"));
    }
}

void Backend::setNightlightTemp(int kelvin) {
    m_nightlightTemp = qBound(2500, kelvin, 6500);
    m_nightlightEnabled = m_nightlightTemp < 6000;
    if (!m_dryRun) {
        runCommand("hyprctl", {"hyprsunset", "temperature", QString::number(m_nightlightTemp)}, 1500);
    }
    emit displayChanged();
    setStatus(tr("Night light color temperature set to %1K").arg(m_nightlightTemp));
}

void Backend::loadAudioConfig() {
    if (!m_dryRun) {
        const QString outVol = runCommand("wpctl", {"get-volume", "@DEFAULT_AUDIO_SINK@"}, 1500);
        if (!outVol.isEmpty()) {
            m_outputMuted = outVol.contains("MUTED");
            const QRegularExpression re(R"(Volume:\s*([0-9.]+))");
            const auto match = re.match(outVol);
            if (match.hasMatch())
                m_outputVolume = qRound(match.captured(1).toDouble() * 100.0);
        }

        const QString inVol = runCommand("wpctl", {"get-volume", "@DEFAULT_AUDIO_SOURCE@"}, 1500);
        if (!inVol.isEmpty()) {
            m_inputMuted = inVol.contains("MUTED");
            const QRegularExpression re(R"(Volume:\s*([0-9.]+))");
            const auto match = re.match(inVol);
            if (match.hasMatch())
                m_inputVolume = qRound(match.captured(1).toDouble() * 100.0);
        }

        m_audioSinks.clear();
        const QString sinksOut = runCommand("pactl", {"list", "short", "sinks"}, 1500);
        for (const QString &line : sinksOut.split('\n', Qt::SkipEmptyParts)) {
            const QStringList cols = line.split('\t');
            if (cols.size() >= 2) {
                QVariantMap m;
                m["id"] = cols[0];
                m["name"] = cols[1];
                m_audioSinks.append(m);
            }
        }

        m_audioSources.clear();
        const QString sourcesOut = runCommand("pactl", {"list", "short", "sources"}, 1500);
        for (const QString &line : sourcesOut.split('\n', Qt::SkipEmptyParts)) {
            const QStringList cols = line.split('\t');
            if (cols.size() >= 2 && !cols[1].endsWith(".monitor")) {
                QVariantMap m;
                m["id"] = cols[0];
                m["name"] = cols[1];
                m_audioSources.append(m);
            }
        }
    }
    emit audioChanged();
}

void Backend::setOutputVolume(int percent) {
    m_outputVolume = qBound(0, percent, 150);
    if (!m_dryRun)
        runCommand("wpctl", {"set-volume", "@DEFAULT_AUDIO_SINK@", QString("%1%").arg(m_outputVolume)}, 1500);
    emit audioChanged();
}

void Backend::toggleOutputMute() {
    m_outputMuted = !m_outputMuted;
    if (!m_dryRun)
        runCommand("wpctl", {"set-mute", "@DEFAULT_AUDIO_SINK@", "toggle"}, 1500);
    emit audioChanged();
    setStatus(m_outputMuted ? tr("Speaker muted") : tr("Speaker unmuted"));
}

void Backend::setInputVolume(int percent) {
    m_inputVolume = qBound(0, percent, 150);
    if (!m_dryRun)
        runCommand("wpctl", {"set-volume", "@DEFAULT_AUDIO_SOURCE@", QString("%1%").arg(m_inputVolume)}, 1500);
    emit audioChanged();
}

void Backend::toggleInputMute() {
    m_inputMuted = !m_inputMuted;
    if (!m_dryRun)
        runCommand("omarchy", {"audio", "input", "mute"}, 1500);
    emit audioChanged();
    setStatus(m_inputMuted ? tr("Microphone muted") : tr("Microphone unmuted"));
}

void Backend::setDefaultAudioSink(const QString &id, const QString &name) {
    if (!m_dryRun)
        runCommand("omarchy", {"audio", "output", "set", "default", id, name}, 2000);
    setStatus(tr("Switched audio output to %1").arg(name));
}

void Backend::setDefaultAudioSource(const QString &id, const QString &name) {
    if (!m_dryRun)
        runCommand("omarchy", {"audio", "input", "set", "default", id, name}, 2000);
    setStatus(tr("Switched audio input to %1").arg(name));
}

void Backend::loadPowerConfig() {
    if (!m_dryRun) {
        const QString prof = runCommand("powerprofilesctl", {"get"}, 1500);
        if (!prof.isEmpty())
            m_powerProfile = prof;
    }
    m_stayAwake = isToggleFilePresent("toggles/stay-awake") || isToggleFilePresent("indicators/stay-awake");
    m_suspendEnabled = !isToggleFilePresent("toggles/no-suspend");

    QFile lidFile(m_configRoot + "/omarchy/lid-action");
    if (lidFile.open(QIODevice::ReadOnly)) {
        const QString act = QString::fromUtf8(lidFile.readLine()).trimmed();
        if (QStringList{"suspend", "lock", "dpms", "ignore", "poweroff"}.contains(act))
            m_lidCloseAction = act;
        else
            m_lidCloseAction = "suspend";
    } else {
        m_lidCloseAction = "suspend";
    }
    emit powerChanged();
}

void Backend::setPowerProfile(const QString &profile) {
    if (!powerProfiles().contains(profile))
        return;
    m_powerProfile = profile;
    if (!m_dryRun)
        runCommand("powerprofilesctl", {"set", profile}, 2000);
    emit powerChanged();
    setStatus(tr("Power profile set to %1").arg(profile));
}

void Backend::setIdleTimeouts(int screensaverSeconds, int lockSeconds) {
    recordUndoSnapshot(tr("Display & idle timeouts"));
    m_screensaverTimeout = qMax(0, screensaverSeconds);
    m_lockTimeout = qMax(0, lockSeconds);
    saveShellConfig();
    if (m_screensaverTimeout == 0 && m_lockTimeout == 0 && !m_stayAwake) {
        setStayAwake(true);
    } else if ((m_screensaverTimeout > 0 || m_lockTimeout > 0) && m_stayAwake) {
        setStayAwake(false);
    }
    emit shellChanged();
    if (m_lockTimeout == 0)
        setStatus(tr("Display set to stay on indefinitely (never turn off automatically)"));
    else
        setStatus(tr("Updated screensaver (%1s) and display turn-off / lock (%2s) timeouts")
                      .arg(m_screensaverTimeout)
                      .arg(m_lockTimeout));
}

void Backend::setDisplayTimeoutPreset(int seconds) {
    if (seconds <= 0) {
        setIdleTimeouts(0, 0);
    } else {
        const int saver = seconds >= 120 ? seconds / 2 : 0;
        setIdleTimeouts(saver, seconds);
    }
}

void Backend::turnOffDisplayNow() {
    if (!m_dryRun)
        runDetachedCommand("omarchy", {"brightness", "display", "off"});
    setStatus(tr("Turning off display (press any key or move mouse to wake)"));
}

void Backend::setStayAwake(bool enabled) {
    m_stayAwake = enabled;
    setToggleFile("toggles/stay-awake", enabled);
    setToggleFile("indicators/stay-awake", enabled);
    if (!m_dryRun)
        runCommand("omarchy", {"toggle", "idle", enabled ? "stay-awake" : "allow-idle"}, 2000);
    emit powerChanged();
    setStatus(enabled ? tr("Keep Display On (Stay Awake) enabled") : tr("Normal display sleep timer restored"));
}

void Backend::setSuspendEnabled(bool enabled) {
    m_suspendEnabled = enabled;
    setToggleFile("toggles/no-suspend", !enabled);
    if (!m_dryRun)
        runCommand("omarchy", {"toggle", "suspend", enabled ? "on" : "off"}, 2000);
    emit powerChanged();
    setStatus(enabled ? tr("System suspend enabled") : tr("System suspend disabled"));
}

void Backend::setLidCloseAction(const QString &action) {
    if (!QStringList{"suspend", "lock", "dpms", "ignore", "poweroff"}.contains(action))
        return;

    recordUndoSnapshot(tr("Lid close action (%1)").arg(action));
    m_lidCloseAction = action;
    writeAtomic(m_configRoot + "/omarchy/lid-action", (m_lidCloseAction + "\n").toUtf8());

    // Update ~/.config/hypr/bindings.lua with a dedicated lid-switch block
    const QString bindingsPath = m_configRoot + "/hypr/bindings.lua";
    QString existing;
    QFile file(bindingsPath);
    if (file.open(QIODevice::ReadOnly))
        existing = QString::fromUtf8(file.readAll());

    const QString startMarker = "-- BEGIN CONTROL LID";
    const QString endMarker = "-- END CONTROL LID";
    const int sIdx = existing.indexOf(startMarker);
    const int eIdx = existing.indexOf(endMarker);
    if (sIdx != -1 && eIdx != -1 && eIdx > sIdx) {
        existing.remove(sIdx, (eIdx + endMarker.length()) - sIdx);
        existing = existing.trimmed();
    }

    QString lidCmd;
    if (action == "lock")
        lidCmd = "bash -lc 'omarchy-system-lock; omarchy-brightness-display off'";
    else if (action == "dpms")
        lidCmd = "bash -lc 'omarchy-brightness-display off; omarchy-hyprland-monitor-clamshell'";
    else if (action == "ignore")
        lidCmd = "omarchy-hyprland-monitor-clamshell";
    else if (action == "poweroff")
        lidCmd = "systemctl poweroff";

    if (action != "suspend") {
        const QString block = QString(
            "\n%1\n"
            "o.rebind(\"switch:on:Lid Switch\", nil, \"%2\", { locked = true })\n"
            "o.rebind(\"switch:off:Lid Switch\", nil, \"omarchy-system-wake\", { locked = true })\n"
            "%3\n")
            .arg(startMarker, lidCmd, endMarker);
        writeAtomic(bindingsPath, (existing.trimmed() + "\n" + block).toUtf8());
    } else {
        writeAtomic(bindingsPath, (existing.trimmed() + "\n").toUtf8());
    }

    // Manage systemd-logind handle-lid-switch inhibitor so logind does not override custom non-suspend lid actions
    const QString inhibitCmd =
        "systemd-run --user --quiet --collect --unit=control-lid-inhibit.service "
        "--description=\"Omarchy Control lid switch override\" "
        "--property=PartOf=graphical-session.target "
        "systemd-inhibit --no-ask-password --what=handle-lid-switch --mode=block "
        "--who=\"Omarchy Control\" --why=\"Custom lid close action\" sleep infinity";

    if (action == "suspend") {
        if (m_autostartApps.contains(inhibitCmd)) {
            m_autostartApps.removeAll(inhibitCmd);
            saveAutostartFile();
            emit autostartChanged();
        }
        if (!m_dryRun)
            runCommand("systemctl", {"--user", "stop", "control-lid-inhibit.service"}, 2000);
    } else {
        if (!m_autostartApps.contains(inhibitCmd)) {
            m_autostartApps.append(inhibitCmd);
            saveAutostartFile();
            emit autostartChanged();
        }
        if (!m_dryRun) {
            runCommand("systemctl", {"--user", "stop", "control-lid-inhibit.service"}, 1500);
            runCommand("bash", {"-lc", inhibitCmd}, 2500);
        }
    }

    if (!m_dryRun)
        runCommand("hyprctl", {"reload"}, 2000);

    emit powerChanged();
    setStatus(tr("Laptop lid close action set to: %1").arg(action));
}

void Backend::loadPersonalization() {
    if (!m_dryRun) {
        const QString thList = runCommand("omarchy", {"theme", "list"}, 2500);
        if (!thList.isEmpty())
            m_themes = thList.split('\n', Qt::SkipEmptyParts);
        const QString curTh = runCommand("omarchy", {"theme", "current"}, 1500);
        if (!curTh.isEmpty())
            m_currentTheme = curTh;

        const QString fnList = runCommand("omarchy", {"font", "list"}, 2500);
        if (!fnList.isEmpty())
            m_fonts = fnList.split('\n', Qt::SkipEmptyParts);
        const QString curFn = runCommand("omarchy", {"font", "current"}, 1500);
        if (!curFn.isEmpty())
            m_currentFont = curFn;

        const QString layout = runCommand("omarchy", {"hyprland", "workspace", "layout", "default"}, 1500);
        if (!layout.isEmpty())
            m_workspaceLayout = layout;
    }

    if (m_themes.isEmpty())
        m_themes = {"Slate Dark", "Catppuccin", "Tokyo Night", "Gruvbox", "Nord", "Dracula"};
    if (m_fonts.isEmpty())
        m_fonts = {"JetBrainsMono Nerd Font", "Adwaita Mono", "iA Writer Mono S", "Liberation Mono"};

    if (isToggleFilePresent("toggles/hypr/corners-sharp.lua"))
        m_cornersMode = "sharp";
    else if (isToggleFilePresent("toggles/hypr/corners-rounded.lua"))
        m_cornersMode = "rounded";
    else
        m_cornersMode = "theme";

    if (isToggleFilePresent("toggles/hypr/window-opaque.lua"))
        m_opacityMode = "opaque";
    else if (isToggleFilePresent("toggles/hypr/window-glassy.lua"))
        m_opacityMode = "glassy";
    else
        m_opacityMode = "transparent";

    m_animationsEnabled = !isToggleFilePresent("toggles/hypr/no-animations.lua");
    m_windowGapsEnabled = !isToggleFilePresent("toggles/hypr/window-no-gaps.lua");

    emit personalizationChanged();
}

void Backend::setTheme(const QString &themeName) {
    if (themeName.isEmpty() || themeName == m_currentTheme)
        return;
    m_currentTheme = themeName;
    if (!m_dryRun)
        runDetachedCommand("omarchy", {"theme", "set", themeName});
    emit personalizationChanged();
    setStatus(tr("Applying theme: %1").arg(themeName));
}

void Backend::nextWallpaper() {
    if (!m_dryRun)
        runDetachedCommand("omarchy", {"theme", "bg", "next"});
    setStatus(tr("Cycled to next theme wallpaper"));
}

void Backend::setFont(const QString &fontName) {
    if (fontName.isEmpty() || fontName == m_currentFont)
        return;
    m_currentFont = fontName;
    if (!m_dryRun)
        runDetachedCommand("omarchy", {"font", "set", fontName});
    emit personalizationChanged();
    setStatus(tr("Applying system font: %1").arg(fontName));
}

void Backend::setCornersMode(const QString &mode) {
    if (mode != "theme" && mode != "sharp" && mode != "rounded")
        return;
    m_cornersMode = mode;
    setToggleFile("toggles/hypr/corners-sharp.lua", mode == "sharp");
    setToggleFile("toggles/hypr/corners-rounded.lua", mode == "rounded");
    if (!m_dryRun)
        runDetachedCommand("omarchy", {"hyprland", "corners", mode});
    emit personalizationChanged();
    setStatus(tr("Window corners mode set to %1").arg(mode));
}

void Backend::setOpacityMode(const QString &mode) {
    if (mode != "opaque" && mode != "transparent" && mode != "glassy")
        return;
    m_opacityMode = mode;
    setToggleFile("toggles/hypr/window-opaque.lua", mode == "opaque");
    setToggleFile("toggles/hypr/window-glassy.lua", mode == "glassy");
    if (!m_dryRun)
        runDetachedCommand("omarchy", {"hyprland", "window", "transparency", mode});
    emit personalizationChanged();
    setStatus(tr("Window opacity mode set to %1").arg(mode));
}

void Backend::setAnimationsEnabled(bool enabled) {
    m_animationsEnabled = enabled;
    setToggleFile("toggles/hypr/no-animations.lua", !enabled);
    if (!m_dryRun)
        runDetachedCommand("omarchy", {"toggle", "animations", enabled ? "on" : "off"});
    emit personalizationChanged();
    setStatus(enabled ? tr("Desktop animations and blur enabled") : tr("Desktop animations and blur disabled"));
}

void Backend::setWindowGapsEnabled(bool enabled) {
    m_windowGapsEnabled = enabled;
    setToggleFile("toggles/hypr/window-no-gaps.lua", !enabled);
    if (!m_dryRun)
        runCommand("omarchy-hyprland-toggle", {"window-no-gaps", enabled ? "off" : "on"}, 2000);
    emit personalizationChanged();
    setStatus(enabled ? tr("Window gaps enabled") : tr("Window gaps removed"));
}

void Backend::setWorkspaceLayout(const QString &layout) {
    if (layout != "dwindle" && layout != "scrolling" && layout != "floating")
        return;
    m_workspaceLayout = layout;
    if (!m_dryRun)
        runDetachedCommand("omarchy", {"hyprland", "workspace", "layout", "default", layout});
    emit personalizationChanged();
    setStatus(tr("Default workspace layout set to %1").arg(layout));
}

void Backend::loadLookAndFeelFile() {
    QFile file(m_configRoot + "/hypr/looknfeel.lua");
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QString text = QString::fromUtf8(file.readAll());

    // Only parse active (uncommented) lines so template comments don't override defaults.
    QString activeLines;
    for (const QString &line : text.split('\n')) {
        if (!line.trimmed().startsWith("--"))
            activeLines += line + "\n";
    }

    auto matchInt = [&](const QString &key, int &target) {
        const QRegularExpression re(QString(R"(\b%1\s*=\s*(\d+))").arg(key));
        const auto m = re.match(activeLines);
        if (m.hasMatch())
            target = m.captured(1).toInt();
    };
    auto matchDouble = [&](const QString &key, double &target) {
        const QRegularExpression re(QString(R"(\b%1\s*=\s*([0-9.]+))").arg(key));
        const auto m = re.match(activeLines);
        if (m.hasMatch())
            target = m.captured(1).toDouble();
    };
    auto matchBool = [&](const QString &key, bool &target) {
        const QRegularExpression re(QString(R"(\b%1\s*=\s*(true|false))").arg(key));
        const auto m = re.match(activeLines);
        if (m.hasMatch())
            target = (m.captured(1) == "true");
    };

    matchInt("gaps_in", m_gapsIn);
    matchInt("gaps_out", m_gapsOut);
    matchInt("border_size", m_borderSize);
    matchInt("rounding", m_rounding);
    matchBool("dim_inactive", m_dimInactive);
    matchDouble("dim_strength", m_dimStrength);
    matchDouble("column_width", m_scrollingColumnWidth);
    emit lookAndFeelChanged();
}

void Backend::setLookAndFeel(int gapsIn, int gapsOut, int borderSize, int rounding,
                             bool dimInactive, double dimStrength, double scrollingColumnWidth) {
    recordUndoSnapshot(tr("Window look and feel"));
    m_gapsIn = qBound(0, gapsIn, 64);
    m_gapsOut = qBound(0, gapsOut, 96);
    m_borderSize = qBound(0, borderSize, 16);
    m_rounding = qBound(0, rounding, 32);
    m_dimInactive = dimInactive;
    m_dimStrength = qBound(0.0, dimStrength, 0.9);
    m_scrollingColumnWidth = qBound(0.2, scrollingColumnWidth, 1.0);
    saveLookAndFeelFile();
    if (!m_dryRun)
        runCommand("hyprctl", {"reload"}, 2000);
    emit lookAndFeelChanged();
    setStatus(tr("Saved window gaps, borders, rounding, and dimming to looknfeel.lua"));
}

void Backend::saveLookAndFeelFile() {
    const QString path = m_configRoot + "/hypr/looknfeel.lua";
    QString existing;
    QFile file(path);
    if (file.open(QIODevice::ReadOnly))
        existing = QString::fromUtf8(file.readAll());

    const QString startMarker = "-- BEGIN CONTROL LOOKNFEEL";
    const QString endMarker = "-- END CONTROL LOOKNFEEL";
    const int sIdx = existing.indexOf(startMarker);
    const int eIdx = existing.indexOf(endMarker);
    if (sIdx != -1 && eIdx != -1 && eIdx > sIdx) {
        existing.remove(sIdx, (eIdx + endMarker.length()) - sIdx);
        existing = existing.trimmed();
    }

    const QString block = QString(
        "\n%1\n"
        "hl.config({\n"
        "  general = {\n"
        "    gaps_in = %2,\n"
        "    gaps_out = %3,\n"
        "    border_size = %4,\n"
        "  },\n"
        "  decoration = {\n"
        "    rounding = %5,\n"
        "    dim_inactive = %6,\n"
        "    dim_strength = %7,\n"
        "  },\n"
        "  scrolling = {\n"
        "    column_width = %8,\n"
        "  },\n"
        "})\n"
        "%9\n")
        .arg(startMarker)
        .arg(m_gapsIn)
        .arg(m_gapsOut)
        .arg(m_borderSize)
        .arg(m_rounding)
        .arg(m_dimInactive ? "true" : "false")
        .arg(m_dimStrength, 0, 'f', 2)
        .arg(m_scrollingColumnWidth, 0, 'f', 2)
        .arg(endMarker);

    writeAtomic(path, (existing.trimmed() + "\n" + block).toUtf8());
}

void Backend::loadInputFile() {
    m_touchpadEnabled = !isToggleFilePresent("toggles/touchpad-disabled");
    m_touchscreenEnabled = !isToggleFilePresent("toggles/touchscreen-disabled");

    QFile file(m_configRoot + "/hypr/input.lua");
    if (!file.open(QIODevice::ReadOnly)) {
        emit inputChanged();
        return;
    }
    const QString text = QString::fromUtf8(file.readAll());
    QString activeLines;
    for (const QString &line : text.split('\n')) {
        if (!line.trimmed().startsWith("--"))
            activeLines += line + "\n";
    }

    auto matchInt = [&](const QString &key, int &target) {
        const QRegularExpression re(QString(R"(\b%1\s*=\s*(\d+))").arg(key));
        const auto m = re.match(activeLines);
        if (m.hasMatch())
            target = m.captured(1).toInt();
    };
    auto matchDouble = [&](const QString &key, double &target) {
        const QRegularExpression re(QString(R"(\b%1\s*=\s*(-?[0-9.]+))").arg(key));
        const auto m = re.match(activeLines);
        if (m.hasMatch())
            target = m.captured(1).toDouble();
    };
    auto matchBool = [&](const QString &key, bool &target) {
        const QRegularExpression re(QString(R"(\b%1\s*=\s*(true|false))").arg(key));
        const auto m = re.match(activeLines);
        if (m.hasMatch())
            target = (m.captured(1) == "true");
    };
    auto matchString = [&](const QString &key, QString &target) {
        const QRegularExpression re(QString(R"re(\b%1\s*=\s*"([^"]*)")re").arg(key));
        const auto m = re.match(activeLines);
        if (m.hasMatch())
            target = m.captured(1);
    };

    matchDouble("sensitivity", m_mouseSensitivity);
    matchString("accel_profile", m_mouseAccelProfile);
    matchInt("follow_mouse", m_followMouse);
    matchBool("natural_scroll", m_naturalScroll);
    matchDouble("scroll_factor", m_touchpadScrollFactor);
    matchBool("clickfinger_behavior", m_clickfingerBehavior);
    matchBool("disable_while_typing", m_disableWhileTyping);
    matchString("kb_layout", m_kbLayout);
    matchString("kb_variant", m_kbVariant);
    matchInt("repeat_rate", m_repeatRate);
    matchInt("repeat_delay", m_repeatDelay);
    matchBool("numlock_by_default", m_numlockByDefault);

    emit inputChanged();
}

void Backend::saveInputFile() {
    const QString path = m_configRoot + "/hypr/input.lua";
    QString existing;
    QFile file(path);
    if (file.open(QIODevice::ReadOnly))
        existing = QString::fromUtf8(file.readAll());

    const QString startMarker = "-- BEGIN CONTROL INPUT";
    const QString endMarker = "-- END CONTROL INPUT";
    const int sIdx = existing.indexOf(startMarker);
    const int eIdx = existing.indexOf(endMarker);
    if (sIdx != -1 && eIdx != -1 && eIdx > sIdx) {
        existing.remove(sIdx, (eIdx + endMarker.length()) - sIdx);
        existing = existing.trimmed();
    }

    QString kbOptions = "omarchy:shift_caps_compose";
    if (m_kbLayout.contains(','))
        kbOptions += ",grp:alts_toggle";

    const QString block = QString(
        "\n%1\n"
        "hl.config({\n"
        "  input = {\n"
        "    kb_layout = \"%2\",\n"
        "    kb_variant = \"%3\",\n"
        "    kb_options = \"%4\",\n"
        "    repeat_rate = %5,\n"
        "    repeat_delay = %6,\n"
        "    numlock_by_default = %7,\n"
        "    sensitivity = %8,\n"
        "    accel_profile = \"%9\",\n"
        "    follow_mouse = %10,\n"
        "    touchpad = {\n"
        "      natural_scroll = %11,\n"
        "      scroll_factor = %12,\n"
        "      clickfinger_behavior = %13,\n"
        "      disable_while_typing = %14,\n"
        "    },\n"
        "  },\n"
        "})\n"
        "%15\n")
        .arg(startMarker)
        .arg(m_kbLayout, m_kbVariant, kbOptions)
        .arg(m_repeatRate)
        .arg(m_repeatDelay)
        .arg(m_numlockByDefault ? "true" : "false")
        .arg(m_mouseSensitivity, 0, 'f', 2)
        .arg(m_mouseAccelProfile)
        .arg(m_followMouse)
        .arg(m_naturalScroll ? "true" : "false")
        .arg(m_touchpadScrollFactor, 0, 'f', 2)
        .arg(m_clickfingerBehavior ? "true" : "false")
        .arg(m_disableWhileTyping ? "true" : "false")
        .arg(endMarker);

    writeAtomic(path, (existing.trimmed() + "\n" + block).toUtf8());
}

void Backend::setMouseSettings(double sensitivity, const QString &accelProfile, int followMouse) {
    recordUndoSnapshot(tr("Mouse settings"));
    m_mouseSensitivity = qBound(-1.0, sensitivity, 1.0);
    m_mouseAccelProfile = (accelProfile == "flat") ? "flat" : "adaptive";
    m_followMouse = qBound(0, followMouse, 3);
    saveInputFile();
    if (!m_dryRun)
        runCommand("hyprctl", {"reload"}, 2000);
    emit inputChanged();
    setStatus(tr("Saved mouse sensitivity (%1) and acceleration (%2)")
                  .arg(m_mouseSensitivity, 0, 'f', 2)
                  .arg(m_mouseAccelProfile));
}

void Backend::setTouchpadSettings(bool naturalScroll, double scrollFactor,
                                  bool clickfingerBehavior, bool disableWhileTyping) {
    recordUndoSnapshot(tr("Touchpad settings"));
    m_naturalScroll = naturalScroll;
    m_touchpadScrollFactor = qBound(0.1, scrollFactor, 2.5);
    m_clickfingerBehavior = clickfingerBehavior;
    m_disableWhileTyping = disableWhileTyping;
    saveInputFile();
    if (!m_dryRun)
        runCommand("hyprctl", {"reload"}, 2000);
    emit inputChanged();
    setStatus(tr("Saved touchpad scrolling and gesture preferences"));
}

void Backend::setTouchpadEnabled(bool enabled) {
    m_touchpadEnabled = enabled;
    setToggleFile("toggles/touchpad-disabled", !enabled);
    if (!m_dryRun)
        runCommand("omarchy", {"toggle", "touchpad", enabled ? "on" : "off"}, 2000);
    emit inputChanged();
    setStatus(enabled ? tr("Touchpad enabled") : tr("Touchpad disabled"));
}

void Backend::setTouchscreenEnabled(bool enabled) {
    m_touchscreenEnabled = enabled;
    setToggleFile("toggles/touchscreen-disabled", !enabled);
    if (!m_dryRun)
        runCommand("omarchy", {"toggle", "touchscreen", enabled ? "on" : "off"}, 2000);
    emit inputChanged();
    setStatus(enabled ? tr("Touchscreen enabled") : tr("Touchscreen disabled"));
}

void Backend::setKeyboardSettings(const QString &layout, const QString &variant,
                                  int repeatRate, int repeatDelay, bool numlockByDefault) {
    recordUndoSnapshot(tr("Keyboard settings"));
    m_kbLayout = layout.trimmed().isEmpty() ? "us" : layout.trimmed();
    m_kbVariant = variant.trimmed();
    m_repeatRate = qBound(10, repeatRate, 120);
    m_repeatDelay = qBound(100, repeatDelay, 1000);
    m_numlockByDefault = numlockByDefault;
    saveInputFile();
    if (!m_dryRun)
        runCommand("hyprctl", {"reload"}, 2000);
    emit inputChanged();
    setStatus(tr("Saved keyboard layout (%1) and repeat rate (%2/s)").arg(m_kbLayout).arg(m_repeatRate));
}

void Backend::loadNetworkAndBluetooth() {
    if (!m_dryRun) {
        const QString nmOut = runCommand("nmcli", {"-t", "-f", "WIFI,STATE", "general"}, 1500);
        if (!nmOut.isEmpty()) {
            m_wifiEnabled = nmOut.startsWith("enabled");
            m_wifiStatus = nmOut.section(':', 1);
        }
        const QString btOut = runCommand("bluetoothctl", {"show"}, 1500);
        if (!btOut.isEmpty()) {
            m_bluetoothEnabled = btOut.contains("Powered: yes");
            m_bluetoothStatus = m_bluetoothEnabled ? tr("Powered on") : tr("Powered off");
        }
    }
    emit networkChanged();
}

void Backend::setWifiEnabled(bool enabled) {
    m_wifiEnabled = enabled;
    m_wifiStatus = enabled ? tr("Enabled") : tr("Disabled");
    if (!m_dryRun)
        runCommand("nmcli", {"radio", "wifi", enabled ? "on" : "off"}, 2500);
    emit networkChanged();
    setStatus(enabled ? tr("Wi-Fi enabled") : tr("Wi-Fi turned off"));
}

void Backend::openNetworkPanel() {
    runDetachedCommand("omarchy-shell", {"shell", "toggle", "omarchy.network"});
    setStatus(tr("Toggled Omarchy Network panel"));
}

void Backend::setBluetoothEnabled(bool enabled) {
    m_bluetoothEnabled = enabled;
    m_bluetoothStatus = enabled ? tr("Powered on") : tr("Powered off");
    if (!m_dryRun)
        runCommand("bluetoothctl", {"power", enabled ? "on" : "off"}, 2500);
    emit networkChanged();
    setStatus(enabled ? tr("Bluetooth powered on") : tr("Bluetooth powered off"));
}

void Backend::openBluetoothPanel() {
    runDetachedCommand("omarchy-shell", {"shell", "toggle", "omarchy.bluetooth"});
    setStatus(tr("Toggled Omarchy Bluetooth panel"));
}

void Backend::loadShellConfig() {
    m_barVisible = !isToggleFilePresent("toggles/bar-off");
    m_fullscreenDesktop = isToggleFilePresent("toggles/hypr/window-no-gaps.lua") && !m_barVisible;
    m_doNotDisturb = isToggleFilePresent("toggles/notification-silencing");
    m_screensaverEnabled = !isToggleFilePresent("toggles/no-screensaver");
    m_crashCaptureEnabled = !isToggleFilePresent("toggles/no-crash-capture");

    QFile file(m_configRoot + "/omarchy/shell.json");
    if (file.open(QIODevice::ReadOnly)) {
        const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
        const QJsonObject idle = root.value("idle").toObject();
        if (idle.contains("screensaver"))
            m_screensaverTimeout = idle.value("screensaver").toInt(150);
        if (idle.contains("lock"))
            m_lockTimeout = idle.value("lock").toInt(300);

        const QJsonObject bar = root.value("bar").toObject();
        if (bar.contains("position"))
            m_barPosition = bar.value("position").toString("top");
        if (bar.contains("background"))
            m_barBackground = bar.value("background").toString("opaque");

        const QJsonObject layout = bar.value("layout").toObject();
        for (const QJsonValue &v : layout.value("center").toArray()) {
            const QJsonObject item = v.toObject();
            if (item.value("id").toString() == "omarchy.clock" && item.contains("format")) {
                m_clockFormat = item.value("format").toString();
            }
        }

        const QJsonObject dock = root.value("dock").toObject();
        if (dock.contains("position"))
            m_dockPosition = dock.value("position").toString("bottom");
    }

    emit shellChanged();
}

void Backend::saveShellConfig() {
    const QString path = m_configRoot + "/omarchy/shell.json";
    QJsonObject root;
    QFile file(path);
    if (file.open(QIODevice::ReadOnly)) {
        root = QJsonDocument::fromJson(file.readAll()).object();
        file.close();
    }
    if (!root.contains("version"))
        root["version"] = 1;

    QJsonObject idle = root.value("idle").toObject();
    idle["screensaver"] = m_screensaverTimeout;
    idle["lock"] = m_lockTimeout;
    root["idle"] = idle;

    QJsonObject bar = root.value("bar").toObject();
    bar["position"] = m_barPosition;
    bar["background"] = m_barBackground;

    QJsonObject layout = bar.value("layout").toObject();
    QJsonArray centerArr = layout.value("center").toArray();
    bool foundClock = false;
    for (int i = 0; i < centerArr.size(); ++i) {
        QJsonObject item = centerArr[i].toObject();
        if (item.value("id").toString() == "omarchy.clock") {
            item["format"] = m_clockFormat;
            centerArr[i] = item;
            foundClock = true;
        }
    }
    if (!foundClock) {
        QJsonObject clockObj;
        clockObj["id"] = "omarchy.clock";
        clockObj["format"] = m_clockFormat;
        centerArr.prepend(clockObj);
    }
    layout["center"] = centerArr;
    bar["layout"] = layout;
    root["bar"] = bar;

    QJsonObject dock = root.value("dock").toObject();
    dock["position"] = m_dockPosition;
    root["dock"] = dock;

    writeAtomic(path, QJsonDocument(root).toJson(QJsonDocument::Indented));
}

void Backend::setBarVisible(bool visible) {
    m_barVisible = visible;
    setToggleFile("toggles/bar-off", !visible);
    if (!m_dryRun)
        runCommand("omarchy", {"toggle", "bar", visible ? "off" : "on"}, 2000);
    emit shellChanged();
    setStatus(visible ? tr("Status bar shown") : tr("Status bar hidden"));
}

void Backend::setShellBarConfig(const QString &barPos, const QString &barBg,
                                const QString &dockPos, const QString &clockFmt) {
    recordUndoSnapshot(tr("Shell & bar settings"));
    if (!barPos.isEmpty())
        m_barPosition = barPos;
    if (!barBg.isEmpty())
        m_barBackground = barBg;
    if (!dockPos.isEmpty())
        m_dockPosition = dockPos;
    if (!clockFmt.trimmed().isEmpty())
        m_clockFormat = clockFmt.trimmed();
    saveShellConfig();
    emit shellChanged();
    setStatus(tr("Updated Omarchy shell bar and dock settings"));
}

void Backend::setFullscreenDesktop(bool enabled) {
    m_fullscreenDesktop = enabled;
    m_barVisible = !enabled;
    m_windowGapsEnabled = !enabled;
    setToggleFile("toggles/bar-off", enabled);
    setToggleFile("toggles/hypr/window-no-gaps.lua", enabled);
    if (!m_dryRun)
        runCommand("omarchy", {"toggle", "fullscreen", "desktop", enabled ? "on" : "off"}, 2000);
    emit shellChanged();
    emit personalizationChanged();
    setStatus(enabled ? tr("Fullscreen desktop mode enabled") : tr("Fullscreen desktop mode disabled"));
}

void Backend::setDoNotDisturb(bool enabled) {
    m_doNotDisturb = enabled;
    setToggleFile("toggles/notification-silencing", enabled);
    if (!m_dryRun)
        runCommand("omarchy", {"toggle", "notification", "silencing", enabled ? "on" : "off"}, 2000);
    emit shellChanged();
    setStatus(enabled ? tr("Do Not Disturb enabled") : tr("Notifications enabled"));
}

void Backend::setScreensaverEnabled(bool enabled) {
    m_screensaverEnabled = enabled;
    setToggleFile("toggles/no-screensaver", !enabled);
    if (!m_dryRun)
        runCommand("omarchy", {"toggle", "screensaver", enabled ? "on" : "off"}, 2000);
    emit shellChanged();
    setStatus(enabled ? tr("Screensaver enabled") : tr("Screensaver disabled"));
}

void Backend::setCrashCaptureEnabled(bool enabled) {
    m_crashCaptureEnabled = enabled;
    setToggleFile("toggles/no-crash-capture", !enabled);
    if (!m_dryRun)
        runCommand("omarchy", {"toggle", "crash", "capture", enabled ? "on" : "off"}, 2000);
    emit shellChanged();
    setStatus(enabled ? tr("Crash capture notifications enabled") : tr("Crash capture notifications disabled"));
}

void Backend::loadAutostartFile() {
    m_autostartApps.clear();
    QFile file(m_configRoot + "/hypr/autostart.lua");
    if (file.open(QIODevice::ReadOnly)) {
        const QString text = QString::fromUtf8(file.readAll());
        const QRegularExpression re(R"re(^\s*o\.launch_on_start\(\s*"([^"]+)"\s*\))re",
                                    QRegularExpression::MultilineOption);
        auto it = re.globalMatch(text);
        while (it.hasNext()) {
            const auto match = it.next();
            m_autostartApps.append(match.captured(1));
        }
    }
    emit autostartChanged();
}

void Backend::saveAutostartFile() {
    QByteArray out = "-- Extra autostart processes.\n";
    for (const QString &cmd : m_autostartApps)
        out += QString("o.launch_on_start(\"%1\")\n").arg(cmd).toUtf8();
    writeAtomic(m_configRoot + "/hypr/autostart.lua", out);
}

void Backend::addAutostartApp(const QString &command) {
    const QString clean = command.trimmed();
    if (clean.isEmpty() || m_autostartApps.contains(clean))
        return;
    recordUndoSnapshot(tr("Add startup app (%1)").arg(clean));
    m_autostartApps.append(clean);
    saveAutostartFile();
    emit autostartChanged();
    setStatus(tr("Added startup command: %1").arg(clean));
}

void Backend::removeAutostartApp(const QString &command) {
    if (!m_autostartApps.contains(command))
        return;
    recordUndoSnapshot(tr("Remove startup app (%1)").arg(command));
    m_autostartApps.removeAll(command);
    saveAutostartFile();
    emit autostartChanged();
    setStatus(tr("Removed startup command: %1").arg(command));
}

void Backend::loadKeybindings() {
    m_systemKeybindings.clear();
    if (!m_dryRun) {
        const QString kbOut = runCommand("omarchy", {"menu", "keybindings", "--print"}, 2500);
        for (const QString &line : kbOut.split('\n', Qt::SkipEmptyParts)) {
            const int arrowIdx = line.indexOf(u"→");
            if (arrowIdx != -1) {
                QVariantMap m;
                m["keys"] = line.left(arrowIdx).trimmed();
                m["description"] = line.mid(arrowIdx + 1).trimmed();
                m_systemKeybindings.append(m);
            }
        }
    }

    m_customKeybindings.clear();
    QFile file(m_configRoot + "/hypr/bindings.lua");
    if (file.open(QIODevice::ReadOnly)) {
        const QString text = QString::fromUtf8(file.readAll());
        const QRegularExpression re(R"re(^\s*o\.(bind|rebind)\(\s*"([^"]+)"\s*,\s*"([^"]*)"\s*,\s*"([^"]+)"\s*\))re",
                                    QRegularExpression::MultilineOption);
        auto it = re.globalMatch(text);
        while (it.hasNext()) {
            const auto match = it.next();
            QVariantMap item;
            item["mode"] = match.captured(1);
            item["keys"] = match.captured(2);
            item["label"] = match.captured(3);
            item["command"] = match.captured(4);
            m_customKeybindings.append(item);
        }
    }
    emit keybindingsChanged();
}

void Backend::saveBindingsFile() {
    const QString path = m_configRoot + "/hypr/bindings.lua";
    QString existing;
    QFile file(path);
    if (file.open(QIODevice::ReadOnly))
        existing = QString::fromUtf8(file.readAll());

    const QString startMarker = "-- BEGIN CONTROL BINDINGS";
    const QString endMarker = "-- END CONTROL BINDINGS";
    const int sIdx = existing.indexOf(startMarker);
    const int eIdx = existing.indexOf(endMarker);
    if (sIdx != -1 && eIdx != -1 && eIdx > sIdx) {
        existing.remove(sIdx, (eIdx + endMarker.length()) - sIdx);
        existing = existing.trimmed();
    }

    QString block = "\n" + startMarker + "\n";
    for (const QVariant &v : m_customKeybindings) {
        const QVariantMap item = v.toMap();
        const QString mode = item["mode"].toString() == "rebind" ? "rebind" : "bind";
        block += QString("o.%1(\"%2\", \"%3\", \"%4\")\n")
                     .arg(mode, item["keys"].toString(), item["label"].toString(), item["command"].toString());
    }
    block += endMarker + "\n";

    writeAtomic(path, (existing.trimmed() + "\n" + block).toUtf8());
    if (!m_dryRun)
        runCommand("hyprctl", {"reload"}, 2000);
}

void Backend::addCustomKeybinding(const QString &mode, const QString &keys,
                                  const QString &label, const QString &command) {
    const QString cleanKeys = keys.trimmed().toUpper();
    const QString cleanCmd = command.trimmed();
    if (cleanKeys.isEmpty() || cleanCmd.isEmpty())
        return;

    recordUndoSnapshot(tr("Keybinding (%1)").arg(cleanKeys));
    for (int i = m_customKeybindings.size() - 1; i >= 0; --i) {
        if (m_customKeybindings[i].toMap().value("keys").toString().compare(cleanKeys, Qt::CaseInsensitive) == 0)
            m_customKeybindings.removeAt(i);
    }

    QVariantMap item;
    item["mode"] = (mode == "rebind") ? "rebind" : "bind";
    item["keys"] = cleanKeys;
    item["label"] = label.trimmed().isEmpty() ? cleanCmd : label.trimmed();
    item["command"] = cleanCmd;
    m_customKeybindings.append(item);

    saveBindingsFile();
    emit keybindingsChanged();
    setStatus(tr("Saved keybinding %1 → %2").arg(cleanKeys, cleanCmd));
}

void Backend::removeCustomKeybinding(const QString &keys) {
    recordUndoSnapshot(tr("Remove keybinding (%1)").arg(keys));
    for (int i = m_customKeybindings.size() - 1; i >= 0; --i) {
        if (m_customKeybindings[i].toMap().value("keys").toString().compare(keys, Qt::CaseInsensitive) == 0)
            m_customKeybindings.removeAt(i);
    }
    saveBindingsFile();
    emit keybindingsChanged();
    setStatus(tr("Removed custom keybinding %1").arg(keys));
}

void Backend::loadLanguages() {
    m_availableLanguages.clear();
    const QString omarchyPath = qEnvironmentVariable("OMARCHY_PATH", "/usr/share/omarchy");
    QFile reg(omarchyPath + "/default/i18n/locales.json");
    if (reg.open(QIODevice::ReadOnly)) {
        const QJsonObject obj = QJsonDocument::fromJson(reg.readAll()).object();
        for (auto it = obj.begin(); it != obj.end(); ++it) {
            const QJsonObject info = it.value().toObject();
            QVariantMap item;
            item["code"] = it.key();
            item["name"] = info.value("name").toString();
            item["englishName"] = info.value("englishName").toString();
            m_availableLanguages.append(item);
        }
    }
    if (m_availableLanguages.isEmpty()) {
        m_availableLanguages.append(QVariantMap{{"code", "en"}, {"name", "English"}, {"englishName", "English"}});
        m_availableLanguages.append(QVariantMap{{"code", "da"}, {"name", "Dansk"}, {"englishName", "Danish"}});
    }
}

void Backend::setSystemLanguage(const QString &code) {
    if (code.trimmed().isEmpty())
        return;
    recordUndoSnapshot(tr("System language (%1)").arg(code));
    m_currentLanguage = code.trimmed();
    writeAtomic(m_configRoot + "/omarchy/language", (m_currentLanguage + "\n").toUtf8());
    if (!m_dryRun)
        runDetachedCommand("omarchy", {"language", m_currentLanguage});
    emit languageChanged();
    setStatus(tr("System language changed to %1").arg(m_currentLanguage));
}

void Backend::refreshProcesses() {
    loadMetrics();
    m_processes.clear();
    m_openWindows.clear();

    if (!m_dryRun) {
        const QString psOut = runCommand("ps", {"-eo", "pid,pcpu,rss,user,comm", "--sort=-pcpu", "--no-headers"}, 2000);
        const QStringList lines = psOut.split('\n', Qt::SkipEmptyParts);
        const int limit = qMin(45, lines.size());
        for (int i = 0; i < limit; ++i) {
            const QStringList parts = lines[i].simplified().split(' ');
            if (parts.size() >= 5) {
                QVariantMap proc;
                proc["pid"] = parts[0].toInt();
                proc["cpu"] = parts[1].toDouble();
                proc["memMb"] = QString::number(parts[2].toLongLong() / 1024.0, 'f', 1);
                proc["user"] = parts[3];
                proc["name"] = parts.mid(4).join(' ');
                m_processes.append(proc);
            }
        }

        const QString clientsJson = runCommand("hyprctl", {"clients", "-j"}, 1500);
        const QJsonArray arr = QJsonDocument::fromJson(clientsJson.toUtf8()).array();
        for (const QJsonValue &val : arr) {
            const QJsonObject obj = val.toObject();
            const QString title = obj.value("title").toString();
            if (title.isEmpty())
                continue;
            QVariantMap win;
            win["address"] = obj.value("address").toString();
            win["title"] = title;
            win["appClass"] = obj.value("class").toString();
            win["workspace"] = obj.value("workspace").toObject().value("name").toString();
            win["pid"] = obj.value("pid").toInt();
            m_openWindows.append(win);
        }
    }
    emit processesChanged();
}

bool Backend::terminateProcess(int pid, bool force) {
    if (pid <= 1 || pid == QCoreApplication::applicationPid()) {
        setStatus(tr("Cannot terminate protected process %1").arg(pid));
        return false;
    }
    if (!m_dryRun) {
        const int sig = force ? SIGKILL : SIGTERM;
        if (::kill(pid, sig) != 0) {
            setStatus(tr("Failed to terminate process %1 (permission denied or already exited)").arg(pid));
            return false;
        }
    }
    refreshProcesses();
    setStatus(force ? tr("Force killed process %1").arg(pid) : tr("Sent terminate signal to process %1").arg(pid));
    return true;
}

void Backend::closeHyprlandWindow(const QString &address) {
    if (address.isEmpty())
        return;
    if (!m_dryRun)
        runCommand("hyprctl", {"dispatch", "closewindow", "address:" + address}, 1500);
    refreshProcesses();
    setStatus(tr("Closed window %1").arg(address));
}

void Backend::launchSystemTool(const QString &toolName) {
    if (toolName == "btop")
        runDetachedCommand("alacritty", {"-e", "btop"});
    else if (toolName == "terminal")
        runDetachedCommand("alacritty", {});
    else if (toolName == "reload-hyprland")
        runCommand("hyprctl", {"reload"}, 2000);
    else if (toolName == "restart-shell")
        runDetachedCommand("omarchy", {"restart", "shell"});
    setStatus(tr("Launched %1").arg(toolName));
}

QVariantMap Backend::toStatusMap() const {
    return {
        {"hostname", m_hostname},
        {"kernel", m_kernelVersion},
        {"cpuModel", m_cpuModel},
        {"omarchyVersion", m_omarchyVersion},
        {"cpuUsagePercent", m_cpuUsagePercent},
        {"memoryUsagePercent", m_memoryUsagePercent},
        {"diskUsagePercent", m_diskUsagePercent},
        {"theme", m_currentTheme},
        {"font", m_currentFont},
        {"cornersMode", m_cornersMode},
        {"opacityMode", m_opacityMode},
        {"animationsEnabled", m_animationsEnabled},
        {"windowGapsEnabled", m_windowGapsEnabled},
        {"workspaceLayout", m_workspaceLayout},
        {"gapsIn", m_gapsIn},
        {"gapsOut", m_gapsOut},
        {"borderSize", m_borderSize},
        {"rounding", m_rounding},
        {"mouseSensitivity", m_mouseSensitivity},
        {"mouseAccelProfile", m_mouseAccelProfile},
        {"naturalScroll", m_naturalScroll},
        {"kbLayout", m_kbLayout},
        {"repeatRate", m_repeatRate},
        {"repeatDelay", m_repeatDelay},
        {"outputVolume", m_outputVolume},
        {"outputMuted", m_outputMuted},
        {"brightness", m_brightness},
        {"nightlightEnabled", m_nightlightEnabled},
        {"nightlightTemp", m_nightlightTemp},
        {"powerProfile", m_powerProfile},
        {"lidCloseAction", m_lidCloseAction},
        {"screensaverTimeout", m_screensaverTimeout},
        {"displayTimeout", m_lockTimeout},
        {"stayAwake", m_stayAwake},
        {"wifiEnabled", m_wifiEnabled},
        {"bluetoothEnabled", m_bluetoothEnabled},
        {"barVisible", m_barVisible},
        {"barPosition", m_barPosition},
        {"language", m_currentLanguage}
    };
}

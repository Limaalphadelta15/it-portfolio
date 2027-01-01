// control — Windows 11-style device settings and system control center for Omarchy.

#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QIcon>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QTextStream>
#include <QUrl>

#include "backend.h"
#include "theme.h"
#include "translator.h"

static int runCli(int argc, char *argv[]) {
    QStringList args;
    for (int i = 1; i < argc; ++i)
        args.append(QString::fromUtf8(argv[i]));

    if (args.contains("--help") || args.contains("-h")) {
        QTextStream out(stdout);
        out << "Usage:\n"
            << "  control [open]                         Launch the Control GUI\n"
            << "  control status [--json]                Print all device settings\n"
            << "  control set <key> <value> [--json]     Change a setting headlessly\n"
            << "  control skill install                  Install agent skill\n";
        return 0;
    }

    const QString cmd = args.value(0);
    if (cmd == "skill" && args.value(1) == "install") {
        const QString skillDir = QDir::homePath() + "/.agents/skills/control";
        QDir().mkpath(skillDir);
        QFile f(skillDir + "/SKILL.md");
        if (f.open(QIODevice::WriteOnly)) {
            f.write("---\nname: control\ndescription: Inspect and tweak Omarchy device settings via the control CLI or GUI.\n---\n\n"
                    "# Control\n\nUse `control status --json` to inspect settings and `control set <key> <value> --json` to update settings.\n");
            f.close();
        }
        QTextStream(stdout) << "Installed skill to " << skillDir << "/SKILL.md\n";
        return 0;
    }

    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    Backend backend;

    if (cmd == "status") {
        const QJsonObject obj = QJsonObject::fromVariantMap(backend.toStatusMap());
        QTextStream(stdout) << QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Indented));
        return 0;
    }

    if (cmd == "set") {
        const QString key = args.value(1);
        const QString val = args.value(2);
        if (key.isEmpty() || val.isEmpty()) {
            QTextStream(stderr) << "Error: control set requires <key> <value>\n";
            return 1;
        }
        if (key == "theme") backend.setTheme(val);
        else if (key == "font") backend.setFont(val);
        else if (key == "corners") backend.setCornersMode(val);
        else if (key == "opacity") backend.setOpacityMode(val);
        else if (key == "animations") backend.setAnimationsEnabled(val == "on" || val == "true" || val == "1");
        else if (key == "gaps") backend.setWindowGapsEnabled(val == "on" || val == "true" || val == "1");
        else if (key == "layout") backend.setWorkspaceLayout(val);
        else if (key == "volume") backend.setOutputVolume(val.toInt());
        else if (key == "brightness") backend.setBrightness(val.toInt());
        else if (key == "power") backend.setPowerProfile(val);
        else if (key == "lid") backend.setLidCloseAction(val);
        else if (key == "display-timeout") backend.setDisplayTimeoutPreset(val.toInt());
        else if (key == "language") backend.setSystemLanguage(val);
        else {
            QTextStream(stderr) << "Unknown setting key: " << key << "\n";
            return 1;
        }
        QJsonObject res{{"ok", true}, {"key", key}, {"value", val}, {"status", backend.statusMessage()}};
        QTextStream(stdout) << QString::fromUtf8(QJsonDocument(res).toJson(QJsonDocument::Compact)) << "\n";
        return 0;
    }

    return 1;
}

int main(int argc, char *argv[]) {
    if (argc > 1) {
        const QString first = QString::fromUtf8(argv[1]);
        if (first == "status" || first == "set" || first == "skill" || first == "--help" || first == "-h") {
            return runCli(argc, argv);
        }
    }

    QGuiApplication app(argc, argv);
    app.setApplicationName("control");
    app.setApplicationVersion("0.1.0");

    // Matches the window to control.desktop, so the compositor (Wayland app_id)
    // and the launcher pick up the installed icon.
    app.setDesktopFileName("control");
    app.setWindowIcon(QIcon::fromTheme("control"));

    QQuickStyle::setStyle("Material");

    Translator translator;
    app.installTranslator(&translator);

    Theme theme;
    Backend backend;

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;

    return app.exec();
}

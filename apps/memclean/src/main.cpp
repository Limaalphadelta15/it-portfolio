// memclean — watches what each app costs in memory, CPU, and battery, and
// closes, freezes, or trims the expensive ones, by hand or on Autopilot.

#include <QGuiApplication>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>
#include <QThread>
#include <QUrl>
#include <algorithm>
#include <cstdio>
#include <cstring>

#include "backend.h"
#include "theme.h"
#include "translator.h"

namespace {

void usage(FILE *out) {
    std::fputs("Usage: memclean [open]          open the window\n"
               "       memclean status [--json] what each app costs right now\n",
               out);
}

// Two samples a second apart give CPU rates; no display needed, so agents
// and scripts can ask too.
int status(bool json) {
    Backend backend(Sampler(), {}, false);
    QThread::msleep(1000);
    backend.refresh();
    const QVariantMap system = backend.system();
    QJsonArray apps;
    for (const auto &row : backend.apps()) {
        const QVariantMap app = row.toMap();
        apps.append(QJsonObject{
            {"name", app["name"].toString()},
            {"memoryBytes", app["memory"].toDouble()},
            {"cpuPercent", app["cpu"].toDouble()},
            {"watts", app["watts"].toDouble()},
            {"impact", app["impact"].toDouble()},
            {"frozen", app["frozen"].toBool()},
            {"protected", app["protected"].toBool()},
            {"cgroup", app["id"].toString()},
        });
    }
    if (!backend.error().isEmpty()) {
        std::fprintf(stderr, "%s\n", qPrintable(backend.error()));
        return 1;
    }
    if (json) {
        QJsonObject out = QJsonObject::fromVariantMap(system);
        out["apps"] = apps;
        std::fputs(QJsonDocument(out).toJson(QJsonDocument::Indented).constData(), stdout);
        return 0;
    }
    std::printf("Memory %s of %s · CPU %.0f%%%s\n\n", qPrintable(backend.formatBytes(system["memUsed"].toDouble())),
                qPrintable(backend.formatBytes(system["memTotal"].toDouble())), system["cpuPercent"].toDouble(),
                system["onBattery"].toBool() ? qPrintable(QString(" · %1 W").arg(system["watts"].toDouble(), 0, 'f', 1)) : "");
    // Padded as QStrings, since printf pads bytes and names may not be ASCII.
    std::printf("%s\n", qPrintable(QString("APP").leftJustified(28) + QString("MEMORY").rightJustified(10) +
                                     QString("CPU").rightJustified(8) + QString("IMPACT").rightJustified(9)));
    for (const auto &value : apps) {
        const QJsonObject app = value.toObject();
        std::printf("%s\n", qPrintable(app["name"].toString().left(27).leftJustified(28) +
                                         backend.formatBytes(app["memoryBytes"].toDouble()).rightJustified(10) +
                                         QString::asprintf("%.1f%%", app["cpuPercent"].toDouble()).rightJustified(8) +
                                         QString::asprintf("%.1f", app["impact"].toDouble()).rightJustified(9) +
                                         (app["frozen"].toBool() ? "  frozen" : "")));
    }
    return 0;
}

} // namespace

int main(int argc, char *argv[]) {
    const QString command = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QString("open");
    const bool headless = command != "open";
    if (headless)
        qputenv("QT_QPA_PLATFORM", "offscreen");

    QGuiApplication app(argc, argv);
    app.setApplicationName("memclean");
    app.setOrganizationName("memclean");
    app.setApplicationVersion("0.1.0");

    if (command == "status")
        return status(app.arguments().contains("--json"));
    if (command == "--help" || command == "-h" || command == "help") {
        usage(stdout);
        return 0;
    }
    if (command != "open") {
        usage(stderr);
        return 1;
    }

    // Matches the window to memclean.desktop, so the compositor (Wayland
    // app_id) and the launcher pick up the installed icon.
    app.setDesktopFileName("memclean");
    app.setWindowIcon(QIcon::fromTheme("memclean"));

    QQuickStyle::setStyle("Material");

    // Installed before anything is translated, and every qsTr() binding is
    // re-evaluated when the Omarchy language changes.
    // MEMCLEAN_LANGUAGE_FILE points at another language file, to check a
    // translation without changing the desktop's language.
    Translator translator(qEnvironmentVariable("MEMCLEAN_LANGUAGE_FILE"));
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

    // MEMCLEAN_SCREENSHOT=file.png saves the window after a few samples and
    // quits, for the README and for checking the layout offscreen.
    if (const QString shot = qEnvironmentVariable("MEMCLEAN_SCREENSHOT"); !shot.isEmpty()) {
        QTimer::singleShot(qEnvironmentVariableIntValue("MEMCLEAN_SCREENSHOT_DELAY") ?: 5000, &app, [&engine, shot] {
            if (auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first()))
                window->grabWindow().save(shot);
            QCoreApplication::quit();
        });
    }

    return app.exec();
}

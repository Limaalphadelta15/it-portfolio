#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include "backend.h"
#include "theme.h"
#include "translator.h"

class ControlTests : public QObject {
    Q_OBJECT

private slots:
    void backendPersistsLookAndFeelAndSupportsUndoRedo()
    {
        QTemporaryDir dir;
        const QString cfg = dir.path() + "/config";
        const QString state = dir.path() + "/state";
        Backend backend(cfg, state, true);

        backend.setLookAndFeel(8, 16, 3, 10, true, 0.25, 0.75);
        QCOMPARE(backend.gapsIn(), 8);
        QCOMPARE(backend.gapsOut(), 16);
        QCOMPARE(backend.borderSize(), 3);
        QCOMPARE(backend.rounding(), 10);
        QCOMPARE(backend.dimInactive(), true);
        QVERIFY(backend.canUndo());

        // Reload in a fresh instance to verify file parsing
        Backend reloaded(cfg, state, true);
        QCOMPARE(reloaded.gapsIn(), 8);
        QCOMPARE(reloaded.gapsOut(), 16);
        QCOMPARE(reloaded.borderSize(), 3);
        QCOMPARE(reloaded.rounding(), 10);
        QCOMPARE(reloaded.dimInactive(), true);

        backend.undo();
        QVERIFY(backend.canRedo());
        backend.redo();
        QCOMPARE(backend.gapsIn(), 8);
    }

    void backendPersistsMouseTouchpadAndKeyboardSettings()
    {
        QTemporaryDir dir;
        const QString cfg = dir.path() + "/config";
        const QString state = dir.path() + "/state";
        Backend backend(cfg, state, true);

        backend.setMouseSettings(0.45, "flat", 0);
        backend.setTouchpadSettings(true, 0.65, true, false);
        backend.setKeyboardSettings("us,dk", "intl", 55, 220, false);

        Backend reloaded(cfg, state, true);
        QCOMPARE(reloaded.mouseSensitivity(), 0.45);
        QCOMPARE(reloaded.mouseAccelProfile(), QString("flat"));
        QCOMPARE(reloaded.followMouse(), 0);
        QCOMPARE(reloaded.naturalScroll(), true);
        QCOMPARE(reloaded.touchpadScrollFactor(), 0.65);
        QCOMPARE(reloaded.kbLayout(), QString("us,dk"));
        QCOMPARE(reloaded.kbVariant(), QString("intl"));
        QCOMPARE(reloaded.repeatRate(), 55);
        QCOMPARE(reloaded.repeatDelay(), 220);
        QCOMPARE(reloaded.numlockByDefault(), false);
    }

    void backendPersistsShellAutostartAndCustomKeybindings()
    {
        QTemporaryDir dir;
        const QString cfg = dir.path() + "/config";
        const QString state = dir.path() + "/state";
        Backend backend(cfg, state, true);

        backend.setIdleTimeouts(180, 600);
        backend.setLidCloseAction("dpms");
        backend.setShellBarConfig("bottom", "glassy", "left", "HH:mm");
        backend.addAutostartApp("my-daemon --watch");
        backend.addCustomKeybinding("bind", "SUPER + SHIFT + G", "Control Panel", "control");

        Backend reloaded(cfg, state, true);
        QCOMPARE(reloaded.screensaverTimeout(), 180);
        QCOMPARE(reloaded.lockTimeout(), 600);
        QCOMPARE(reloaded.lidCloseAction(), QString("dpms"));
        QCOMPARE(reloaded.barPosition(), QString("bottom"));
        QCOMPARE(reloaded.barBackground(), QString("glassy"));
        QCOMPARE(reloaded.dockPosition(), QString("left"));
        QCOMPARE(reloaded.clockFormat(), QString("HH:mm"));
        QVERIFY(reloaded.autostartApps().contains("my-daemon --watch"));
        QCOMPARE(reloaded.customKeybindings().size(), 1);
        QCOMPARE(reloaded.customKeybindings().first().toMap().value("keys").toString(), QString("SUPER + SHIFT + G"));

        reloaded.setDisplayTimeoutPreset(0);
        QCOMPARE(reloaded.lockTimeout(), 0);
        QCOMPARE(reloaded.stayAwake(), true);

        reloaded.setLidCloseAction("suspend");
        QCOMPARE(reloaded.lidCloseAction(), QString("suspend"));
        reloaded.removeAutostartApp("my-daemon --watch");
        QVERIFY(reloaded.autostartApps().isEmpty());
        reloaded.removeCustomKeybinding("SUPER + SHIFT + G");
        QVERIFY(reloaded.customKeybindings().isEmpty());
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
        QDir(dir.path()).mkpath("theme");
        QFile colors(dir.path() + "/theme/colors.toml");
        QVERIFY(colors.open(QIODevice::WriteOnly));
        colors.write("accent = \"#112233\"\n");
        colors.close();

        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#112233"));
        QCOMPARE(theme.accentForeground(), QString("white"));
    }

    void themeFollowsHyprlandRounding()
    {
        QTemporaryDir dir;
        const QString response = dir.filePath("response.json"), command = dir.filePath("hyprctl");
        auto write = [](const QString &path, const QByteArray &data) {
            QFile file(path);
            return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
        };
        QVERIFY(write(command, "#!/bin/sh\ncat '" + response.toUtf8() + "'\n"));
        QVERIFY(QFile::setPermissions(command, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        QVERIFY(write(response, "{\"int\":0}"));

        Theme theme(dir.path(), nullptr, command);
        QCOMPARE(theme.radius(), 0);
        QVERIFY(write(response, "{\"int\":6}"));
        QTRY_COMPARE(theme.radius(), 6);
    }

    void translatorFallsBackToEnglish()
    {
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("en"));
        QVERIFY(translator.translate("Main", "Save").isNull());
    }

    void translatorFollowsTheLanguageFile()
    {
        QTemporaryDir dir;
        write(dir.path() + "/language", "pt-BR\n");
        write(dir.path() + "/pt.json", R"({"Save": "Guardar", "Open": "Abrir"})");
        write(dir.path() + "/pt-BR.json", R"({"Save": "Salvar"})");

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("pt-BR"));
        QCOMPARE(translator.translate("Main", "Save"), QString("Salvar"));
        QCOMPARE(translator.translate("Main", "Open"), QString("Abrir"));
        QVERIFY(translator.translate("Main", "Quit").isNull());
    }

    void translatorPicksPluralForms()
    {
        QTemporaryDir dir;
        write(dir.path() + "/language", "ru\n");
        write(dir.path() + "/en.json", R"({"%n clips": {"one": "%n clip", "other": "%n clips"}})");
        write(dir.path() + "/ru.json", R"({"%n clips": {"one": "%n клип", "few": "%n клипа", "many": "%n клипов", "other": "%n клипа"}})");

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 21), QString("%n клип"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 22), QString("%n клипа"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 25), QString("%n клипов"));
        QCOMPARE(Translator::pluralCategory("ar", 11), QString("many"));
        QCOMPARE(Translator::pluralCategory("ja", 1), QString("other"));
    }

private:
    static void write(const QString &path, const QByteArray &contents)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(contents);
    }
};

QTEST_MAIN(ControlTests)
#include "control_tests.moc"

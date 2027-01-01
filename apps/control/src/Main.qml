import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1180
    height: 780
    minimumWidth: 860
    minimumHeight: 560
    visible: true
    title: qsTr("Omarchy Control")
    color: "#0e0e10"

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    property bool helpVisible: false
    property real pointerX: width / 2
    property real pointerY: height / 2
    property bool pointerInside: false

    // Temporary UI state for staged form edits
    property int selectedMonitorIndex: 0
    property string editMonitorMode: backend.monitors.length > 0 ? backend.monitors[0].mode : "1920x1080@60"
    property double editMonitorScale: backend.monitors.length > 0 ? backend.monitors[0].scale : 1.0
    property int editMonitorTransform: backend.monitors.length > 0 ? backend.monitors[0].transform : 0
    property int editGdkScale: backend.gdkScale

    property int editGapsIn: backend.gapsIn
    property int editGapsOut: backend.gapsOut
    property int editBorderSize: backend.borderSize
    property int editRounding: backend.rounding
    property bool editDimInactive: backend.dimInactive
    property double editDimStrength: backend.dimStrength
    property double editColumnWidth: backend.scrollingColumnWidth

    property double editMouseSensitivity: backend.mouseSensitivity
    property string editMouseAccel: backend.mouseAccelProfile
    property int editFollowMouse: backend.followMouse

    property bool editNaturalScroll: backend.naturalScroll
    property double editScrollFactor: backend.touchpadScrollFactor
    property bool editClickfinger: backend.clickfingerBehavior
    property bool editDisableWhileTyping: backend.disableWhileTyping

    property string editKbLayout: backend.kbLayout
    property string editKbVariant: backend.kbVariant
    property int editRepeatRate: backend.repeatRate
    property int editRepeatDelay: backend.repeatDelay
    property bool editNumlock: backend.numlockByDefault

    Connections {
        target: backend
        function onLookAndFeelChanged() {
            win.editGapsIn = backend.gapsIn
            win.editGapsOut = backend.gapsOut
            win.editBorderSize = backend.borderSize
            win.editRounding = backend.rounding
            win.editDimInactive = backend.dimInactive
            win.editDimStrength = backend.dimStrength
            win.editColumnWidth = backend.scrollingColumnWidth
        }
        function onInputChanged() {
            win.editMouseSensitivity = backend.mouseSensitivity
            win.editMouseAccel = backend.mouseAccelProfile
            win.editFollowMouse = backend.followMouse
            win.editNaturalScroll = backend.naturalScroll
            win.editScrollFactor = backend.touchpadScrollFactor
            win.editClickfinger = backend.clickfingerBehavior
            win.editDisableWhileTyping = backend.disableWhileTyping
            win.editKbLayout = backend.kbLayout
            win.editKbVariant = backend.kbVariant
            win.editRepeatRate = backend.repeatRate
            win.editRepeatDelay = backend.repeatDelay
            win.editNumlock = backend.numlockByDefault
        }
    }

    function cardVisible(cat, keywords) {
        var q = backend.searchQuery.trim().toLowerCase()
        if (q.length === 0)
            return backend.activeCategory === cat
        return keywords.toLowerCase().indexOf(q) !== -1
    }

    function formatNumber(val, decimals) {
        var _lang = translator.language
        return Number(val).toLocaleString(Qt.locale(), 'f', decimals)
    }

    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut { sequence: "Escape"; context: Qt.ApplicationShortcut; onActivated: { if (win.helpVisible) win.helpVisible = false; else searchInput.text = "" } }
    Shortcut { sequence: "Q"; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }
    Shortcut { sequence: "Space"; context: Qt.ApplicationShortcut; onActivated: backend.primaryAction() }
    Shortcut { sequence: "/"; context: Qt.ApplicationShortcut; onActivated: searchInput.forceActiveFocus() }
    Shortcut { sequences: [StandardKey.Undo]; context: Qt.ApplicationShortcut; onActivated: backend.undo() }
    Shortcut { sequences: [StandardKey.Redo]; context: Qt.ApplicationShortcut; onActivated: backend.redo() }

    Shortcut { sequence: "1"; context: Qt.ApplicationShortcut; onActivated: { searchInput.text = ""; backend.activeCategory = "system" } }
    Shortcut { sequence: "2"; context: Qt.ApplicationShortcut; onActivated: { searchInput.text = ""; backend.activeCategory = "personalization" } }
    Shortcut { sequence: "3"; context: Qt.ApplicationShortcut; onActivated: { searchInput.text = ""; backend.activeCategory = "devices" } }
    Shortcut { sequence: "4"; context: Qt.ApplicationShortcut; onActivated: { searchInput.text = ""; backend.activeCategory = "network" } }
    Shortcut { sequence: "5"; context: Qt.ApplicationShortcut; onActivated: { searchInput.text = ""; backend.activeCategory = "shell" } }
    Shortcut { sequence: "6"; context: Qt.ApplicationShortcut; onActivated: { searchInput.text = ""; backend.activeCategory = "keybindings" } }
    Shortcut { sequence: "7"; context: Qt.ApplicationShortcut; onActivated: { searchInput.text = ""; backend.activeCategory = "language" } }
    Shortcut { sequence: "8"; context: Qt.ApplicationShortcut; onActivated: { searchInput.text = ""; backend.activeCategory = "tasks" } }

    Item {
        id: rootItem
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        HoverHandler {
            id: rootHover
            onPointChanged: {
                win.pointerX = point.position.x
                win.pointerY = point.position.y
                win.pointerInside = true
            }
        }

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            // Top Windows 11-style Device Header Bar
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 74
                color: "#141418"

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 22
                    anchors.rightMargin: 22
                    spacing: 18

                    Rectangle {
                        width: 44
                        height: 44
                        radius: theme.radius
                        color: theme.accent

                        Text {
                            anchors.centerIn: parent
                            text: "⚙"
                            font.pixelSize: 24
                            color: theme.accentForeground
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 160
                        spacing: 2
                        Text {
                            Layout.fillWidth: true
                            text: backend.hostname + " — " + backend.omarchyVersion
                            font.pixelSize: 16
                            font.bold: true
                            color: "#f4f4f6"
                            elide: Text.ElideRight
                        }
                        Text {
                            Layout.fillWidth: true
                            text: backend.cpuModel + " • " + backend.kernelVersion
                            font.pixelSize: 12
                            color: "#9a9aa6"
                            elide: Text.ElideRight
                        }
                    }

                    // Live System Badges (CPU, RAM, Theme)
                    Repeater {
                        model: [
                            { label: qsTr("CPU"), value: win.formatNumber(backend.cpuUsagePercent, 0) + "%" },
                            { label: qsTr("Memory"), value: win.formatNumber(backend.memoryUsagePercent, 0) + "%" },
                            { label: qsTr("Theme"), value: backend.currentTheme }
                        ]
                        delegate: Rectangle {
                            height: 36
                            implicitWidth: badgeRow.implicitWidth + 20
                            radius: theme.radius
                            color: "#1e1e24"
                            border.color: "#2b2b33"
                            border.width: 1

                            RowLayout {
                                id: badgeRow
                                anchors.centerIn: parent
                                spacing: 6
                                Text {
                                    text: modelData.label + ":"
                                    font.pixelSize: 12
                                    color: "#8e8e9a"
                                }
                                Text {
                                    text: modelData.value
                                    font.pixelSize: 12
                                    font.bold: true
                                    color: theme.accent
                                }
                            }
                        }
                    }

                    RowLayout {
                        spacing: 6
                        Button {
                            text: qsTr("Undo")
                            leftPadding: 10; rightPadding: 10
                            enabled: backend.canUndo
                            onClicked: backend.undo()
                        }
                        Button {
                            text: qsTr("Redo")
                            leftPadding: 10; rightPadding: 10
                            enabled: backend.canRedo
                            onClicked: backend.redo()
                        }
                        Button {
                            text: qsTr("Refresh")
                            leftPadding: 10; rightPadding: 10
                            onClicked: backend.primaryAction()
                        }
                        Button {
                            text: "?"
                            leftPadding: 10; rightPadding: 10
                            ToolTip.visible: hovered
                            ToolTip.text: qsTr("Shortcuts")
                            onClicked: win.helpVisible = !win.helpVisible
                        }
                    }
                }

                Rectangle {
                    anchors.bottom: parent.bottom
                    width: parent.width
                    height: 1
                    color: "#26262e"
                }
            }

            // Main Split Area: Left Navigation Sidebar + Right Scrollable Cards
            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0

                // Left Sidebar (Windows 11 Settings style)
                Rectangle {
                    Layout.preferredWidth: 270
                    Layout.fillHeight: true
                    color: "#121216"

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 10

                        TextField {
                            id: searchInput
                            Layout.fillWidth: true
                            placeholderText: qsTr("Find a setting...")
                            text: backend.searchQuery
                            onTextChanged: backend.searchQuery = text
                        }

                        ListView {
                            id: navList
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            spacing: 4
                            model: [
                                { id: "system", icon: "🖥", title: qsTr("System & Display"), key: "1" },
                                { id: "personalization", icon: "🎨", title: qsTr("Personalization"), key: "2" },
                                { id: "devices", icon: "🖱", title: qsTr("Bluetooth & Devices"), key: "3" },
                                { id: "network", icon: "🌐", title: qsTr("Network & Internet"), key: "4" },
                                { id: "shell", icon: "🪟", title: qsTr("Shell, Bar & Startup"), key: "5" },
                                { id: "keybindings", icon: "⌨", title: qsTr("Keybindings"), key: "6" },
                                { id: "language", icon: "🌍", title: qsTr("Time & Language"), key: "7" },
                                { id: "tasks", icon: "📊", title: qsTr("Task Manager"), key: "8" }
                            ]

                            delegate: Item {
                                width: navList.width
                                height: 44

                                Rectangle {
                                    anchors.fill: parent
                                    radius: theme.radius
                                    color: backend.activeCategory === modelData.id && backend.searchQuery.length === 0
                                           ? "#23232c"
                                           : (navMouse.containsMouse ? "#1a1a22" : "transparent")

                                    // Windows 11 active indicator pill on the leading edge
                                    Rectangle {
                                        width: 4
                                        height: 22
                                        radius: Math.min(2, theme.radius)
                                        anchors.left: parent.left
                                        anchors.leftMargin: 4
                                        anchors.verticalCenter: parent.verticalCenter
                                        color: theme.accent
                                        visible: backend.activeCategory === modelData.id && backend.searchQuery.length === 0
                                    }

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 16
                                        anchors.rightMargin: 12
                                        spacing: 12

                                        Text {
                                            text: modelData.icon
                                            font.pixelSize: 16
                                        }
                                        Text {
                                            Layout.fillWidth: true
                                            text: modelData.title
                                            font.pixelSize: 14
                                            font.bold: backend.activeCategory === modelData.id
                                            color: backend.activeCategory === modelData.id ? "#ffffff" : "#c4c4ce"
                                            elide: Text.ElideRight
                                        }
                                        Text {
                                            text: modelData.key
                                            font.pixelSize: 11
                                            color: "#6c6c78"
                                        }
                                    }

                                    MouseArea {
                                        id: navMouse
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        onClicked: {
                                            searchInput.text = ""
                                            backend.activeCategory = modelData.id
                                        }
                                    }
                                }
                            }
                        }
                    }

                    Rectangle {
                        anchors.right: parent.right
                        width: 1
                        height: parent.height
                        color: "#24242c"
                    }
                }

                // Right Content Pane
                ScrollView {
                    id: mainScroll
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    contentWidth: availableWidth

                    ColumnLayout {
                        width: mainScroll.availableWidth - 48
                        x: 24
                        y: 20
                        spacing: 16

                        // =====================================================
                        // 1. SYSTEM & DISPLAY CARDS
                        // =====================================================

                        // Display & Monitors Card
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: displayCol.implicitHeight + 36
                            radius: theme.radius
                            color: "#18181e"
                            border.color: "#282832"
                            border.width: 1
                            visible: win.cardVisible("system", "display monitor resolution scale refresh orientation gdk xwayland screen")

                            ColumnLayout {
                                id: displayCol
                                anchors.fill: parent
                                anchors.margins: 18
                                spacing: 14

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: qsTr("Display & Monitors")
                                        font.pixelSize: 16
                                        font.bold: true
                                        color: "#ffffff"
                                    }
                                    Text {
                                        text: qsTr("Configure resolution, refresh rate, fractional scaling, and rotation")
                                        font.pixelSize: 12
                                        color: "#9a9aa6"
                                    }
                                }

                                GridLayout {
                                    Layout.fillWidth: true
                                    columns: 2
                                    columnSpacing: 16
                                    rowSpacing: 10

                                    Text { text: qsTr("Monitor"); color: "#d0d0da"; font.pixelSize: 13 }
                                    ComboBox {
                                        id: monitorCombo
                                        Layout.fillWidth: true
                                        model: {
                                            var names = []
                                            for (var i = 0; i < backend.monitors.length; ++i)
                                                names.push(backend.monitors[i].name + " (" + backend.monitors[i].description + ")")
                                            return names
                                        }
                                        onCurrentIndexChanged: {
                                            if (currentIndex >= 0 && currentIndex < backend.monitors.length) {
                                                win.selectedMonitorIndex = currentIndex
                                                var m = backend.monitors[currentIndex]
                                                win.editMonitorMode = m.mode
                                                win.editMonitorScale = m.scale
                                                win.editMonitorTransform = m.transform
                                            }
                                        }
                                    }

                                    Text { text: qsTr("Resolution & Refresh Rate"); color: "#d0d0da"; font.pixelSize: 13 }
                                    ComboBox {
                                        Layout.fillWidth: true
                                        model: (win.selectedMonitorIndex >= 0 && win.selectedMonitorIndex < backend.monitors.length)
                                               ? backend.monitors[win.selectedMonitorIndex].availableModes
                                               : ["1920x1080@60"]
                                        onActivated: win.editMonitorMode = currentText
                                    }

                                    Text {
                                        text: qsTr("Wayland Scale") + " (" + win.formatNumber(win.editMonitorScale, 2) + "x)"
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    RowLayout {
                                        Layout.fillWidth: true
                                        Slider {
                                            Layout.fillWidth: true
                                            from: 1.0
                                            to: 2.5
                                            stepSize: 0.05
                                            value: win.editMonitorScale
                                            onMoved: win.editMonitorScale = value
                                        }
                                    }

                                    Text { text: qsTr("Orientation"); color: "#d0d0da"; font.pixelSize: 13 }
                                    ComboBox {
                                        Layout.fillWidth: true
                                        model: [
                                            qsTr("Normal (0°)"),
                                            qsTr("90° Counter-Clockwise"),
                                            qsTr("180° Inverted"),
                                            qsTr("270° Clockwise")
                                        ]
                                        currentIndex: win.editMonitorTransform
                                        onActivated: win.editMonitorTransform = currentIndex
                                    }

                                    Text { text: qsTr("XWayland / GDK Integer Scale"); color: "#d0d0da"; font.pixelSize: 13 }
                                    ComboBox {
                                        Layout.fillWidth: true
                                        model: ["1", "2"]
                                        currentIndex: win.editGdkScale >= 2 ? 1 : 0
                                        onActivated: win.editGdkScale = (currentIndex === 1 ? 2 : 1)
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Item { Layout.fillWidth: true }
                                    Button {
                                        highlighted: true
                                        text: qsTr("Apply Display")
                                        onClicked: {
                                            var monName = backend.monitors.length > win.selectedMonitorIndex
                                                          ? backend.monitors[win.selectedMonitorIndex].name : "eDP-1"
                                            backend.setMonitorConfig(monName, win.editMonitorMode, win.editMonitorScale,
                                                                     win.editMonitorTransform, win.editGdkScale)
                                        }
                                    }
                                }
                            }
                        }

                        // Brightness & Night Light Card
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: nightCol.implicitHeight + 36
                            radius: theme.radius
                            color: "#18181e"
                            border.color: "#282832"
                            border.width: 1
                            visible: win.cardVisible("system", "brightness backlight night light blue filter color temperature hyprsunset")

                            ColumnLayout {
                                id: nightCol
                                anchors.fill: parent
                                anchors.margins: 18
                                spacing: 12

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: qsTr("Brightness & Night Light")
                                        font.pixelSize: 16
                                        font.bold: true
                                        color: "#ffffff"
                                    }
                                    Text {
                                        text: qsTr("Adjust screen backlight and blue-light filter temperature")
                                        font.pixelSize: 12
                                        color: "#9a9aa6"
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 14
                                    Text {
                                        Layout.preferredWidth: 220
                                        text: qsTr("Screen Brightness") + " (" + win.formatNumber(backend.brightness, 0) + "%)"
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    Slider {
                                        Layout.fillWidth: true
                                        from: 5
                                        to: 100
                                        stepSize: 1
                                        value: backend.brightness
                                        onMoved: backend.setBrightness(Math.round(value))
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text {
                                        Layout.fillWidth: true
                                        text: qsTr("Night Light (Warm Screen Tint)")
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    Switch {
                                        checked: backend.nightlightEnabled
                                        onToggled: backend.setNightlightEnabled(checked)
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 14
                                    Text {
                                        Layout.preferredWidth: 220
                                        text: qsTr("Color Temperature") + " (" + win.formatNumber(backend.nightlightTemp, 0) + "K)"
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    Slider {
                                        Layout.fillWidth: true
                                        from: 2500
                                        to: 6500
                                        stepSize: 100
                                        value: backend.nightlightTemp
                                        onMoved: backend.setNightlightTemp(Math.round(value))
                                    }
                                }
                            }
                        }

                        // Sound & Audio Card
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: audioCol.implicitHeight + 36
                            radius: theme.radius
                            color: "#18181e"
                            border.color: "#282832"
                            border.width: 1
                            visible: win.cardVisible("system", "sound audio volume speaker microphone mute pipewire output input sink source")

                            ColumnLayout {
                                id: audioCol
                                anchors.fill: parent
                                anchors.margins: 18
                                spacing: 12

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: qsTr("Sound & Audio")
                                        font.pixelSize: 16
                                        font.bold: true
                                        color: "#ffffff"
                                    }
                                    Text {
                                        text: qsTr("Manage speaker volume, microphone input, and default PipeWire devices")
                                        font.pixelSize: 12
                                        color: "#9a9aa6"
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 12
                                    Text {
                                        Layout.preferredWidth: 200
                                        text: qsTr("Output Volume") + " (" + win.formatNumber(backend.outputVolume, 0) + "%)"
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    Slider {
                                        Layout.fillWidth: true
                                        from: 0
                                        to: 120
                                        stepSize: 1
                                        value: backend.outputVolume
                                        onMoved: backend.setOutputVolume(Math.round(value))
                                    }
                                    Button {
                                        text: backend.outputMuted ? qsTr("Muted") : qsTr("Mute")
                                        highlighted: backend.outputMuted
                                        onClicked: backend.toggleOutputMute()
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 12
                                    Text {
                                        Layout.preferredWidth: 200
                                        text: qsTr("Microphone Volume") + " (" + win.formatNumber(backend.inputVolume, 0) + "%)"
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    Slider {
                                        Layout.fillWidth: true
                                        from: 0
                                        to: 120
                                        stepSize: 1
                                        value: backend.inputVolume
                                        onMoved: backend.setInputVolume(Math.round(value))
                                    }
                                    Button {
                                        text: backend.inputMuted ? qsTr("Muted") : qsTr("Mute")
                                        highlighted: backend.inputMuted
                                        onClicked: backend.toggleInputMute()
                                    }
                                }

                                GridLayout {
                                    Layout.fillWidth: true
                                    columns: 2
                                    columnSpacing: 16
                                    rowSpacing: 8
                                    visible: backend.audioSinks.length > 0 || backend.audioSources.length > 0

                                    Text { text: qsTr("Output Device"); color: "#d0d0da"; font.pixelSize: 13 }
                                    ComboBox {
                                        Layout.fillWidth: true
                                        model: {
                                            var out = []
                                            for (var i = 0; i < backend.audioSinks.length; ++i)
                                                out.push(backend.audioSinks[i].name)
                                            return out
                                        }
                                        onActivated: {
                                            if (currentIndex >= 0 && currentIndex < backend.audioSinks.length) {
                                                var s = backend.audioSinks[currentIndex]
                                                backend.setDefaultAudioSink(s.id, s.name)
                                            }
                                        }
                                    }

                                    Text { text: qsTr("Input Device"); color: "#d0d0da"; font.pixelSize: 13 }
                                    ComboBox {
                                        Layout.fillWidth: true
                                        model: {
                                            var inp = []
                                            for (var i = 0; i < backend.audioSources.length; ++i)
                                                inp.push(backend.audioSources[i].name)
                                            return inp
                                        }
                                        onActivated: {
                                            if (currentIndex >= 0 && currentIndex < backend.audioSources.length) {
                                                var s = backend.audioSources[currentIndex]
                                                backend.setDefaultAudioSource(s.id, s.name)
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        // Power, Lid Close & Screen Timeout Card
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: powerCol.implicitHeight + 36
                            radius: theme.radius
                            color: "#18181e"
                            border.color: "#282832"
                            border.width: 1
                            visible: win.cardVisible("system", "power battery performance balanced saver idle sleep lock screensaver suspend stay awake lid close clamshell display stay on screen timeout turn off dpms")

                            ColumnLayout {
                                id: powerCol
                                anchors.fill: parent
                                anchors.margins: 18
                                spacing: 14

                                RowLayout {
                                    Layout.fillWidth: true
                                    ColumnLayout {
                                        spacing: 2
                                        Text {
                                            text: qsTr("Power, Lid Close & Screen Timeout")
                                            font.pixelSize: 16
                                            font.bold: true
                                            color: "#ffffff"
                                        }
                                        Text {
                                            text: qsTr("Choose what closing the laptop lid does, how long the display stays on, and power profile")
                                            font.pixelSize: 12
                                            color: "#9a9aa6"
                                        }
                                    }
                                    Item { Layout.fillWidth: true }
                                    Button {
                                        text: qsTr("Turn Off Display Now")
                                        onClicked: backend.turnOffDisplayNow()
                                    }
                                }

                                // 1. What happens when the lid goes down
                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 12
                                    Text {
                                        Layout.preferredWidth: 220
                                        text: qsTr("When I Close the Lid")
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                        font.bold: true
                                    }
                                    ComboBox {
                                        id: lidActionCombo
                                        Layout.fillWidth: true
                                        property var actions: ["suspend", "lock", "dpms", "ignore", "poweroff"]
                                        model: [
                                            qsTr("Sleep / Suspend (Default — Clamshell on External Display)"),
                                            qsTr("Lock & Turn Off Display (Keep Apps Running)"),
                                            qsTr("Turn Off Display Only (Do Not Lock or Sleep)"),
                                            qsTr("Do Nothing (Keep Display & Apps Active)"),
                                            qsTr("Shut Down Device")
                                        ]
                                        currentIndex: Math.max(0, actions.indexOf(backend.lidCloseAction))
                                        onActivated: backend.setLidCloseAction(actions[currentIndex])
                                    }
                                }

                                // 2. How long the display stays on (Quick Presets)
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 8

                                    RowLayout {
                                        Layout.fillWidth: true
                                        Text {
                                            text: qsTr("How Long the Display Can Stay On")
                                            color: "#d0d0da"
                                            font.pixelSize: 13
                                            font.bold: true
                                        }
                                        Item { Layout.fillWidth: true }
                                        Text {
                                            text: (backend.stayAwake || backend.lockTimeout === 0)
                                                  ? qsTr("Always On (Never Turns Off)")
                                                  : (backend.lockTimeout >= 60
                                                     ? win.formatNumber(backend.lockTimeout / 60, 0) + " min (" + win.formatNumber(backend.lockTimeout, 0) + "s)"
                                                     : win.formatNumber(backend.lockTimeout, 0) + "s")
                                            color: theme.accent
                                            font.pixelSize: 13
                                            font.bold: true
                                        }
                                    }

                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: 6

                                        Repeater {
                                            model: [
                                                { label: "1m", secs: 60 },
                                                { label: "2m", secs: 120 },
                                                { label: "5m", secs: 300 },
                                                { label: "10m", secs: 600 },
                                                { label: "15m", secs: 900 },
                                                { label: "30m", secs: 1800 },
                                                { label: "1h", secs: 3600 },
                                                { label: qsTr("Never"), secs: 0 }
                                            ]
                                            delegate: Button {
                                                Layout.fillWidth: true
                                                text: modelData.label
                                                highlighted: (modelData.secs === 0 && (backend.lockTimeout === 0 || backend.stayAwake))
                                                             || (modelData.secs > 0 && !backend.stayAwake && backend.lockTimeout === modelData.secs)
                                                onClicked: backend.setDisplayTimeoutPreset(modelData.secs)
                                            }
                                        }
                                    }
                                }

                                // 3. Fine-Grained Seconds for Screensaver & Display Off/Lock
                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 12
                                    TextField {
                                        id: screensaverTimeField
                                        Layout.fillWidth: true
                                        placeholderText: qsTr("Screensaver Start (seconds, 0 = Off)")
                                        text: String(backend.screensaverTimeout)
                                    }
                                    TextField {
                                        id: lockTimeField
                                        Layout.fillWidth: true
                                        placeholderText: qsTr("Display Off & Lock (seconds, 0 = Never)")
                                        text: String(backend.lockTimeout)
                                    }
                                    Button {
                                        highlighted: true
                                        text: qsTr("Apply Timers")
                                        onClicked: {
                                            var s = parseInt(screensaverTimeField.text)
                                            var l = parseInt(lockTimeField.text)
                                            backend.setIdleTimeouts(isNaN(s) ? 150 : s, isNaN(l) ? 300 : l)
                                        }
                                    }
                                }

                                // 4. Power Mode & Toggles
                                RowLayout {
                                    Layout.fillWidth: true
                                    Text {
                                        Layout.fillWidth: true
                                        text: qsTr("Power Mode")
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    ComboBox {
                                        Layout.preferredWidth: 220
                                        model: backend.powerProfiles
                                        currentIndex: Math.max(0, backend.powerProfiles.indexOf(backend.powerProfile))
                                        onActivated: backend.setPowerProfile(currentText)
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text {
                                        Layout.fillWidth: true
                                        text: qsTr("Stay Awake (Keep Display Always On)")
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    Switch {
                                        checked: backend.stayAwake
                                        onToggled: backend.setStayAwake(checked)
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text {
                                        Layout.fillWidth: true
                                        text: qsTr("Allow System Suspend")
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    Switch {
                                        checked: backend.suspendEnabled
                                        onToggled: backend.setSuspendEnabled(checked)
                                    }
                                }
                            }
                        }

                        // =====================================================
                        // 2. PERSONALIZATION CARDS
                        // =====================================================

                        // Themes, Fonts & Wallpaper Card
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: themeCol.implicitHeight + 36
                            radius: theme.radius
                            color: "#18181e"
                            border.color: "#282832"
                            border.width: 1
                            visible: win.cardVisible("personalization", "theme color accent wallpaper background font monospace appearance dark light")

                            ColumnLayout {
                                id: themeCol
                                anchors.fill: parent
                                anchors.margins: 18
                                spacing: 14

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: qsTr("Themes, Fonts & Wallpaper")
                                        font.pixelSize: 16
                                        font.bold: true
                                        color: "#ffffff"
                                    }
                                    Text {
                                        text: qsTr("Switch the active Omarchy desktop theme, system monospace font, and wallpaper")
                                        font.pixelSize: 12
                                        color: "#9a9aa6"
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 12
                                    Text {
                                        Layout.preferredWidth: 180
                                        text: qsTr("Desktop Theme")
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    ComboBox {
                                        Layout.fillWidth: true
                                        model: backend.themes
                                        currentIndex: Math.max(0, backend.themes.indexOf(backend.currentTheme))
                                        onActivated: backend.setTheme(currentText)
                                    }
                                    Button {
                                        text: qsTr("Next Wallpaper")
                                        onClicked: backend.nextWallpaper()
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 12
                                    Text {
                                        Layout.preferredWidth: 180
                                        text: qsTr("System Font")
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    ComboBox {
                                        Layout.fillWidth: true
                                        model: backend.fonts
                                        currentIndex: Math.max(0, backend.fonts.indexOf(backend.currentFont))
                                        onActivated: backend.setFont(currentText)
                                    }
                                }
                            }
                        }

                        // Window Appearance & Toggles Card
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: winAppCol.implicitHeight + 36
                            radius: theme.radius
                            color: "#18181e"
                            border.color: "#282832"
                            border.width: 1
                            visible: win.cardVisible("personalization", "window corners sharp rounded opacity transparent glassy blur animations shadows workspace layout dwindle scrolling floating")

                            ColumnLayout {
                                id: winAppCol
                                anchors.fill: parent
                                anchors.margins: 18
                                spacing: 12

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: qsTr("Window Appearance & Compositor")
                                        font.pixelSize: 16
                                        font.bold: true
                                        color: "#ffffff"
                                    }
                                    Text {
                                        text: qsTr("Customize window corners, transparency, frosted glass blur, animations, and layout")
                                        font.pixelSize: 12
                                        color: "#9a9aa6"
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text {
                                        Layout.fillWidth: true
                                        text: qsTr("Window Corners")
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    RowLayout {
                                        spacing: 6
                                        Button {
                                            text: qsTr("Follow Theme")
                                            highlighted: backend.cornersMode === "theme"
                                            onClicked: backend.setCornersMode("theme")
                                        }
                                        Button {
                                            text: qsTr("Sharp (0px)")
                                            highlighted: backend.cornersMode === "sharp"
                                            onClicked: backend.setCornersMode("sharp")
                                        }
                                        Button {
                                            text: qsTr("Rounded (6px)")
                                            highlighted: backend.cornersMode === "rounded"
                                            onClicked: backend.setCornersMode("rounded")
                                        }
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text {
                                        Layout.fillWidth: true
                                        text: qsTr("Window Opacity & Glass")
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    RowLayout {
                                        spacing: 6
                                        Button {
                                            text: qsTr("Opaque")
                                            highlighted: backend.opacityMode === "opaque"
                                            onClicked: backend.setOpacityMode("opaque")
                                        }
                                        Button {
                                            text: qsTr("Transparent")
                                            highlighted: backend.opacityMode === "transparent"
                                            onClicked: backend.setOpacityMode("transparent")
                                        }
                                        Button {
                                            text: qsTr("Glassy Blur")
                                            highlighted: backend.opacityMode === "glassy"
                                            onClicked: backend.setOpacityMode("glassy")
                                        }
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text {
                                        Layout.fillWidth: true
                                        text: qsTr("Default Workspace Layout")
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    RowLayout {
                                        spacing: 6
                                        Button {
                                            text: qsTr("Dwindle (Spiral Tile)")
                                            highlighted: backend.workspaceLayout === "dwindle"
                                            onClicked: backend.setWorkspaceLayout("dwindle")
                                        }
                                        Button {
                                            text: qsTr("Scrolling (Columns)")
                                            highlighted: backend.workspaceLayout === "scrolling"
                                            onClicked: backend.setWorkspaceLayout("scrolling")
                                        }
                                        Button {
                                            text: qsTr("Floating")
                                            highlighted: backend.workspaceLayout === "floating"
                                            onClicked: backend.setWorkspaceLayout("floating")
                                        }
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text {
                                        Layout.fillWidth: true
                                        text: qsTr("Desktop Animations, Blur & Shadows")
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    Switch {
                                        checked: backend.animationsEnabled
                                        onToggled: backend.setAnimationsEnabled(checked)
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text {
                                        Layout.fillWidth: true
                                        text: qsTr("Window Gaps & Borders")
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    Switch {
                                        checked: backend.windowGapsEnabled
                                        onToggled: backend.setWindowGapsEnabled(checked)
                                    }
                                }
                            }
                        }

                        // Fine-Grained Window Geometry (looknfeel.lua) Card
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: geomCol.implicitHeight + 36
                            radius: theme.radius
                            color: "#18181e"
                            border.color: "#282832"
                            border.width: 1
                            visible: win.cardVisible("personalization", "gaps inner outer border size corner rounding dim inactive unfocused scrolling column width looknfeel")

                            ColumnLayout {
                                id: geomCol
                                anchors.fill: parent
                                anchors.margins: 18
                                spacing: 12

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: qsTr("Fine-Grained Window Geometry")
                                        font.pixelSize: 16
                                        font.bold: true
                                        color: "#ffffff"
                                    }
                                    Text {
                                        text: qsTr("Adjust exact pixel gaps, border width, corner radius, and inactive window dimming")
                                        font.pixelSize: 12
                                        color: "#9a9aa6"
                                    }
                                }

                                GridLayout {
                                    Layout.fillWidth: true
                                    columns: 2
                                    columnSpacing: 16
                                    rowSpacing: 8

                                    Text {
                                        text: qsTr("Inner Gaps (px)") + ": " + win.formatNumber(win.editGapsIn, 0)
                                        color: "#d0d0da"; font.pixelSize: 13
                                    }
                                    Slider {
                                        Layout.fillWidth: true; from: 0; to: 32; stepSize: 1
                                        value: win.editGapsIn
                                        onMoved: win.editGapsIn = Math.round(value)
                                    }

                                    Text {
                                        text: qsTr("Outer Gaps (px)") + ": " + win.formatNumber(win.editGapsOut, 0)
                                        color: "#d0d0da"; font.pixelSize: 13
                                    }
                                    Slider {
                                        Layout.fillWidth: true; from: 0; to: 48; stepSize: 1
                                        value: win.editGapsOut
                                        onMoved: win.editGapsOut = Math.round(value)
                                    }

                                    Text {
                                        text: qsTr("Border Size (px)") + ": " + win.formatNumber(win.editBorderSize, 0)
                                        color: "#d0d0da"; font.pixelSize: 13
                                    }
                                    Slider {
                                        Layout.fillWidth: true; from: 0; to: 8; stepSize: 1
                                        value: win.editBorderSize
                                        onMoved: win.editBorderSize = Math.round(value)
                                    }

                                    Text {
                                        text: qsTr("Custom Corner Rounding (px)") + ": " + win.formatNumber(win.editRounding, 0)
                                        color: "#d0d0da"; font.pixelSize: 13
                                    }
                                    Slider {
                                        Layout.fillWidth: true; from: 0; to: 24; stepSize: 1
                                        value: win.editRounding
                                        onMoved: win.editRounding = Math.round(value)
                                    }

                                    Text {
                                        text: qsTr("Dim Unfocused Windows")
                                        color: "#d0d0da"; font.pixelSize: 13
                                    }
                                    Switch {
                                        checked: win.editDimInactive
                                        onToggled: win.editDimInactive = checked
                                    }

                                    Text {
                                        text: qsTr("Dimming Strength") + ": " + win.formatNumber(win.editDimStrength, 2)
                                        color: "#d0d0da"; font.pixelSize: 13
                                    }
                                    Slider {
                                        Layout.fillWidth: true; from: 0.0; to: 0.6; stepSize: 0.05
                                        value: win.editDimStrength
                                        onMoved: win.editDimStrength = value
                                    }

                                    Text {
                                        text: qsTr("Scrolling Layout Column Width") + ": " + win.formatNumber(win.editColumnWidth, 2)
                                        color: "#d0d0da"; font.pixelSize: 13
                                    }
                                    Slider {
                                        Layout.fillWidth: true; from: 0.30; to: 1.0; stepSize: 0.01
                                        value: win.editColumnWidth
                                        onMoved: win.editColumnWidth = value
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Item { Layout.fillWidth: true }
                                    Button {
                                        highlighted: true
                                        text: qsTr("Save Geometry")
                                        onClicked: backend.setLookAndFeel(win.editGapsIn, win.editGapsOut,
                                                                          win.editBorderSize, win.editRounding,
                                                                          win.editDimInactive, win.editDimStrength,
                                                                          win.editColumnWidth)
                                    }
                                }
                            }
                        }

                        // =====================================================
                        // 3. BLUETOOTH & DEVICES (MOUSE, TOUCHPAD, KEYBOARD)
                        // =====================================================

                        // Mouse & Pointer Card
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: mouseCol.implicitHeight + 36
                            radius: theme.radius
                            color: "#18181e"
                            border.color: "#282832"
                            border.width: 1
                            visible: win.cardVisible("devices", "mouse pointer sensitivity speed acceleration flat adaptive focus follow cursor")

                            ColumnLayout {
                                id: mouseCol
                                anchors.fill: parent
                                anchors.margins: 18
                                spacing: 12

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: qsTr("Mouse & Pointer")
                                        font.pixelSize: 16
                                        font.bold: true
                                        color: "#ffffff"
                                    }
                                    Text {
                                        text: qsTr("Configure pointer speed, acceleration profile, and focus-follows-mouse behavior")
                                        font.pixelSize: 12
                                        color: "#9a9aa6"
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 14
                                    Text {
                                        Layout.preferredWidth: 230
                                        text: qsTr("Pointer Sensitivity") + " (" + win.formatNumber(win.editMouseSensitivity, 2) + ")"
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    Slider {
                                        Layout.fillWidth: true
                                        from: -1.0
                                        to: 1.0
                                        stepSize: 0.05
                                        value: win.editMouseSensitivity
                                        onMoved: win.editMouseSensitivity = value
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text {
                                        Layout.fillWidth: true
                                        text: qsTr("Acceleration Profile")
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    RowLayout {
                                        spacing: 6
                                        Button {
                                            text: qsTr("Adaptive")
                                            highlighted: win.editMouseAccel === "adaptive"
                                            onClicked: win.editMouseAccel = "adaptive"
                                        }
                                        Button {
                                            text: qsTr("Flat (Raw Input)")
                                            highlighted: win.editMouseAccel === "flat"
                                            onClicked: win.editMouseAccel = "flat"
                                        }
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text {
                                        Layout.fillWidth: true
                                        text: qsTr("Focus Follows Mouse")
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    RowLayout {
                                        spacing: 6
                                        Button {
                                            text: qsTr("Disabled (Click to Focus)")
                                            highlighted: win.editFollowMouse === 0
                                            onClicked: win.editFollowMouse = 0
                                        }
                                        Button {
                                            text: qsTr("Cursor Movement")
                                            highlighted: win.editFollowMouse === 1
                                            onClicked: win.editFollowMouse = 1
                                        }
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Item { Layout.fillWidth: true }
                                    Button {
                                        highlighted: true
                                        text: qsTr("Apply Mouse")
                                        onClicked: backend.setMouseSettings(win.editMouseSensitivity,
                                                                            win.editMouseAccel,
                                                                            win.editFollowMouse)
                                    }
                                }
                            }
                        }

                        // Touchpad & Touchscreen Card
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: tpCol.implicitHeight + 36
                            radius: theme.radius
                            color: "#18181e"
                            border.color: "#282832"
                            border.width: 1
                            visible: win.cardVisible("devices", "touchpad trackpad natural scroll speed clickfinger two finger tap typing touchscreen")

                            ColumnLayout {
                                id: tpCol
                                anchors.fill: parent
                                anchors.margins: 18
                                spacing: 12

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: qsTr("Touchpad & Touchscreen")
                                        font.pixelSize: 16
                                        font.bold: true
                                        color: "#ffffff"
                                    }
                                    Text {
                                        text: qsTr("Manage touchpad gestures, natural scrolling direction, scroll speed, and palm rejection")
                                        font.pixelSize: 12
                                        color: "#9a9aa6"
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text { Layout.fillWidth: true; text: qsTr("Touchpad Enabled"); color: "#d0d0da"; font.pixelSize: 13 }
                                    Switch {
                                        checked: backend.touchpadEnabled
                                        onToggled: backend.setTouchpadEnabled(checked)
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text { Layout.fillWidth: true; text: qsTr("Natural Scrolling (Inverted)"); color: "#d0d0da"; font.pixelSize: 13 }
                                    Switch {
                                        checked: win.editNaturalScroll
                                        onToggled: win.editNaturalScroll = checked
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text { Layout.fillWidth: true; text: qsTr("Two-Finger Right-Click (Clickfinger)"); color: "#d0d0da"; font.pixelSize: 13 }
                                    Switch {
                                        checked: win.editClickfinger
                                        onToggled: win.editClickfinger = checked
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text { Layout.fillWidth: true; text: qsTr("Disable Touchpad While Typing"); color: "#d0d0da"; font.pixelSize: 13 }
                                    Switch {
                                        checked: win.editDisableWhileTyping
                                        onToggled: win.editDisableWhileTyping = checked
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 14
                                    Text {
                                        Layout.preferredWidth: 230
                                        text: qsTr("Touchpad Scroll Speed") + " (" + win.formatNumber(win.editScrollFactor, 2) + ")"
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    Slider {
                                        Layout.fillWidth: true
                                        from: 0.1
                                        to: 2.0
                                        stepSize: 0.05
                                        value: win.editScrollFactor
                                        onMoved: win.editScrollFactor = value
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text { Layout.fillWidth: true; text: qsTr("Touchscreen Input Enabled"); color: "#d0d0da"; font.pixelSize: 13 }
                                    Switch {
                                        checked: backend.touchscreenEnabled
                                        onToggled: backend.setTouchscreenEnabled(checked)
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Item { Layout.fillWidth: true }
                                    Button {
                                        highlighted: true
                                        text: qsTr("Apply Touchpad")
                                        onClicked: backend.setTouchpadSettings(win.editNaturalScroll,
                                                                               win.editScrollFactor,
                                                                               win.editClickfinger,
                                                                               win.editDisableWhileTyping)
                                    }
                                }
                            }
                        }

                        // Keyboard & Typing Card
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: kbCol.implicitHeight + 36
                            radius: theme.radius
                            color: "#18181e"
                            border.color: "#282832"
                            border.width: 1
                            visible: win.cardVisible("devices", "keyboard layout variant repeat rate delay numlock typing xkb")

                            ColumnLayout {
                                id: kbCol
                                anchors.fill: parent
                                anchors.margins: 18
                                spacing: 12

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: qsTr("Keyboard & Typing")
                                        font.pixelSize: 16
                                        font.bold: true
                                        color: "#ffffff"
                                    }
                                    Text {
                                        text: qsTr("Configure XKB layouts, variants, key repeat speed, and NumLock state")
                                        font.pixelSize: 12
                                        color: "#9a9aa6"
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 12
                                    TextField {
                                        Layout.fillWidth: true
                                        placeholderText: qsTr("Keyboard Layouts (comma-separated, e.g. us,dk)")
                                        text: win.editKbLayout
                                        onTextChanged: win.editKbLayout = text
                                    }
                                    TextField {
                                        Layout.preferredWidth: 240
                                        placeholderText: qsTr("Layout Variant (optional, e.g. intl)")
                                        text: win.editKbVariant
                                        onTextChanged: win.editKbVariant = text
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 14
                                    Text {
                                        Layout.preferredWidth: 230
                                        text: qsTr("Repeat Rate (keys/sec)") + ": " + win.formatNumber(win.editRepeatRate, 0)
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    Slider {
                                        Layout.fillWidth: true
                                        from: 15
                                        to: 100
                                        stepSize: 1
                                        value: win.editRepeatRate
                                        onMoved: win.editRepeatRate = Math.round(value)
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 14
                                    Text {
                                        Layout.preferredWidth: 230
                                        text: qsTr("Repeat Delay (ms)") + ": " + win.formatNumber(win.editRepeatDelay, 0)
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    Slider {
                                        Layout.fillWidth: true
                                        from: 120
                                        to: 800
                                        stepSize: 10
                                        value: win.editRepeatDelay
                                        onMoved: win.editRepeatDelay = Math.round(value)
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text {
                                        Layout.fillWidth: true
                                        text: qsTr("Enable NumLock on Startup")
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    Switch {
                                        checked: win.editNumlock
                                        onToggled: win.editNumlock = checked
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Item { Layout.fillWidth: true }
                                    Button {
                                        highlighted: true
                                        text: qsTr("Apply Keyboard")
                                        onClicked: backend.setKeyboardSettings(win.editKbLayout, win.editKbVariant,
                                                                               win.editRepeatRate, win.editRepeatDelay,
                                                                               win.editNumlock)
                                    }
                                }
                            }
                        }

                        // =====================================================
                        // 4. NETWORK & BLUETOOTH CARDS
                        // =====================================================

                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: netCol.implicitHeight + 36
                            radius: theme.radius
                            color: "#18181e"
                            border.color: "#282832"
                            border.width: 1
                            visible: win.cardVisible("network", "wifi wireless network internet connection nmcli")

                            ColumnLayout {
                                id: netCol
                                anchors.fill: parent
                                anchors.margins: 18
                                spacing: 12

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: qsTr("Wi-Fi & Network")
                                        font.pixelSize: 16
                                        font.bold: true
                                        color: "#ffffff"
                                    }
                                    Text {
                                        text: qsTr("Toggle wireless radio and open the Omarchy network manager")
                                        font.pixelSize: 12
                                        color: "#9a9aa6"
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text {
                                        Layout.fillWidth: true
                                        text: qsTr("Wi-Fi Radio") + " (" + backend.wifiStatus + ")"
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    Button {
                                        text: qsTr("Open Network Panel")
                                        onClicked: backend.openNetworkPanel()
                                    }
                                    Switch {
                                        checked: backend.wifiEnabled
                                        onToggled: backend.setWifiEnabled(checked)
                                    }
                                }
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: btCol.implicitHeight + 36
                            radius: theme.radius
                            color: "#18181e"
                            border.color: "#282832"
                            border.width: 1
                            visible: win.cardVisible("network", "bluetooth wireless adapter pair device audio")

                            ColumnLayout {
                                id: btCol
                                anchors.fill: parent
                                anchors.margins: 18
                                spacing: 12

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: qsTr("Bluetooth")
                                        font.pixelSize: 16
                                        font.bold: true
                                        color: "#ffffff"
                                    }
                                    Text {
                                        text: qsTr("Toggle Bluetooth adapter power and manage paired devices")
                                        font.pixelSize: 12
                                        color: "#9a9aa6"
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text {
                                        Layout.fillWidth: true
                                        text: qsTr("Bluetooth Adapter") + " (" + backend.bluetoothStatus + ")"
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    Button {
                                        text: qsTr("Open Bluetooth Panel")
                                        onClicked: backend.openBluetoothPanel()
                                    }
                                    Switch {
                                        checked: backend.bluetoothEnabled
                                        onToggled: backend.setBluetoothEnabled(checked)
                                    }
                                }
                            }
                        }

                        // =====================================================
                        // 5. SHELL, BAR & STARTUP CARDS
                        // =====================================================

                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: shellCol.implicitHeight + 36
                            radius: theme.radius
                            color: "#18181e"
                            border.color: "#282832"
                            border.width: 1
                            visible: win.cardVisible("shell", "shell bar dock clock status notifications do not disturb screensaver crash fullscreen")

                            ColumnLayout {
                                id: shellCol
                                anchors.fill: parent
                                anchors.margins: 18
                                spacing: 12

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: qsTr("Status Bar, Dock & Desktop Overlays")
                                        font.pixelSize: 16
                                        font.bold: true
                                        color: "#ffffff"
                                    }
                                    Text {
                                        text: qsTr("Configure the Quickshell bar, dock position, clock format, notifications, and screensaver")
                                        font.pixelSize: 12
                                        color: "#9a9aa6"
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text { Layout.fillWidth: true; text: qsTr("Show Top Status Bar"); color: "#d0d0da"; font.pixelSize: 13 }
                                    Switch {
                                        checked: backend.barVisible
                                        onToggled: backend.setBarVisible(checked)
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text { Layout.fillWidth: true; text: qsTr("Fullscreen Desktop Mode (Hide Bar & Gaps)"); color: "#d0d0da"; font.pixelSize: 13 }
                                    Switch {
                                        checked: backend.fullscreenDesktop
                                        onToggled: backend.setFullscreenDesktop(checked)
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text { Layout.fillWidth: true; text: qsTr("Do Not Disturb (Silence Notifications)"); color: "#d0d0da"; font.pixelSize: 13 }
                                    Switch {
                                        checked: backend.doNotDisturb
                                        onToggled: backend.setDoNotDisturb(checked)
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text { Layout.fillWidth: true; text: qsTr("Enable Idle Screensaver"); color: "#d0d0da"; font.pixelSize: 13 }
                                    Switch {
                                        checked: backend.screensaverEnabled
                                        onToggled: backend.setScreensaverEnabled(checked)
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text { Layout.fillWidth: true; text: qsTr("Crash Capture Notifications"); color: "#d0d0da"; font.pixelSize: 13 }
                                    Switch {
                                        checked: backend.crashCaptureEnabled
                                        onToggled: backend.setCrashCaptureEnabled(checked)
                                    }
                                }

                                GridLayout {
                                    Layout.fillWidth: true
                                    columns: 2
                                    columnSpacing: 16
                                    rowSpacing: 8

                                    Text { text: qsTr("Bar Position"); color: "#d0d0da"; font.pixelSize: 13 }
                                    ComboBox {
                                        id: barPosCombo
                                        Layout.fillWidth: true
                                        model: ["top", "bottom"]
                                        currentIndex: backend.barPosition === "bottom" ? 1 : 0
                                    }

                                    Text { text: qsTr("Bar Background"); color: "#d0d0da"; font.pixelSize: 13 }
                                    ComboBox {
                                        id: barBgCombo
                                        Layout.fillWidth: true
                                        model: ["opaque", "transparent", "glassy"]
                                        currentIndex: Math.max(0, ["opaque", "transparent", "glassy"].indexOf(backend.barBackground))
                                    }

                                    Text { text: qsTr("Dock Position"); color: "#d0d0da"; font.pixelSize: 13 }
                                    ComboBox {
                                        id: dockPosCombo
                                        Layout.fillWidth: true
                                        model: ["bottom", "left", "right", "hidden"]
                                        currentIndex: Math.max(0, ["bottom", "left", "right", "hidden"].indexOf(backend.dockPosition))
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 12
                                    TextField {
                                        id: clockFormatField
                                        Layout.fillWidth: true
                                        placeholderText: qsTr("Clock Format")
                                        text: backend.clockFormat
                                    }
                                    Button {
                                        text: qsTr("Restart Shell")
                                        onClicked: backend.launchSystemTool("restart-shell")
                                    }
                                    Button {
                                        highlighted: true
                                        text: qsTr("Apply Shell Config")
                                        onClicked: backend.setShellBarConfig(barPosCombo.currentText,
                                                                             barBgCombo.currentText,
                                                                             dockPosCombo.currentText,
                                                                             clockFormatField.text)
                                    }
                                }
                            }
                        }

                        // Startup Applications Card
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: startupCol.implicitHeight + 36
                            radius: theme.radius
                            color: "#18181e"
                            border.color: "#282832"
                            border.width: 1
                            visible: win.cardVisible("shell", "startup autostart login launch service application")

                            ColumnLayout {
                                id: startupCol
                                anchors.fill: parent
                                anchors.margins: 18
                                spacing: 12

                                RowLayout {
                                    Layout.fillWidth: true
                                    ColumnLayout {
                                        spacing: 2
                                        Text {
                                            text: qsTr("Startup Applications")
                                            font.pixelSize: 16
                                            font.bold: true
                                            color: "#ffffff"
                                        }
                                        Text {
                                            text: qsTr("Commands launched automatically when Hyprland starts (~/.config/hypr/autostart.lua)")
                                            font.pixelSize: 12
                                            color: "#9a9aa6"
                                        }
                                    }
                                    Item { Layout.fillWidth: true }
                                    Text {
                                        text: qsTr("%n startup commands", "", backend.autostartApps.length)
                                        font.pixelSize: 12
                                        color: theme.accent
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 10
                                    TextField {
                                        id: newAutostartField
                                        Layout.fillWidth: true
                                        placeholderText: qsTr("Command to run at login...")
                                        onAccepted: {
                                            if (text.trim().length > 0) {
                                                backend.addAutostartApp(text)
                                                text = ""
                                            }
                                        }
                                    }
                                    Button {
                                        highlighted: true
                                        text: qsTr("Add Startup App")
                                        onClicked: {
                                            if (newAutostartField.text.trim().length > 0) {
                                                backend.addAutostartApp(newAutostartField.text)
                                                newAutostartField.text = ""
                                            }
                                        }
                                    }
                                }

                                Repeater {
                                    model: backend.autostartApps
                                    delegate: Rectangle {
                                        Layout.fillWidth: true
                                        height: 40
                                        radius: Math.min(4, theme.radius)
                                        color: "#21212a"

                                        RowLayout {
                                            anchors.fill: parent
                                            anchors.leftMargin: 14
                                            anchors.rightMargin: 10
                                            Text {
                                                Layout.fillWidth: true
                                                text: modelData
                                                font.pixelSize: 13
                                                font.family: "monospace"
                                                color: "#e2e2ec"
                                            }
                                            Button {
                                                text: qsTr("Remove")
                                                onClicked: backend.removeAutostartApp(modelData)
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        // =====================================================
                        // 6. KEYBINDINGS CARDS
                        // =====================================================

                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: customKbCol.implicitHeight + 36
                            radius: theme.radius
                            color: "#18181e"
                            border.color: "#282832"
                            border.width: 1
                            visible: win.cardVisible("keybindings", "keybindings shortcuts hotkeys bind rebind super key")

                            ColumnLayout {
                                id: customKbCol
                                anchors.fill: parent
                                anchors.margins: 18
                                spacing: 12

                                RowLayout {
                                    Layout.fillWidth: true
                                    ColumnLayout {
                                        spacing: 2
                                        Text {
                                            text: qsTr("Custom Keybinding Overrides")
                                            font.pixelSize: 16
                                            font.bold: true
                                            color: "#ffffff"
                                        }
                                        Text {
                                            text: qsTr("Add new shortcuts or rebind existing Omarchy shortcuts (~/.config/hypr/bindings.lua)")
                                            font.pixelSize: 12
                                            color: "#9a9aa6"
                                        }
                                    }
                                    Item { Layout.fillWidth: true }
                                    Text {
                                        text: qsTr("%n custom keybindings", "", backend.customKeybindings.length)
                                        font.pixelSize: 12
                                        color: theme.accent
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 8
                                    ComboBox {
                                        id: bindModeCombo
                                        Layout.preferredWidth: 160
                                        model: [qsTr("Bind (Add)"), qsTr("Rebind (Replace)")]
                                    }
                                    TextField {
                                        id: bindKeysField
                                        Layout.preferredWidth: 200
                                        placeholderText: qsTr("Keys (e.g. SUPER + SHIFT + G)")
                                    }
                                    TextField {
                                        id: bindLabelField
                                        Layout.preferredWidth: 170
                                        placeholderText: qsTr("Label (e.g. Control Panel)")
                                    }
                                    TextField {
                                        id: bindCmdField
                                        Layout.fillWidth: true
                                        placeholderText: qsTr("Command (e.g. control)")
                                    }
                                    Button {
                                        highlighted: true
                                        text: qsTr("Save Shortcut")
                                        onClicked: {
                                            var mode = bindModeCombo.currentIndex === 1 ? "rebind" : "bind"
                                            backend.addCustomKeybinding(mode, bindKeysField.text,
                                                                        bindLabelField.text, bindCmdField.text)
                                            bindKeysField.text = ""
                                            bindLabelField.text = ""
                                            bindCmdField.text = ""
                                        }
                                    }
                                }

                                Repeater {
                                    model: backend.customKeybindings
                                    delegate: Rectangle {
                                        Layout.fillWidth: true
                                        height: 40
                                        radius: Math.min(4, theme.radius)
                                        color: "#21212a"

                                        RowLayout {
                                            anchors.fill: parent
                                            anchors.leftMargin: 14
                                            anchors.rightMargin: 10
                                            spacing: 12

                                            Rectangle {
                                                height: 24
                                                implicitWidth: keyTag.implicitWidth + 14
                                                radius: Math.min(4, theme.radius)
                                                color: "#2f2f3c"
                                                Text {
                                                    id: keyTag
                                                    anchors.centerIn: parent
                                                    text: modelData.keys
                                                    font.pixelSize: 12
                                                    font.bold: true
                                                    color: theme.accent
                                                }
                                            }
                                            Text {
                                                text: "[" + modelData.mode + "] " + modelData.label
                                                font.pixelSize: 13
                                                color: "#ffffff"
                                            }
                                            Text {
                                                Layout.fillWidth: true
                                                text: modelData.command
                                                font.pixelSize: 12
                                                font.family: "monospace"
                                                color: "#9a9aa6"
                                                elide: Text.ElideRight
                                            }
                                            Button {
                                                text: qsTr("Remove")
                                                onClicked: backend.removeCustomKeybinding(modelData.keys)
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        // System Keybindings Reference Card
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: sysKbCol.implicitHeight + 36
                            radius: theme.radius
                            color: "#18181e"
                            border.color: "#282832"
                            border.width: 1
                            visible: win.cardVisible("keybindings", "keybindings shortcuts list reference default")

                            ColumnLayout {
                                id: sysKbCol
                                anchors.fill: parent
                                anchors.margins: 18
                                spacing: 10

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: qsTr("Active Desktop Keybindings")
                                        font.pixelSize: 16
                                        font.bold: true
                                        color: "#ffffff"
                                    }
                                    Text {
                                        text: qsTr("All registered shortcuts across Omarchy and Hyprland")
                                        font.pixelSize: 12
                                        color: "#9a9aa6"
                                    }
                                }

                                Repeater {
                                    model: backend.systemKeybindings
                                    delegate: Rectangle {
                                        Layout.fillWidth: true
                                        height: 34
                                        radius: Math.min(4, theme.radius)
                                        color: index % 2 === 0 ? "#1e1e26" : "transparent"

                                        RowLayout {
                                            anchors.fill: parent
                                            anchors.leftMargin: 12
                                            anchors.rightMargin: 12
                                            Text {
                                                Layout.preferredWidth: 260
                                                text: modelData.keys
                                                font.pixelSize: 12
                                                font.family: "monospace"
                                                font.bold: true
                                                color: theme.accent
                                            }
                                            Text {
                                                Layout.fillWidth: true
                                                text: modelData.description
                                                font.pixelSize: 13
                                                color: "#dcdce6"
                                                elide: Text.ElideRight
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        // =====================================================
                        // 7. TIME & LANGUAGE CARD
                        // =====================================================

                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: langCol.implicitHeight + 36
                            radius: theme.radius
                            color: "#18181e"
                            border.color: "#282832"
                            border.width: 1
                            visible: win.cardVisible("language", "language locale region translation time timezonertl")

                            ColumnLayout {
                                id: langCol
                                anchors.fill: parent
                                anchors.margins: 18
                                spacing: 14

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: qsTr("Language & Region")
                                        font.pixelSize: 16
                                        font.bold: true
                                        color: "#ffffff"
                                    }
                                    Text {
                                        text: qsTr("Switch the active Omarchy display language and locale formatting live")
                                        font.pixelSize: 12
                                        color: "#9a9aa6"
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 12
                                    Text {
                                        Layout.preferredWidth: 200
                                        text: qsTr("Display Language")
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    ComboBox {
                                        Layout.fillWidth: true
                                        model: {
                                            var items = []
                                            for (var i = 0; i < backend.availableLanguages.length; ++i) {
                                                var l = backend.availableLanguages[i]
                                                items.push(l.code + " — " + l.name + " (" + l.englishName + ")")
                                            }
                                            return items
                                        }
                                        currentIndex: {
                                            for (var i = 0; i < backend.availableLanguages.length; ++i) {
                                                if (backend.availableLanguages[i].code === backend.currentLanguage)
                                                    return i
                                            }
                                            return 0
                                        }
                                        onActivated: {
                                            if (currentIndex >= 0 && currentIndex < backend.availableLanguages.length)
                                                backend.setSystemLanguage(backend.availableLanguages[currentIndex].code)
                                        }
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text {
                                        Layout.preferredWidth: 200
                                        text: qsTr("Current Timezone")
                                        color: "#d0d0da"
                                        font.pixelSize: 13
                                    }
                                    Text {
                                        text: backend.timezone + " • Uptime: " + backend.uptimeSummary
                                        color: "#ffffff"
                                        font.pixelSize: 13
                                        font.bold: true
                                    }
                                }
                            }
                        }

                        // =====================================================
                        // 8. TASK MANAGER & WINDOWS CARDS
                        // =====================================================

                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: taskHeaderCol.implicitHeight + 36
                            radius: theme.radius
                            color: "#18181e"
                            border.color: "#282832"
                            border.width: 1
                            visible: win.cardVisible("tasks", "task manager cpu memory ram disk usage load process monitor btop")

                            ColumnLayout {
                                id: taskHeaderCol
                                anchors.fill: parent
                                anchors.margins: 18
                                spacing: 14

                                RowLayout {
                                    Layout.fillWidth: true
                                    ColumnLayout {
                                        spacing: 2
                                        Text {
                                            text: qsTr("System Resource Telemetry")
                                            font.pixelSize: 16
                                            font.bold: true
                                            color: "#ffffff"
                                        }
                                        Text {
                                            text: qsTr("Real-time CPU, memory, disk usage, and load average") + " (" + backend.loadAverage + ")"
                                            font.pixelSize: 12
                                            color: "#9a9aa6"
                                        }
                                    }
                                    Item { Layout.fillWidth: true }
                                    Button {
                                        text: qsTr("Open btop Monitor")
                                        onClicked: backend.launchSystemTool("btop")
                                    }
                                    Button {
                                        highlighted: true
                                        text: qsTr("Refresh Processes")
                                        onClicked: backend.refreshProcesses()
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 14

                                    Repeater {
                                        model: [
                                            { title: qsTr("CPU"), pct: backend.cpuUsagePercent, sub: backend.cpuModel },
                                            { title: qsTr("Memory"), pct: backend.memoryUsagePercent, sub: backend.memorySummary },
                                            { title: qsTr("Disk"), pct: backend.diskUsagePercent, sub: "/" }
                                        ]
                                        delegate: Rectangle {
                                            Layout.fillWidth: true
                                            height: 82
                                            radius: theme.radius
                                            color: "#202028"
                                            border.color: "#2e2e3a"
                                            border.width: 1

                                            ColumnLayout {
                                                anchors.fill: parent
                                                anchors.margins: 12
                                                spacing: 6

                                                RowLayout {
                                                    Layout.fillWidth: true
                                                    Text {
                                                        text: modelData.title
                                                        font.pixelSize: 13
                                                        font.bold: true
                                                        color: "#e0e0ea"
                                                    }
                                                    Item { Layout.fillWidth: true }
                                                    Text {
                                                        text: win.formatNumber(modelData.pct, 0) + "%"
                                                        font.pixelSize: 16
                                                        font.bold: true
                                                        color: theme.accent
                                                    }
                                                }

                                                ProgressBar {
                                                    Layout.fillWidth: true
                                                    from: 0
                                                    to: 100
                                                    value: modelData.pct
                                                }

                                                Text {
                                                    Layout.fillWidth: true
                                                    text: modelData.sub
                                                    font.pixelSize: 11
                                                    color: "#8e8e9c"
                                                    elide: Text.ElideRight
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        // Open Hyprland Windows Card
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: openWinCol.implicitHeight + 36
                            radius: theme.radius
                            color: "#18181e"
                            border.color: "#282832"
                            border.width: 1
                            visible: win.cardVisible("tasks", "windows clients applications active open workspace close")

                            ColumnLayout {
                                id: openWinCol
                                anchors.fill: parent
                                anchors.margins: 18
                                spacing: 10

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text {
                                        text: qsTr("Open Hyprland Windows")
                                        font.pixelSize: 16
                                        font.bold: true
                                        color: "#ffffff"
                                    }
                                    Item { Layout.fillWidth: true }
                                    Text {
                                        text: qsTr("%n active windows", "", backend.openWindows.length)
                                        font.pixelSize: 12
                                        color: theme.accent
                                    }
                                }

                                Repeater {
                                    model: backend.openWindows
                                    delegate: Rectangle {
                                        Layout.fillWidth: true
                                        height: 40
                                        radius: Math.min(4, theme.radius)
                                        color: index % 2 === 0 ? "#1f1f28" : "transparent"

                                        RowLayout {
                                            anchors.fill: parent
                                            anchors.leftMargin: 12
                                            anchors.rightMargin: 12
                                            spacing: 12

                                            Text {
                                                Layout.preferredWidth: 60
                                                text: "WS " + modelData.workspace
                                                font.pixelSize: 12
                                                font.bold: true
                                                color: theme.accent
                                            }
                                            Text {
                                                Layout.preferredWidth: 160
                                                text: modelData.appClass
                                                font.pixelSize: 12
                                                font.family: "monospace"
                                                color: "#b0b0be"
                                                elide: Text.ElideRight
                                            }
                                            Text {
                                                Layout.fillWidth: true
                                                text: modelData.title
                                                font.pixelSize: 13
                                                color: "#ffffff"
                                                elide: Text.ElideRight
                                            }
                                            Button {
                                                text: qsTr("Close Window")
                                                onClicked: backend.closeHyprlandWindow(modelData.address)
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        // Running Processes Table Card
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: procCol.implicitHeight + 36
                            radius: theme.radius
                            color: "#18181e"
                            border.color: "#282832"
                            border.width: 1
                            visible: win.cardVisible("tasks", "processes pid task kill terminate cpu memory")

                            ColumnLayout {
                                id: procCol
                                anchors.fill: parent
                                anchors.margins: 18
                                spacing: 10

                                RowLayout {
                                    Layout.fillWidth: true
                                    ColumnLayout {
                                        spacing: 2
                                        Text {
                                            text: qsTr("Top Running Processes")
                                            font.pixelSize: 16
                                            font.bold: true
                                            color: "#ffffff"
                                        }
                                        Text {
                                            text: qsTr("Sorted by CPU and memory usage")
                                            font.pixelSize: 12
                                            color: "#9a9aa6"
                                        }
                                    }
                                    Item { Layout.fillWidth: true }
                                    Text {
                                        text: qsTr("%n processes shown", "", backend.processes.length)
                                        font.pixelSize: 12
                                        color: theme.accent
                                    }
                                }

                                Repeater {
                                    model: backend.processes
                                    delegate: Rectangle {
                                        Layout.fillWidth: true
                                        height: 38
                                        radius: Math.min(4, theme.radius)
                                        color: index % 2 === 0 ? "#1f1f28" : "transparent"

                                        RowLayout {
                                            anchors.fill: parent
                                            anchors.leftMargin: 12
                                            anchors.rightMargin: 12
                                            spacing: 12

                                            Text {
                                                Layout.preferredWidth: 70
                                                text: String(modelData.pid)
                                                font.pixelSize: 12
                                                font.family: "monospace"
                                                color: "#8e8e9c"
                                            }
                                            Text {
                                                Layout.fillWidth: true
                                                text: modelData.name
                                                font.pixelSize: 13
                                                font.bold: true
                                                color: "#f0f0f6"
                                                elide: Text.ElideRight
                                            }
                                            Text {
                                                Layout.preferredWidth: 90
                                                text: modelData.user
                                                font.pixelSize: 12
                                                color: "#9a9aa6"
                                            }
                                            Text {
                                                Layout.preferredWidth: 80
                                                text: win.formatNumber(modelData.cpu, 1) + "%"
                                                font.pixelSize: 12
                                                font.bold: true
                                                color: theme.accent
                                            }
                                            Text {
                                                Layout.preferredWidth: 95
                                                text: win.formatNumber(modelData.memMb, 1) + " MB"
                                                font.pixelSize: 12
                                                color: "#c8c8d4"
                                            }
                                            Button {
                                                text: qsTr("End Task")
                                                onClicked: backend.terminateProcess(modelData.pid, false)
                                            }
                                            Button {
                                                text: qsTr("Force Kill")
                                                onClicked: backend.terminateProcess(modelData.pid, true)
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        Item { height: 24 }
                    }
                }
            }

            // Bottom Status Bar
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 32
                color: "#141418"

                Rectangle {
                    anchors.top: parent.top
                    width: parent.width
                    height: 1
                    color: "#26262e"
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 18
                    anchors.rightMargin: 18

                    Text {
                        Layout.fillWidth: true
                        text: backend.statusMessage.length > 0 ? backend.statusMessage : qsTr("Ready")
                        font.pixelSize: 12
                        color: "#b0b0be"
                        elide: Text.ElideRight
                    }

                    Text {
                        text: "? " + qsTr("Shortcuts") + "  •  / " + qsTr("Find a setting...") + "  •  Space " + qsTr("Refresh") + "  •  Q " + qsTr("Quit Control")
                        font.pixelSize: 11
                        color: "#747482"
                    }
                }
            }
        }

        // Keyboard Shortcuts Overlay (? key), placed near pointer when over content or centered otherwise
        Rectangle {
            anchors.fill: parent
            color: "#88000000"
            visible: win.helpVisible

            MouseArea {
                anchors.fill: parent
                onClicked: win.helpVisible = false
            }

            Rectangle {
                id: helpCard
                width: 480
                implicitHeight: helpCol.implicitHeight + 40
                radius: theme.radius
                color: "#181820"
                border.color: theme.accent
                border.width: 1
                x: win.pointerInside
                   ? Math.max(24, Math.min(parent.width - width - 24, win.pointerX - width / 2))
                   : (parent.width - width) / 2
                y: win.pointerInside
                   ? Math.max(24, Math.min(parent.height - height - 24, win.pointerY - height / 2))
                   : (parent.height - height) / 2

                ColumnLayout {
                    id: helpCol
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: 12

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            text: qsTr("Keyboard Shortcuts")
                            font.pixelSize: 17
                            font.bold: true
                            color: "#ffffff"
                        }
                        Item { Layout.fillWidth: true }
                        Button {
                            text: qsTr("Close")
                            onClicked: win.helpVisible = false
                        }
                    }

                    Repeater {
                        model: [
                            { key: "?", desc: qsTr("Show or hide this shortcuts overlay") },
                            { key: "/", desc: qsTr("Focus settings search bar") },
                            { key: "Space", desc: qsTr("Refresh system telemetry and settings") },
                            { key: "1 – 8", desc: qsTr("Switch between settings categories") },
                            { key: "Ctrl+Z", desc: qsTr("Undo last configuration change") },
                            { key: "Ctrl+Shift+Z", desc: qsTr("Redo configuration change") },
                            { key: "Q", desc: qsTr("Quit Control") }
                        ]
                        delegate: RowLayout {
                            Layout.fillWidth: true
                            spacing: 14
                            Rectangle {
                                Layout.preferredWidth: 110
                                height: 28
                                radius: Math.min(4, theme.radius)
                                color: "#252530"
                                Text {
                                    anchors.centerIn: parent
                                    text: modelData.key
                                    font.pixelSize: 12
                                    font.family: "monospace"
                                    font.bold: true
                                    color: theme.accent
                                }
                            }
                            Text {
                                Layout.fillWidth: true
                                text: modelData.desc
                                font.pixelSize: 13
                                color: "#dcdce6"
                            }
                        }
                    }
                }
            }
        }
    }
}

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1060
    height: 760
    minimumWidth: 820
    minimumHeight: 560
    visible: true
    title: "Memclean"
    color: "#0e0e10"

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    property bool helpVisible: false
    property string selectedId: ""
    readonly property var sys: backend.system
    readonly property var selected: {
        const apps = backend.apps
        for (let i = 0; i < apps.length; ++i)
            if (apps[i].id === selectedId)
                return apps[i]
        return null
    }
    readonly property bool overlay: helpVisible || hogDialog.visible

    function move(delta) {
        const apps = backend.apps
        if (!apps.length)
            return
        let at = 0
        for (let i = 0; i < apps.length; ++i)
            if (apps[i].id === selectedId)
                at = i + delta
        at = Math.max(0, Math.min(apps.length - 1, at))
        selectedId = apps[at].id
        list.positionViewAtIndex(at, ListView.Contain)
    }
    function withSelected(action) {
        if (selected && !overlay)
            action(selected.id)
    }
    function fixed(value, digits) {
        return Number(value).toLocaleString(Qt.locale(), 'f', digits) + (translator.language ? "" : "")
    }

    Component.onCompleted: if (backend.apps.length) selectedId = backend.apps[0].id

    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut { sequence: "Esc"; context: Qt.ApplicationShortcut; onActivated: { win.helpVisible = false; hogDialog.close() } }
    Shortcut { sequence: "Q"; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }
    Shortcut { sequence: "Space"; context: Qt.ApplicationShortcut; enabled: !win.overlay; onActivated: backend.optimise() }
    Shortcut { sequences: ["Down", "J"]; context: Qt.ApplicationShortcut; onActivated: win.move(1) }
    Shortcut { sequences: ["Up", "K"]; context: Qt.ApplicationShortcut; onActivated: win.move(-1) }
    Shortcut { sequences: ["C", "Delete"]; context: Qt.ApplicationShortcut; onActivated: win.withSelected(backend.close) }
    Shortcut { sequences: ["Shift+C", "Shift+Delete"]; context: Qt.ApplicationShortcut; onActivated: win.withSelected(backend.forceClose) }
    Shortcut { sequence: "F"; context: Qt.ApplicationShortcut; onActivated: win.withSelected(backend.toggleFreeze) }
    Shortcut { sequence: "T"; context: Qt.ApplicationShortcut; onActivated: win.withSelected(backend.trim) }
    Shortcut { sequence: "P"; context: Qt.ApplicationShortcut; onActivated: win.withSelected(backend.toggleProtect) }
    Shortcut { sequence: "A"; context: Qt.ApplicationShortcut; onActivated: backend.cycleAutopilot() }
    Shortcut { sequence: "S"; context: Qt.ApplicationShortcut; onActivated: backend.sortKey = backend.sortKey === "impact" ? "memory" : "impact" }
    Shortcut { sequence: "H"; context: Qt.ApplicationShortcut; enabled: !win.overlay; onActivated: hogDialog.openWith(backend.hogs()) }

    // Right-to-left languages mirror the window; the Translator sets the
    // application's layout direction.
    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        ColumnLayout {
            anchors { fill: parent; margins: 22 }
            spacing: 16

            // Title and the two modes.
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                Rectangle {
                    width: 34; height: 34; radius: theme.radius
                    color: theme.accent
                    Text { anchors.centerIn: parent; text: "⚡"; font.pixelSize: 18; color: theme.accentForeground }
                }
                ColumnLayout {
                    spacing: 0
                    Text { text: "Memclean"; color: "#f2f2f5"; font.pixelSize: 20; font.weight: Font.DemiBold }
                    Text { text: qsTr("What your apps cost, and what to do about it"); color: "#7a7a83"; font.pixelSize: 12 }
                }
                Item { Layout.fillWidth: true }
                Chip {
                    label: qsTr("Power")
                    value: backend.powerProfile === "power-saver" ? qsTr("Power Saver")
                         : backend.powerProfile === "balanced" ? qsTr("Balanced")
                         : backend.powerProfile === "performance" ? qsTr("Performance") : "—"
                    lit: false
                }
                Chip {
                    label: qsTr("Autopilot") + "  A"
                    value: backend.autopilot === 0 ? qsTr("Off") : backend.autopilot === 1 ? qsTr("Advise") : qsTr("Act")
                    lit: backend.autopilot === 2
                    onTapped: backend.cycleAutopilot()
                }
            }

            // Gauges.
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                StatCard {
                    Layout.fillWidth: true
                    label: qsTr("Memory")
                    value: win.fixed(sys.memPercent || 0, 0)
                    unit: "%"
                    detail: qsTr("%1 of %2 in use").arg(backend.formatBytes(sys.memUsed || 0)).arg(backend.formatBytes(sys.memTotal || 0))
                    history: backend.memoryHistory
                    lineColor: "#bf8bff"
                    alarm: (sys.memPercent || 0) > 90
                }
                StatCard {
                    Layout.fillWidth: true
                    label: qsTr("CPU")
                    value: win.fixed(sys.cpuPercent || 0, 0)
                    unit: "%"
                    detail: qsTr("%n cores", "", sys.cores || 0)
                    history: backend.cpuHistory
                    lineColor: theme.accent
                }
                StatCard {
                    Layout.fillWidth: true
                    label: qsTr("Power draw")
                    value: sys.onBattery ? win.fixed(sys.watts || 0, 1) : (sys.hasBattery ? qsTr("AC") : "—")
                    unit: sys.onBattery ? "W" : ""
                    detail: !sys.hasBattery ? qsTr("No battery")
                          : sys.onBattery && sys.minutesLeft > 0
                              ? qsTr("%1% · %2 h %3 min left").arg(sys.battery).arg(Math.floor(sys.minutesLeft / 60)).arg(Math.round(sys.minutesLeft % 60))
                              : qsTr("%1% · plugged in").arg(sys.battery)
                    history: backend.powerHistory
                    maximum: 30
                    lineColor: "#30d158"
                }
                StatCard {
                    Layout.fillWidth: true
                    label: qsTr("Swap & pressure")
                    value: backend.formatBytes(sys.swapUsed || 0).split(" ")[0]
                    unit: backend.formatBytes(sys.swapUsed || 0).split(" ")[1] || ""
                    detail: (sys.pressure || 0) >= 10 ? qsTr("Apps are stalling on memory (%1%)").arg(win.fixed(sys.pressure, 1))
                                                     : qsTr("No memory stalls")
                    history: []
                    alarm: (sys.pressure || 0) >= 10
                }
            }

            // The one thing worth doing now.
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: insightText.implicitHeight + 24
                radius: theme.radius
                color: Qt.rgba(Material.accentColor.r, Material.accentColor.g, Material.accentColor.b, 0.08)
                Rectangle { width: 3; height: parent.height; color: theme.accent; radius: Math.min(2, theme.radius) }
                RowLayout {
                    anchors { fill: parent; leftMargin: 16; rightMargin: 12 }
                    spacing: 12
                    Text {
                        id: insightText
                        Layout.fillWidth: true
                        text: backend.insight
                        color: "#e6e6ea"
                        font.pixelSize: 14
                        wrapMode: Text.WordWrap
                    }
                    Rectangle {
                        implicitWidth: optimiseLabel.implicitWidth + 28
                        implicitHeight: 34
                        radius: Math.min(6, theme.radius)
                        color: optimiseTap.pressed ? Qt.darker(theme.accent, 1.2) : theme.accent
                        opacity: backend.busy ? 0.6 : 1
                        TapHandler { id: optimiseTap; enabled: !backend.busy; onTapped: backend.optimise() }
                        Text {
                            id: optimiseLabel
                            anchors.centerIn: parent
                            text: backend.busy ? qsTr("Working…") : qsTr("Optimise") + "   Space"
                            color: theme.accentForeground
                            font.pixelSize: 13
                            font.weight: Font.DemiBold
                        }
                    }
                    Button {
                        text: qsTr("Close hogs") + "  H"
                        flat: true
                        onClicked: hogDialog.openWith(backend.hogs())
                    }
                }
            }

            // Column headings, clickable to sort.
            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 36
                Layout.rightMargin: 14
                spacing: 14
                Heading { text: qsTr("%n apps", "", backend.apps.length); Layout.fillWidth: true; Layout.preferredWidth: 260; horizontalAlignment: Text.AlignLeft }
                Heading { text: qsTr("Memory") + (backend.sortKey === "memory" ? " ▾" : ""); Layout.preferredWidth: 150; active: backend.sortKey === "memory"; onTapped: backend.sortKey = "memory" }
                Heading { text: qsTr("CPU"); Layout.preferredWidth: 64 }
                Heading { text: qsTr("Power"); Layout.preferredWidth: 64 }
                Heading { text: qsTr("Impact") + (backend.sortKey === "impact" ? " ▾" : ""); Layout.preferredWidth: 120; active: backend.sortKey === "impact"; onTapped: backend.sortKey = "impact" }
            }

            ListView {
                id: list
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                spacing: 2
                model: backend.apps
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}
                delegate: AppRow {
                    width: list.width
                    selected: modelData.id === win.selectedId
                    onClicked: win.selectedId = modelData.id
                }
                Text {
                    anchors.centerIn: parent
                    visible: backend.error.length > 0
                    width: parent.width * 0.7
                    wrapMode: Text.WordWrap
                    horizontalAlignment: Text.AlignHCenter
                    text: backend.error
                    color: "#ff5f56"
                    font.pixelSize: 14
                }
            }

            // Actions for the selected app, and what happened lately.
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Text {
                    text: win.selected ? win.selected.name : ""
                    color: "#f2f2f5"
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    Layout.maximumWidth: 180
                    elide: Text.ElideRight
                }
                ActionButton { text: qsTr("Close"); key: "C"; onClicked: win.withSelected(backend.close) }
                ActionButton { text: win.selected && win.selected.frozen ? qsTr("Thaw") : qsTr("Freeze"); key: "F"; onClicked: win.withSelected(backend.toggleFreeze) }
                ActionButton { text: qsTr("Trim"); key: "T"; onClicked: win.withSelected(backend.trim) }
                ActionButton { text: win.selected && win.selected.protected ? qsTr("Unprotect") : qsTr("Protect"); key: "P"; onClicked: win.withSelected(backend.toggleProtect) }
                Item { Layout.fillWidth: true }
                Text {
                    Layout.maximumWidth: 420
                    elide: Text.ElideRight
                    text: backend.log.length ? backend.log[0].time + "  " + backend.log[0].text : qsTr("Press ? for every shortcut")
                    color: "#8a8a93"
                    font.pixelSize: 12
                }
            }
        }

        // Every shortcut.
        Rectangle {
            anchors.fill: parent
            visible: win.helpVisible
            color: "#d90e0e10"
            TapHandler { onTapped: win.helpVisible = false }
            Rectangle {
                anchors.centerIn: parent
                width: 520
                height: helpColumn.implicitHeight + 48
                radius: theme.radius
                color: "#16161a"
                border.color: "#2a2a30"
                ColumnLayout {
                    id: helpColumn
                    anchors { fill: parent; margins: 24 }
                    spacing: 9
                    Text { text: qsTr("Shortcuts"); color: "#f2f2f5"; font.pixelSize: 18; font.weight: Font.DemiBold; Layout.bottomMargin: 6 }
                    Repeater {
                        model: [
                            ["Space", qsTr("Optimise: trim idle apps, leave Performance mode on battery")],
                            ["↑ ↓  J K", qsTr("Select an app")],
                            ["C", qsTr("Close the app (it may ask about unsaved work)")],
                            ["Shift+C", qsTr("Force-close the app")],
                            ["F", qsTr("Freeze or thaw; a frozen app wakes when you switch to it")],
                            ["T", qsTr("Trim: move its idle memory to compressed swap")],
                            ["P", qsTr("Protect it from Autopilot and sweeps")],
                            ["H", qsTr("Close the biggest energy hogs")],
                            ["A", qsTr("Autopilot: Off, Advise, Act")],
                            ["S", qsTr("Sort by impact or memory")],
                            ["?", qsTr("Show or hide this help")],
                            ["Q", qsTr("Quit")],
                        ]
                        delegate: RowLayout {
                            required property var modelData
                            spacing: 16
                            Rectangle {
                                Layout.preferredWidth: 84
                                implicitHeight: 24
                                radius: Math.min(4, theme.radius)
                                color: "#24242a"
                                Text { anchors.centerIn: parent; text: modelData[0]; color: theme.accent; font.pixelSize: 12; font.family: "monospace" }
                            }
                            Text { Layout.fillWidth: true; text: modelData[1]; color: "#d0d0d6"; font.pixelSize: 13; wrapMode: Text.WordWrap }
                        }
                    }
                }
            }
        }
    }

    // Confirms which hogs to close; nothing closes without Enter or a click.
    Dialog {
        id: hogDialog
        property var hogs: []
        property var chosen: ({})
        function openWith(list) {
            hogs = list
            const all = {}
            for (const hog of list)
                all[hog.id] = true
            chosen = all
            open()
        }
        anchors.centerIn: parent
        width: 520
        modal: true
        title: hogs.length ? qsTr("Close the biggest energy hogs?") : qsTr("No hogs right now")
        Material.roundedScale: theme.radius
        standardButtons: hogs.length ? Dialog.Ok | Dialog.Cancel : Dialog.Close
        onAccepted: {
            const ids = []
            for (const hog of hogs)
                if (chosen[hog.id])
                    ids.push(hog.id)
            backend.closeApps(ids)
        }
        Shortcut { sequences: ["Return", "Enter"]; enabled: hogDialog.visible; onActivated: hogDialog.accept() }

        ColumnLayout {
            anchors.fill: parent
            spacing: 4
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                color: "#a8a8b0"
                font.pixelSize: 13
                text: hogDialog.hogs.length
                      ? qsTr("Each app closes the normal way, so it can still ask about unsaved work. Protected apps and the one you're using are never on this list.")
                      : qsTr("Every app is protected, in use, or idle. Nothing to close.")
            }
            Repeater {
                model: hogDialog.hogs
                delegate: CheckBox {
                    required property var modelData
                    Layout.fillWidth: true
                    checked: hogDialog.chosen[modelData.id] === true
                    onToggled: {
                        const next = Object.assign({}, hogDialog.chosen)
                        next[modelData.id] = checked
                        hogDialog.chosen = next
                    }
                    text: modelData.name + "   ·   " + backend.formatBytes(modelData.memory) + "   ·   "
                          + win.fixed(modelData.cpu, 1) + "% CPU"
                          + (modelData.watts > 0.05 ? "   ·   ≈" + win.fixed(modelData.watts, 1) + " W" : "")
                }
            }
        }
    }

    component Chip: Rectangle {
        id: chip
        property string label
        property string value
        property bool lit
        signal tapped()
        implicitWidth: chipRow.implicitWidth + 24
        implicitHeight: 34
        radius: theme.radius
        color: lit ? Qt.rgba(Material.accentColor.r, Material.accentColor.g, Material.accentColor.b, 0.18) : "#16161a"
        border.color: lit ? theme.accent : "#24242a"
        TapHandler { onTapped: chip.tapped() }
        Row {
            id: chipRow
            anchors.centerIn: parent
            spacing: 8
            Text { text: chip.label; color: "#8a8a93"; font.pixelSize: 12 }
            Text { text: chip.value; color: chip.lit ? theme.accent : "#f2f2f5"; font.pixelSize: 13; font.weight: Font.DemiBold }
        }
    }

    component Heading: Text {
        id: heading
        property bool active: false
        signal tapped()
        color: active ? theme.accent : "#7a7a83"
        font.pixelSize: 11
        font.letterSpacing: 1.1
        font.capitalization: Font.AllUppercase
        horizontalAlignment: Text.AlignRight
        TapHandler { onTapped: heading.tapped() }
    }

    component ActionButton: Button {
        property string key
        flat: true
        enabled: win.selected !== null
        text: ""
        contentItem: Row {
            spacing: 6
            Text { text: parent.parent.text; color: parent.parent.enabled ? "#e6e6ea" : "#55555c"; font.pixelSize: 13 }
            Text { text: parent.parent.key; color: theme.accent; font.pixelSize: 12; font.family: "monospace" }
        }
    }
}

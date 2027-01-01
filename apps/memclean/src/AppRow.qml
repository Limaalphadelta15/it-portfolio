import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// One app in the list: its name and state, then what it costs.
Rectangle {
    id: row
    required property var modelData
    required property int index
    property bool selected: false
    signal clicked()

    readonly property var app: modelData
    readonly property bool hot: app.runaway || app.cpu * (backend.system.cores || 1) >= 30

    height: 52
    radius: Math.min(6, theme.radius)
    color: selected ? Qt.rgba(Material.accentColor.r, Material.accentColor.g, Material.accentColor.b, 0.13)
                    : hover.hovered ? "#1a1a1f" : "transparent"
    border.color: selected ? Qt.rgba(Material.accentColor.r, Material.accentColor.g, Material.accentColor.b, 0.5) : "transparent"
    opacity: app.frozen ? 0.62 : 1

    HoverHandler { id: hover }
    TapHandler { onTapped: row.clicked() }

    RowLayout {
        anchors { fill: parent; leftMargin: 14; rightMargin: 14 }
        spacing: 14

        // Status dot: red when it's burning CPU, blue when frozen.
        Rectangle {
            width: 8; height: 8; radius: 4
            color: app.frozen ? "#5fb3ff" : row.hot ? "#ff5f56" : app.focused ? theme.accent : "#3a3a42"
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.preferredWidth: 260
            spacing: 1
            RowLayout {
                spacing: 8
                Text {
                    text: app.name
                    color: "#f2f2f5"
                    font.pixelSize: 15
                    font.weight: Font.Medium
                    elide: Text.ElideRight
                    Layout.maximumWidth: 260
                }
                Badge { visible: app.frozen; text: qsTr("frozen"); tint: "#5fb3ff" }
                Badge { visible: app.protected; text: qsTr("protected"); tint: "#8a8a93" }
                Badge { visible: app.runaway; text: qsTr("runaway"); tint: "#ff5f56" }
                Badge { visible: app.stuck; text: qsTr("not responding"); tint: "#ff9f0a" }
                Badge { visible: app.closing && !app.stuck; text: qsTr("closing"); tint: "#ff9f0a" }
            }
            Text {
                Layout.fillWidth: true
                text: app.service ? qsTr("Background service · %n processes", "", app.processes)
                                  : app.detail + (app.windows > 0 ? "  ·  " + qsTr("%n windows", "", app.windows) : "")
                color: "#7a7a83"
                font.pixelSize: 12
                elide: Text.ElideRight
            }
        }

        Meter {
            Layout.preferredWidth: 150
            label: backend.formatBytes(app.memory)
            share: app.memoryShare
            tint: "#bf8bff"
        }
        Text {
            Layout.preferredWidth: 64
            horizontalAlignment: Text.AlignRight
            text: app.cpu.toLocaleString(Qt.locale(), 'f', 1) + "%" + (translator.language ? "" : "")
            color: row.hot ? "#ff5f56" : "#d0d0d6"
            font.pixelSize: 14
            font.family: "monospace"
        }
        Text {
            Layout.preferredWidth: 64
            horizontalAlignment: Text.AlignRight
            text: backend.system.onBattery && app.watts > 0.05 ? "≈" + app.watts.toLocaleString(Qt.locale(), 'f', 1) + " W" : "—"
            color: "#d0d0d6"
            font.pixelSize: 14
            font.family: "monospace"
        }
        Meter {
            Layout.preferredWidth: 120
            label: Math.round(app.impact).toLocaleString(Qt.locale(), 'f', 0)
            share: app.impactShare
            tint: row.hot ? "#ff5f56" : theme.accent
        }
    }

    component Badge: Rectangle {
        property alias text: label.text
        property color tint
        implicitWidth: label.implicitWidth + 12
        implicitHeight: 18
        radius: Math.min(4, theme.radius)
        color: Qt.rgba(tint.r, tint.g, tint.b, 0.16)
        Text { id: label; anchors.centerIn: parent; color: parent.tint; font.pixelSize: 11 }
    }

    component Meter: ColumnLayout {
        property string label
        property real share
        property color tint
        spacing: 4
        Text { text: parent.label; color: "#d0d0d6"; font.pixelSize: 13; font.family: "monospace"; Layout.alignment: Qt.AlignRight }
        Rectangle {
            Layout.fillWidth: true
            height: 4
            radius: 2
            color: "#24242a"
            Rectangle {
                width: parent.width * Math.max(0.02, Math.min(1, parent.parent.share))
                height: parent.height
                radius: 2
                color: parent.parent.tint
                Behavior on width { NumberAnimation { duration: 400; easing.type: Easing.OutCubic } }
            }
        }
    }
}

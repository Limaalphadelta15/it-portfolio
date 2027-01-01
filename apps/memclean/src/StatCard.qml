import QtQuick
import QtQuick.Layouts

// One gauge in the header: a label, a big number, a line under it, and the
// last three minutes as a sparkline.
Rectangle {
    id: card
    property string label
    property string value
    property string unit
    property string detail
    property var history: []
    property real maximum: 100
    property color lineColor: theme.accent
    property bool alarm: false

    radius: theme.radius
    color: "#16161a"
    border.color: alarm ? "#ff5f56" : "#24242a"
    border.width: 1
    implicitHeight: 118

    Sparkline {
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 1 }
        height: 46
        values: card.history
        maximum: card.maximum
        color: card.alarm ? "#ff5f56" : card.lineColor
        opacity: 0.9
    }

    ColumnLayout {
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 }
        spacing: 2
        Text {
            text: card.label
            color: "#8a8a93"
            font.pixelSize: 12
            font.letterSpacing: 1.2
            font.capitalization: Font.AllUppercase
        }
        Row {
            spacing: 4
            Text { text: card.value; color: "#f2f2f5"; font.pixelSize: 28; font.weight: Font.DemiBold }
            Text { text: card.unit; color: "#8a8a93"; font.pixelSize: 14; anchors.baseline: parent.children[0].baseline }
        }
        Text {
            Layout.fillWidth: true
            text: card.detail
            color: "#a8a8b0"
            font.pixelSize: 12
            elide: Text.ElideRight
        }
    }
}

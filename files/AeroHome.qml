import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    gradient: Gradient {
        GradientStop { position: 0; color: "#31507c" }
        GradientStop { position: 1; color: "#0a1424" }
    }
    component Label2: Text { color: "#eef4ff"; font.pixelSize: 14; elide: Text.ElideRight; textFormat: Text.PlainText }
    component Btn: Button {
        id: b
        property color fill: "#22406a"
        contentItem: Label2 { text: b.text; horizontalAlignment: Text.AlignHCenter }
        background: Rectangle { implicitHeight: 36; radius: 10; color: b.fill; opacity: b.down ? 0.7 : 1; border.color: b.visualFocus ? "white" : "#335f8fd0" }
    }
    ColumnLayout {
        anchors.fill: parent; anchors.margins: 18; spacing: 14
        TextField {
            id: search
            Layout.fillWidth: true; implicitHeight: 40; leftPadding: 14
            placeholderText: "Search instances..."; color: "#eef4ff"; placeholderTextColor: "#93a7c6"
            background: Rectangle { radius: 12; color: "#b3142238"; border.color: search.activeFocus ? "#1f7bf2" : "#335f8fd0" }
        }
        Label2 { text: "Your instances"; font.pixelSize: 20; font.bold: true }
        GridView {
            id: grid
            Layout.fillWidth: true; Layout.fillHeight: true; clip: true
            cellWidth: width / Math.max(1, Math.floor(width / 220)); cellHeight: 140
            model: aero.instances.filter(i => i.name.toLowerCase().includes(search.text.toLowerCase()))
            ScrollBar.vertical: ScrollBar {}
            delegate: Item {
                id: cell
                required property var modelData
                width: grid.cellWidth; height: grid.cellHeight
                Rectangle {
                    anchors.fill: parent; anchors.rightMargin: 12; anchors.bottomMargin: 12
                    radius: 14; color: "#b3142238"; border.color: "#335f8fd0"
                    ColumnLayout {
                        anchors.fill: parent; anchors.margins: 14
                        Label2 { text: cell.modelData.name; font.bold: true; Layout.fillWidth: true }
                        Label2 { text: "Minecraft " + cell.modelData.version; color: "#93a7c6" }
                        Item { Layout.fillHeight: true }
                        RowLayout {
                            Btn { text: "Play"; fill: "#1f7bf2"; Layout.fillWidth: true; onClicked: aero.play(cell.modelData.id) }
                            Btn { text: "Manage"; onClicked: aero.manage(cell.modelData.id) }
                        }
                    }
                }
            }
        }
    }
}

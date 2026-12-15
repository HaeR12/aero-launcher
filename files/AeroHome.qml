import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    id: root
    readonly property color ink: "#eef4ff"
    readonly property color muted: "#93a7c6"
    readonly property color accent: "#1f7bf2"
    readonly property color glass: "#a6142238"
    readonly property color edge: "#335f8fd0"
    property bool listMode: false
    property var closed: []
    property var recent: aero.instances.filter(i => i.lastPlayed > 0).sort((a, b) => b.lastPlayed - a.lastPlayed)
    property var filtered: aero.instances.filter(i => i.name.toLowerCase().includes(search.text.toLowerCase()))
    property var groups: [...new Set(filtered.map(i => i.group || "Ungrouped"))].sort()
    property int totalSeconds: aero.instances.reduce((sum, i) => sum + i.playtime, 0)

    function duration(sec) { const h = Math.floor(sec / 3600), m = Math.floor(sec % 3600 / 60); return h > 0 ? h + "h " + m + "m" : m + "m" }
    function toggle(g) { closed = closed.includes(g) ? closed.filter(x => x !== g) : [...closed, g] }

    gradient: Gradient {
        GradientStop { position: 0; color: "#2f4d7a" }
        GradientStop { position: 0.5; color: "#12223b" }
        GradientStop { position: 1; color: "#0a1424" }
    }
    Rectangle { width: 420; height: 420; radius: 210; x: parent.width - 300; y: -140; color: "#22d8855f" }
    Rectangle { width: 360; height: 360; radius: 180; x: 160; y: parent.height - 220; color: "#221f7bf2" }

    component Txt: Text { color: root.ink; font.pixelSize: 14; elide: Text.ElideRight; textFormat: Text.PlainText }
    component Glass: Rectangle { radius: 16; color: root.glass; border.color: root.edge }
    component Btn: Button {
        id: b
        property bool primary: false
        contentItem: Txt { text: b.text; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
        background: Rectangle {
            implicitHeight: 38; implicitWidth: 80; radius: 10
            color: b.primary ? root.accent : b.hovered ? "#3a5a94" : "#22406a"
            opacity: b.down ? 0.7 : 1; border.color: b.visualFocus ? "white" : root.edge
        }
    }
    component Icon: Item {
        property var inst
        property int side: 48
        width: side; height: side
        Rectangle { anchors.fill: parent; radius: width * 0.25; color: "#2a4f86"
            Txt { anchors.centerIn: parent; text: inst.name.charAt(0).toUpperCase(); font.bold: true; font.pixelSize: parent.width * 0.45 } }
        Image {
            anchors.fill: parent; fillMode: Image.PreserveAspectFit; smooth: true
            sourceSize: Qt.size(width * 2, height * 2); source: "image://aeroicons/" + encodeURIComponent(inst.icon)
        }
    }

    RowLayout {
        anchors.fill: parent; anchors.margins: 14; spacing: 14

        Glass {
            Layout.preferredWidth: 68; Layout.fillHeight: true
            ColumnLayout {
                anchors.fill: parent; anchors.margins: 10; spacing: 10
                ListView {
                    Layout.fillWidth: true; Layout.fillHeight: true; clip: true; spacing: 10
                    model: aero.instances
                    delegate: Icon {
                        required property var modelData
                        inst: modelData
                        MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; hoverEnabled: true
                            onClicked: aero.manage(modelData.id)
                            ToolTip.visible: containsMouse; ToolTip.text: modelData.name }
                    }
                }
                Btn { text: "+"; Layout.fillWidth: true; onClicked: aero.addInstance() }
                Btn { text: "⚙"; Layout.fillWidth: true; onClicked: aero.openSettings() }
            }
        }

        Glass {
            Layout.preferredWidth: 250; Layout.fillHeight: true
            ColumnLayout {
                anchors.fill: parent; anchors.margins: 16; spacing: 14
                RowLayout {
                    spacing: 12
                    Rectangle { width: 46; height: 46; radius: 23; color: root.accent
                        Txt { anchors.centerIn: parent; text: (aero.accountName || "?").charAt(0).toUpperCase(); font.bold: true; font.pixelSize: 20 } }
                    ColumnLayout { spacing: 0; Layout.fillWidth: true
                        Txt { text: aero.accountName || "No account"; font.bold: true; Layout.fillWidth: true }
                        Txt { text: "Microsoft"; color: root.muted; font.pixelSize: 12 } }
                }
                Rectangle { Layout.fillWidth: true; height: 1; color: root.edge }
                Txt { text: aero.instances.length + " instances"; color: root.muted }
                Txt { text: "Total playtime  " + duration(root.totalSeconds); color: root.muted }
                Txt { text: "Recently played"; font.bold: true; Layout.topMargin: 8 }
                Repeater {
                    model: root.recent.slice(0, 5)
                    delegate: RowLayout {
                        required property var modelData
                        Layout.fillWidth: true; spacing: 10
                        Icon { inst: modelData; side: 34 }
                        Txt { text: modelData.name; Layout.fillWidth: true }
                        Btn { text: "▶"; implicitWidth: 38; onClicked: aero.play(modelData.id) }
                    }
                }
                Item { Layout.fillHeight: true }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true; Layout.fillHeight: true; spacing: 14

            Glass {
                Layout.fillWidth: true; implicitHeight: 160; clip: true
                color: "transparent"
                Rectangle { anchors.fill: parent; radius: 16; border.color: root.edge
                    gradient: Gradient { orientation: Gradient.Horizontal
                        GradientStop { position: 0; color: "#142844" }
                        GradientStop { position: 0.7; color: "#4a4b80" }
                        GradientStop { position: 1; color: "#d8855f" } } }
                RowLayout {
                    anchors.fill: parent; anchors.margins: 22; spacing: 16
                    Icon { visible: root.recent.length > 0; inst: root.recent.length ? root.recent[0] : ({ name: "", icon: "" }); side: 84 }
                    ColumnLayout { spacing: 6; Layout.fillWidth: true
                        Txt { text: root.recent.length ? "Continue playing" : "Welcome to Aero Launcher"; color: "#cfe0ff" }
                        Txt { text: root.recent.length ? root.recent[0].name : "Create your first instance"; font.pixelSize: 26; font.bold: true; Layout.fillWidth: true }
                        Txt { visible: root.recent.length > 0; text: "Minecraft " + (root.recent.length ? root.recent[0].version : "") + "  ·  " + duration(root.recent.length ? root.recent[0].playtime : 0) + " played"; color: "#cfe0ff" }
                        RowLayout { spacing: 8
                            Btn { text: root.recent.length ? "Play" : "Create Game"; primary: true
                                onClicked: root.recent.length ? aero.play(root.recent[0].id) : aero.addInstance() }
                            Btn { visible: root.recent.length > 0; text: "Manage"; onClicked: aero.manage(root.recent[0].id) } }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true; spacing: 10
                Txt { text: "Current Instances"; font.pixelSize: 20; font.bold: true }
                TextField {
                    id: search
                    Layout.fillWidth: true; Layout.leftMargin: 14; implicitHeight: 38; leftPadding: 14
                    placeholderText: "Filter"; color: root.ink; placeholderTextColor: root.muted
                    background: Rectangle { radius: 10; color: root.glass; border.color: search.activeFocus ? root.accent : root.edge }
                }
                Btn { text: root.listMode ? "Grid" : "List"; onClicked: root.listMode = !root.listMode }
                Btn { text: "+ Create Game"; primary: true; onClicked: aero.addInstance() }
            }

            Flickable {
                Layout.fillWidth: true; Layout.fillHeight: true; clip: true
                contentHeight: groupsColumn.height; boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}
                Column {
                    id: groupsColumn
                    width: parent.width - 10; spacing: 14
                    Repeater {
                        model: root.groups
                        delegate: Column {
                            id: section
                            required property string modelData
                            width: groupsColumn.width; spacing: 10
                            readonly property bool open: !root.closed.includes(modelData)
                            Rectangle {
                                width: parent.width; height: 44; radius: 12; color: "#33208f8f"; border.color: "#5540c0b8"
                                Txt { x: 16; anchors.verticalCenter: parent.verticalCenter; text: section.modelData + "  (" + flow.items.length + ")"; font.bold: true }
                                Txt { anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter; text: section.open ? "⌄" : "›" }
                                MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.toggle(section.modelData) }
                            }
                            Flow {
                                id: flow
                                readonly property var items: root.filtered.filter(i => (i.group || "Ungrouped") === section.modelData)
                                readonly property int cols: root.listMode ? 1 : Math.max(1, Math.floor((width + 12) / 272))
                                visible: section.open; width: parent.width; spacing: 12
                                Repeater {
                                    model: flow.items
                                    delegate: Glass {
                                        required property var modelData
                                        width: (flow.width - (flow.cols - 1) * 12) / flow.cols; height: 72
                                        radius: 12
                                        MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: aero.manage(modelData.id) }
                                        RowLayout {
                                            anchors.fill: parent; anchors.margins: 12; spacing: 12
                                            Icon { inst: modelData; side: 44 }
                                            ColumnLayout { spacing: 0; Layout.fillWidth: true
                                                Txt { text: modelData.name; font.bold: true; Layout.fillWidth: true }
                                                Txt { text: modelData.version; color: root.muted; font.pixelSize: 12 } }
                                            Btn { text: "▶"; primary: true; implicitWidth: 40; onClicked: aero.play(modelData.id) }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

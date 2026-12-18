import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    id: root
    readonly property bool glass: aero.glass
    readonly property color ink: "#eef4ff"
    readonly property color muted: "#93a7c6"
    readonly property color accent: "#1f7bf2"
    readonly property color panel: glass ? "#55142238" : "#a6142238"
    readonly property color edge: "#335f8fd0"
    property bool listMode: false
    property string query: ""
    property var closed: []
    property var all: aero.instances
    property var selected: all.find(i => i.id === aero.selectedId)
    property var recent: all.filter(i => i.lastPlayed > 0).sort((a, b) => b.lastPlayed - a.lastPlayed)
    property var hero: selected || recent[0] || all[0]
    property var filtered: all.filter(i => i.name.toLowerCase().includes(query.toLowerCase()))
    property var groups: [...new Set(filtered.map(i => i.group || "Ungrouped"))].sort()

    function duration(sec) { const h = Math.floor(sec / 3600), m = Math.floor(sec % 3600 / 60); return h > 0 ? h + "h " + m + "m" : m + "m" }
    function toggle(g) { closed = closed.includes(g) ? closed.filter(x => x !== g) : [...closed, g] }

    color: glass ? "#33102038" : "transparent"
    Rectangle {
        anchors.fill: parent; visible: !root.glass
        gradient: Gradient {
            GradientStop { position: 0; color: "#2f4d7a" }
            GradientStop { position: 0.5; color: "#12223b" }
            GradientStop { position: 1; color: "#0a1424" }
        }
    }
    Rectangle { width: 420; height: 420; radius: 210; x: parent.width - 300; y: -140; color: "#22d8855f" }
    Rectangle { width: 360; height: 360; radius: 180; x: 160; y: parent.height - 220; color: "#221f7bf2" }

    component Txt: Text { color: root.ink; font.pixelSize: 14; elide: Text.ElideRight; textFormat: Text.PlainText }
    component Glass: Rectangle { radius: 16; color: root.panel; border.color: root.edge }
    component Btn: Button {
        id: b
        property bool primary: false
        scale: down ? 0.96 : hovered ? 1.03 : 1
        Behavior on scale { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
        contentItem: Txt { text: b.text; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
        background: Rectangle {
            implicitHeight: 38; implicitWidth: 80; radius: 10; border.color: b.visualFocus ? "white" : root.edge
            color: b.primary ? (b.hovered ? "#3b8cff" : root.accent) : (b.hovered ? "#3a5a94" : "#22406a")
            Behavior on color { ColorAnimation { duration: 140 } }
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

    Component {
        id: railC
        Glass {
            anchors.fill: parent; anchors.margins: 14
            ColumnLayout {
                anchors.fill: parent; anchors.margins: 10; spacing: 10
                ListView {
                    Layout.fillWidth: true; Layout.fillHeight: true; clip: true; spacing: 12
                    model: aero.instances
                    delegate: Icon {
                        required property var modelData
                        inst: modelData
                        scale: ma.containsMouse ? 1.1 : 1
                        Behavior on scale { NumberAnimation { duration: 140; easing.type: Easing.OutBack } }
                        Rectangle { anchors.fill: parent; anchors.margins: -4; radius: 14; color: "transparent"
                            border.width: 2; border.color: root.accent; opacity: aero.selectedId === modelData.id ? 1 : 0
                            Behavior on opacity { NumberAnimation { duration: 180 } } }
                        MouseArea { id: ma; anchors.fill: parent; cursorShape: Qt.PointingHandCursor; hoverEnabled: true
                            onClicked: aero.select(modelData.id)
                            ToolTip.visible: containsMouse; ToolTip.text: modelData.name }
                    }
                }
                Repeater {
                    model: [ { k: "add", g: "+", t: "Add" }, { k: "folders", g: "▤", t: "Folders" }, { k: "accounts", g: "☺", t: "Accounts" },
                             { k: "help", g: "?", t: "Help" }, { k: "menu", g: "☰", t: "Menu" }, { k: "settings", g: "⚙", t: "Settings" } ]
                    delegate: Button {
                        id: nb
                        required property var modelData
                        Layout.fillWidth: true; implicitHeight: 46
                        scale: down ? 0.94 : hovered ? 1.05 : 1
                        Behavior on scale { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
                        contentItem: Column { spacing: 0
                            Txt { width: nb.width - 10; horizontalAlignment: Text.AlignHCenter; text: nb.modelData.g; font.pixelSize: 17 }
                            Txt { width: nb.width - 10; horizontalAlignment: Text.AlignHCenter; text: nb.modelData.t; font.pixelSize: 9; elide: Text.ElideNone; color: root.muted } }
                        background: Rectangle { radius: 10; border.color: nb.visualFocus ? "white" : root.edge
                            color: nb.hovered ? "#3a5a94" : "#22406a"; Behavior on color { ColorAnimation { duration: 140 } } }
                        onClicked: { const p = nb.mapToItem(null, nb.width, 0); aero.navigate(nb.modelData.k, p.x, p.y) }
                    }
                }
            }
        }
    }

    Component {
        id: contentC
        ColumnLayout {
            anchors.fill: parent; anchors.margins: 14; spacing: 14

            Glass {
                id: heroCard
                Layout.fillWidth: true; implicitHeight: 160; clip: true; color: "transparent"
                opacity: 0
                Component.onCompleted: opacity = 1
                Behavior on opacity { NumberAnimation { duration: 400; easing.type: Easing.OutCubic } }
                Rectangle { anchors.fill: parent; radius: 16; border.color: root.edge
                    gradient: Gradient { orientation: Gradient.Horizontal
                        GradientStop { position: 0; color: root.glass ? "#99142844" : "#142844" }
                        GradientStop { position: 0.7; color: "#4a4b80" }
                        GradientStop { position: 1; color: "#d8855f" } } }
                RowLayout {
                    anchors.fill: parent; anchors.margins: 22; spacing: 16
                    Icon { visible: root.hero !== undefined; inst: root.hero ? root.hero : ({ name: "", icon: "" }); side: 84 }
                    ColumnLayout { spacing: 6; Layout.fillWidth: true
                        Txt { color: "#cfe0ff"; text: root.selected ? "Selected instance" : root.recent.length ? "Continue playing" : root.hero ? "Ready to play" : "Welcome to Aero Launcher" }
                        Txt { text: root.hero ? root.hero.name : "Create your first instance"; font.pixelSize: 26; font.bold: true; Layout.fillWidth: true }
                        Txt { visible: root.hero !== undefined; color: "#cfe0ff"
                            text: root.hero ? "Minecraft " + root.hero.version + "  ·  " + (root.hero.lastPlayed > 0 ? root.duration(root.hero.playtime) + " played" : "Not played yet") : "" }
                        RowLayout { spacing: 8
                            Btn { text: root.hero ? "Play" : "Create Game"; primary: true
                                onClicked: root.hero ? aero.play(root.hero.id) : aero.addInstance() }
                            Btn { visible: root.hero !== undefined; text: "Manage"; onClicked: aero.manage(root.hero.id) } }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true; spacing: 10
                Txt { text: "Current Instances"; font.pixelSize: 20; font.bold: true }
                TextField {
                    id: search
                    onTextChanged: root.query = text
                    Layout.fillWidth: true; Layout.leftMargin: 14; implicitHeight: 38; leftPadding: 14
                    placeholderText: "Filter"; color: root.ink; placeholderTextColor: root.muted
                    background: Rectangle { radius: 10; color: root.panel; border.width: search.activeFocus ? 2 : 1
                        border.color: search.activeFocus ? root.accent : root.edge
                        Behavior on border.color { ColorAnimation { duration: 150 } } }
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
                                width: parent.width; height: 44; radius: 12; border.color: "#5540c0b8"
                                color: headerHover.hovered ? "#4430a0a0" : "#33208f8f"
                                Behavior on color { ColorAnimation { duration: 150 } }
                                HoverHandler { id: headerHover; cursorShape: Qt.PointingHandCursor }
                                Txt { x: 16; anchors.verticalCenter: parent.verticalCenter; text: section.modelData + "  (" + flow.items.length + ")"; font.bold: true }
                                Txt { anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter; text: "⌄"
                                    rotation: section.open ? 0 : -90; Behavior on rotation { NumberAnimation { duration: 200; easing.type: Easing.OutCubic } } }
                                MouseArea { anchors.fill: parent; onClicked: root.toggle(section.modelData) }
                            }
                            Item {
                                width: parent.width; clip: true
                                height: section.open ? flow.height : 0
                                opacity: section.open ? 1 : 0
                                Behavior on height { NumberAnimation { duration: 240; easing.type: Easing.OutCubic } }
                                Behavior on opacity { NumberAnimation { duration: 200 } }
                                Flow {
                                    id: flow
                                    readonly property var items: root.filtered.filter(i => (i.group || "Ungrouped") === section.modelData)
                                    readonly property int cols: root.listMode ? 1 : Math.max(1, Math.floor((width + 12) / 272))
                                    width: parent.width; spacing: 12
                                    populate: Transition { NumberAnimation { properties: "opacity"; from: 0; to: 1; duration: 300 } }
                                    add: Transition { NumberAnimation { properties: "opacity,scale"; from: 0; to: 1; duration: 220 } }
                                    move: Transition { NumberAnimation { properties: "x,y"; duration: 220; easing.type: Easing.OutCubic } }
                                    Repeater {
                                        model: flow.items
                                        delegate: Rectangle {
                                            id: card
                                            required property var modelData
                                            readonly property bool isSelected: aero.selectedId === modelData.id
                                            width: (flow.width - (flow.cols - 1) * 12) / flow.cols; height: 72; radius: 12
                                            scale: hh.hovered ? 1.015 : 1
                                            color: isSelected ? "#cc1f4f8f" : hh.hovered ? "#77203a60" : root.panel
                                            border.color: isSelected ? root.accent : hh.hovered ? "#775f8fd0" : root.edge
                                            border.width: isSelected ? 2 : 1
                                            Behavior on scale { NumberAnimation { duration: 140; easing.type: Easing.OutCubic } }
                                            Behavior on color { ColorAnimation { duration: 160 } }
                                            Behavior on border.color { ColorAnimation { duration: 160 } }
                                            HoverHandler { id: hh; cursorShape: Qt.PointingHandCursor }
                                            TapHandler { onTapped: aero.select(card.modelData.id) }
                                            RowLayout {
                                                anchors.fill: parent; anchors.margins: 12; spacing: 12
                                                Icon { inst: card.modelData; side: 44 }
                                                ColumnLayout { spacing: 0; Layout.fillWidth: true
                                                    Txt { text: card.modelData.name; font.bold: true; Layout.fillWidth: true }
                                                    Txt { text: card.modelData.version; color: root.muted; font.pixelSize: 12 } }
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

    Loader { anchors.fill: parent; sourceComponent: aero.part === "rail" ? railC : contentC }
}

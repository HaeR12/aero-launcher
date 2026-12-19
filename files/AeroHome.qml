import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    id: root
    readonly property color ink: theme.ink
    readonly property color muted: theme.muted
    readonly property color accent: theme.accent
    readonly property color panel: "#10ffffff"
    readonly property color panelHover: "#1cffffff"
    readonly property color edge: "#24ffffff"
    readonly property bool darkText: theme.onAccent.hslLightness < 0.5
    property bool listMode: false
    property string query: ""
    property var closed: []
    property var all: aero.instances
    property var selected: all.find(i => i.id === aero.selectedId)
    property var recent: all.filter(i => i.lastPlayed > 0).sort((a, b) => b.lastPlayed - a.lastPlayed)
    property var hero: selected || recent[0] || all[0]
    property var filtered: all.filter(i => i.name.toLowerCase().includes(query.toLowerCase()))
    property var groups: [...new Set(filtered.map(i => i.group || "Ungrouped"))].sort()

    function alpha(c, a) { return Qt.rgba(c.r, c.g, c.b, a) }
    function duration(sec) { const h = Math.floor(sec / 3600), m = Math.floor(sec % 3600 / 60); return h > 0 ? h + "h " + m + "m" : m + "m" }
    function toggle(g) { closed = closed.includes(g) ? closed.filter(x => x !== g) : [...closed, g] }

    gradient: Gradient {
        GradientStop { position: 0; color: theme.bg0 }
        GradientStop { position: 0.45; color: theme.bg1 }
        GradientStop { position: 1; color: theme.bg2 }
    }
    // Ambient light behind the frosted panels.
    Rectangle { width: 440; height: 440; radius: 220; x: parent.width - 320; y: -160; color: root.alpha(theme.hero2, 0.16) }
    Rectangle { width: 380; height: 380; radius: 190; x: 120; y: parent.height - 240; color: root.alpha(theme.accent, 0.13) }

    component Txt: Text { color: root.ink; font.pixelSize: 14; elide: Text.ElideRight; textFormat: Text.PlainText }
    component Ico: Image {
        property string name
        property int size: 18
        width: size; height: size; smooth: true
        sourceSize: Qt.size(size * 2, size * 2)
        source: "qrc:/aero/icons/" + name + ".svg"
    }
    component Glass: Rectangle {
        radius: 16; border.color: root.edge
        gradient: Gradient {
            GradientStop { position: 0; color: "#1cffffff" }
            GradientStop { position: 1; color: "#0cffffff" }
        }
    }
    component Btn: Button {
        id: b
        property bool primary: false
        property string iconName: ""
        scale: down ? 0.97 : 1
        Behavior on scale { NumberAnimation { duration: 110; easing.type: Easing.OutCubic } }
        contentItem: Row {
            spacing: 6
            Ico { visible: b.iconName !== ""; anchors.verticalCenter: parent.verticalCenter; size: 16
                name: b.iconName === "" ? "plus" : b.iconName + (b.primary ? (root.darkText ? "-dark" : "-white") : "") }
            Txt { anchors.verticalCenter: parent.verticalCenter; text: b.text; font.pixelSize: 13; font.weight: Font.DemiBold
                color: b.primary ? theme.onAccent : root.ink }
        }
        background: Rectangle {
            implicitHeight: 36; implicitWidth: 80; radius: 8
            border.width: b.visualFocus ? 2 : 1
            border.color: b.visualFocus ? "white" : b.primary ? (b.hovered ? theme.accentHover : root.accent) : b.hovered ? "#46ffffff" : "#24ffffff"
            color: b.primary ? (b.down ? theme.accentPressed : b.hovered ? theme.accentHover : root.accent) : (b.down ? "#30ffffff" : b.hovered ? "#22ffffff" : "#12ffffff")
            Behavior on color { ColorAnimation { duration: 130 } }
            Behavior on border.color { ColorAnimation { duration: 130 } }
        }
    }
    component Icon: Item {
        property var inst
        property int side: 48
        width: side; height: side
        Rectangle { anchors.fill: parent; radius: width * 0.25; color: root.alpha(theme.accent, 0.35)
            Txt { anchors.centerIn: parent; text: inst.name.charAt(0).toUpperCase(); font.bold: true; font.pixelSize: parent.width * 0.45 } }
        Image {
            anchors.fill: parent; fillMode: Image.PreserveAspectFit; smooth: true
            sourceSize: Qt.size(width * 2, height * 2); source: "image://aeroicons/" + encodeURIComponent(inst.icon)
        }
    }

    ColumnLayout {
        anchors.fill: parent; anchors.margins: 14; spacing: 14

        Glass {
            id: heroCard
            Layout.fillWidth: true; implicitHeight: 160; clip: true
            opacity: 0
            Component.onCompleted: opacity = 1
            Behavior on opacity { NumberAnimation { duration: 400; easing.type: Easing.OutCubic } }
            Rectangle { anchors.fill: parent; radius: 16; border.color: root.edge
                gradient: Gradient { orientation: Gradient.Horizontal
                    GradientStop { position: 0; color: root.alpha(theme.bg1, 0.92) }
                    GradientStop { position: 0.7; color: theme.hero1 }
                    GradientStop { position: 1; color: theme.hero2 } } }
            RowLayout {
                anchors.fill: parent; anchors.margins: 22; spacing: 16
                Icon { visible: root.hero !== undefined; inst: root.hero ? root.hero : ({ name: "", icon: "" }); side: 84 }
                ColumnLayout { spacing: 6; Layout.fillWidth: true
                    Txt { color: "#cfe0ff"; text: root.selected ? "Selected instance" : root.recent.length ? "Continue playing" : root.hero ? "Ready to play" : "Welcome to Aero Launcher" }
                    Txt { text: root.hero ? root.hero.name : "Create your first instance"; font.pixelSize: 26; font.bold: true; Layout.fillWidth: true }
                    Txt { visible: root.hero !== undefined; color: "#cfe0ff"
                        text: root.hero ? "Minecraft " + root.hero.version + "  ·  " + (root.hero.lastPlayed > 0 ? root.duration(root.hero.playtime) + " played" : "Not played yet") : "" }
                    RowLayout { spacing: 8
                        Btn { text: root.hero ? "Play" : "Create Game"; primary: true; iconName: root.hero ? "player-play" : "plus"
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
                background: Rectangle { radius: 8; color: "#12ffffff"; border.width: search.activeFocus ? 2 : 1
                    border.color: search.activeFocus ? root.accent : root.edge
                    Behavior on border.color { ColorAnimation { duration: 150 } } }
            }
            Btn { text: ""; implicitWidth: 40; iconName: root.listMode ? "layout-grid" : "list"; onClicked: root.listMode = !root.listMode
                ToolTip.visible: hovered; ToolTip.text: root.listMode ? "Grid view" : "List view" }
            Btn { text: "Create Game"; primary: true; iconName: "plus"; onClicked: aero.addInstance() }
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
                            width: parent.width; height: 44; radius: 10; border.color: root.edge
                            color: headerHover.hovered ? root.panelHover : root.panel
                            Behavior on color { ColorAnimation { duration: 150 } }
                            HoverHandler { id: headerHover; cursorShape: Qt.PointingHandCursor }
                            Txt { x: 16; anchors.verticalCenter: parent.verticalCenter; text: section.modelData + "  (" + flow.items.length + ")"; font.bold: true }
                            Ico { anchors.right: parent.right; anchors.rightMargin: 16; anchors.verticalCenter: parent.verticalCenter; name: "chevron-down"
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
                                        color: isSelected ? root.alpha(theme.accent, 0.26) : hh.hovered ? root.panelHover : root.panel
                                        border.color: isSelected ? root.accent : hh.hovered ? "#44ffffff" : root.edge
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

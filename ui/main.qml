import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import com.controlcenter.app 1.0

ApplicationWindow {
    id: root

    // ── Window chrome ─────────────────────────────────────────────────────
    // Frameless floating panel. Tray icon controls show/hide from C++.
    width:  520
    height: 700
    minimumWidth:  360
    minimumHeight: 260
    flags:  Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.Tool
    visible: true

    Material.theme:   Material.Dark
    Material.accent:  Material.Teal
    Material.primary: Material.BlueGrey

    // ── Window background ─────────────────────────────────────────────────
    background: Rectangle {
        gradient: Gradient {
            orientation: Gradient.Vertical
            GradientStop { position: 0.0; color: "#12121f" }
            GradientStop { position: 1.0; color: "#0a0a14" }
        }
    }

    // ── Title / drag bar ──────────────────────────────────────────────────
    Rectangle {
        id: titleBar
        anchors { top: parent.top; left: parent.left; right: parent.right }
        height: 44
        color: "#1a1a2e"

        // Drag the whole window by dragging the title bar
        MouseArea {
            anchors { left: parent.left; right: windowBtns.left; top: parent.top; bottom: parent.bottom }
            cursorShape: Qt.SizeAllCursor
            property point startPos
            onPressed:  (m) => { startPos = Qt.point(m.x, m.y) }
            onPositionChanged: (m) => {
                if (!pressed) return
                root.x += m.x - startPos.x
                root.y += m.y - startPos.y
            }
        }

        Label {
            anchors { verticalCenter: parent.verticalCenter; left: parent.left; leftMargin: 14 }
            text: "⚙  Control Center"
            font.pixelSize: 14
            font.weight: Font.Medium
            color: "white"
        }

        // Window control buttons
        Row {
            id: windowBtns
            anchors { right: parent.right; rightMargin: 8; verticalCenter: parent.verticalCenter }
            spacing: 2

            // Add widget
            ToolButton {
                text: "＋"
                font.pixelSize: 16
                implicitWidth: 34; implicitHeight: 34
                ToolTip.visible: hovered; ToolTip.text: "Add widget"
                onClicked: addMenu.open()

                Menu {
                    id: addMenu
                    MenuItem {
                        text: "System Stats"
                        enabled: !dashboard.hasSensor
                        onTriggered: dashboard.showCard("sensor")
                    }
                    MenuItem {
                        text: "Now Playing"
                        enabled: !dashboard.hasMedia
                        onTriggered: dashboard.showCard("media")
                    }
                    MenuItem {
                        text: "Volume"
                        enabled: !dashboard.hasVolume
                        onTriggered: dashboard.showCard("volume")
                    }
                }
            }

            // Minimise to tray
            ToolButton {
                text: "─"
                font.pixelSize: 16
                implicitWidth: 34; implicitHeight: 34
                ToolTip.visible: hovered; ToolTip.text: "Minimise to tray"
                onClicked: root.hide()
            }

            // Close to tray
            ToolButton {
                text: "✕"
                font.pixelSize: 14
                implicitWidth: 34; implicitHeight: 34
                ToolTip.visible: hovered; ToolTip.text: "Close to tray"
                onClicked: root.hide()
            }
        }

        Rectangle {
            anchors { bottom: parent.bottom; left: parent.left; right: parent.right }
            height: 1
            color: Qt.rgba(1, 1, 1, 0.07)
        }
    }

    // ── Resize grip (bottom-right) ────────────────────────────────────────
    MouseArea {
        width: 18; height: 18
        anchors { right: parent.right; bottom: parent.bottom }
        cursorShape: Qt.SizeFDiagCursor
        property point _s
        property size  _o
        onPressed: (m) => { _s = Qt.point(m.x, m.y); _o = Qt.size(root.width, root.height) }
        onPositionChanged: (m) => {
            if (!pressed) return
            root.width  = Math.max(root.minimumWidth,  _o.width  + m.x - _s.x)
            root.height = Math.max(root.minimumHeight, _o.height + m.y - _s.y)
        }

        Canvas {
            anchors.fill: parent
            onPaint: {
                var ctx = getContext("2d")
                ctx.strokeStyle = "#44ffffff"
                ctx.lineWidth = 1
                for (var i = 0; i < 3; i++) {
                    var o = 4 + i * 5
                    ctx.beginPath(); ctx.moveTo(width, o); ctx.lineTo(o, height); ctx.stroke()
                }
            }
        }
    }

    // ── Dashboard scroll view ─────────────────────────────────────────────
    ScrollView {
        anchors {
            top:    titleBar.bottom; left: parent.left; right: parent.right; bottom: parent.bottom
            topMargin: 8; leftMargin: 10; rightMargin: 10; bottomMargin: 10
        }
        clip: true
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

        ColumnLayout {
            id: dashboard
            width: parent.width
            spacing: 8

            property bool hasSensor: true
            property bool hasMedia:  true
            property bool hasVolume: true

            function showCard(type) {
                if (type === "sensor") { sensorCard.visible = true;  hasSensor = true  }
                if (type === "media")  { mediaCard.visible  = true;  hasMedia  = true  }
                if (type === "volume") { volumeCard.visible = true;  hasVolume = true  }
            }

            // ── Sensor ────────────────────────────────────────────────────
            WidgetCard {
                id: sensorCard
                Layout.fillWidth: true
                title: "System Stats"
                expandedHeight: 120
                bodyItem: SensorWidget { }
                onRemoveRequested: { visible = false; dashboard.hasSensor = false }
            }

            // ── Media ─────────────────────────────────────────────────────
            WidgetCard {
                id: mediaCard
                Layout.fillWidth: true
                title: "Now Playing"
                expandedHeight: 215
                bodyItem: MediaWidget { }
                onRemoveRequested: { visible = false; dashboard.hasMedia = false }
            }

            // ── Volume ────────────────────────────────────────────────────
            WidgetCard {
                id: volumeCard
                Layout.fillWidth: true
                title: "Volume"
                expandedHeight: 90
                bodyItem: VolumeWidget { }
                onRemoveRequested: { visible = false; dashboard.hasVolume = false }
            }

            // ── Empty state ───────────────────────────────────────────────
            Label {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 48
                visible: !dashboard.hasSensor && !dashboard.hasMedia && !dashboard.hasVolume
                text: "No widgets — tap ＋ to add one"
                color: "#44ffffff"
                font.pixelSize: 13
            }

            Item { Layout.preferredHeight: 8 }
        }
    }
}

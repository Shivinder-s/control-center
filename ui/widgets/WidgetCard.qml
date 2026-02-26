import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// ── WidgetCard ─────────────────────────────────────────────────────────────
// A draggable, collapsible card that wraps any widget content.
// Expose via default property so children slot into the body area.

Rectangle {
    id: root

    property string title:      "Widget"
    property bool   collapsed:  false
    property bool   pinned:     false          // pinned cards can't be dragged
    property alias  bodyItem:   bodyLoader.sourceComponent

    // Minimum/maximum expand heights
    property int expandedHeight:  200
    property int headerHeight:     40

    // Signals to parent (dashboard) for remove / move
    signal removeRequested()
    signal dragStarted()
    signal dragEnded()

    // ── Geometry ──────────────────────────────────────────────────────────
    width:  parent ? parent.width : 320
    height: collapsed ? headerHeight : expandedHeight + headerHeight

    Behavior on height { NumberAnimation { duration: 220; easing.type: Easing.OutCubic } }

    radius:  10
    color:   "#1e1e2e"
    border.color: Qt.rgba(1, 1, 1, 0.07)
    border.width: 1

    layer.enabled: true
    layer.effect: null   // placeholder for drop-shadow shader

    // ── Drag support ──────────────────────────────────────────────────────
    property point _dragStart
    property point _origPos

    MouseArea {
        id: dragArea
        anchors { left: parent.left; right: closeBtn.left; top: parent.top }
        height: root.headerHeight
        cursorShape: root.pinned ? Qt.ArrowCursor : Qt.SizeAllCursor

        onPressed: (mouse) => {
            if (root.pinned) return
            root._dragStart = Qt.point(mouse.x, mouse.y)
            root._origPos   = Qt.point(root.x, root.y)
            root.dragStarted()
        }
        onPositionChanged: (mouse) => {
            if (root.pinned || !pressed) return
            root.x = root._origPos.x + (mouse.x - root._dragStart.x)
            root.y = root._origPos.y + (mouse.y - root._dragStart.y)
        }
        onReleased: root.dragEnded()
        onClicked:  root.collapsed = !root.collapsed
    }

    // ── Header row ────────────────────────────────────────────────────────
    RowLayout {
        id: header
        anchors { left: parent.left; right: parent.right; top: parent.top }
        height: root.headerHeight
        spacing: 0

        // Drag handle / title
        Item { width: 10 }

        Label {
            text: (root.collapsed ? "▶ " : "▼ ") + root.title
            font.pixelSize: 13
            font.weight: Font.Medium
            color: Material.accent
            Layout.fillWidth: true
            elide: Text.ElideRight
        }

        // Collapse / expand
        ToolButton {
            id: collapseBtn
            text: root.collapsed ? "⊞" : "⊟"
            font.pixelSize: 14
            implicitWidth: 32
            implicitHeight: root.headerHeight
            onClicked: root.collapsed = !root.collapsed
            ToolTip.visible: hovered
            ToolTip.text: root.collapsed ? "Expand" : "Collapse"
        }

        // Remove
        ToolButton {
            id: closeBtn
            text: "✕"
            font.pixelSize: 12
            implicitWidth: 32
            implicitHeight: root.headerHeight
            onClicked: root.removeRequested()
            ToolTip.visible: hovered
            ToolTip.text: "Remove widget"
        }

        Item { width: 4 }
    }

    // ── Divider ───────────────────────────────────────────────────────────
    Rectangle {
        anchors { left: parent.left; right: parent.right; top: header.bottom }
        height: 1
        color: Qt.rgba(1, 1, 1, 0.06)
        visible: !root.collapsed
    }

    // ── Body ──────────────────────────────────────────────────────────────
    Loader {
        id: bodyLoader
        anchors {
            left:   parent.left
            right:  parent.right
            top:    header.bottom
            bottom: parent.bottom
            margins: 12
        }
        visible: !root.collapsed
        clip: true
    }
}

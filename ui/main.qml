import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: root
    visible: true
    visibility: Window.FullScreen
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint

    // ── Material Dark theme ───────────────────────────────────────────────────
    Material.theme: Material.Dark
    Material.accent: Material.Teal
    Material.primary: Material.BlueGrey

    // ── Background ────────────────────────────────────────────────────────────
    background: Rectangle {
        gradient: Gradient {
            orientation: Gradient.Vertical
            GradientStop { position: 0.0; color: "#1a1a2e" }
            GradientStop { position: 1.0; color: "#0f0f1a" }
        }
    }

    // ── Main SwipeView ────────────────────────────────────────────────────────
    SwipeView {
        id: swipeView
        anchors {
            top: parent.top
            left: parent.left
            right: parent.right
            bottom: indicator.top
        }
        clip: true

        SensorPage  {}
        MediaPage   {}
        VolumePage  {}
    }

    // ── Page indicator dots ───────────────────────────────────────────────────
    PageIndicator {
        id: indicator
        anchors {
            bottom: parent.bottom
            bottomMargin: 8
            horizontalCenter: parent.horizontalCenter
        }
        count: swipeView.count
        currentIndex: swipeView.currentIndex
        interactive: true
        onCurrentIndexChanged: swipeView.currentIndex = currentIndex
    }

    // ── Swipe gesture hint on first launch ────────────────────────────────────
    Text {
        anchors {
            bottom: indicator.top
            bottomMargin: 4
            horizontalCenter: parent.horizontalCenter
        }
        text: "← swipe to navigate →"
        color: "#55ffffff"
        font.pixelSize: 12
        visible: swipeView.currentIndex === 0
        Behavior on opacity { NumberAnimation { duration: 300 } }
    }
}

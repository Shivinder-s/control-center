import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// ── Volume Page ───────────────────────────────────────────────────────────────
// Stage 0/1: Master volume slider + mute toggle.
// Stage 2 will add the per-app AudioSessionModel ListView below.

Item {
    id: root
    width: SwipeView.view ? SwipeView.view.width  : 480
    height: SwipeView.view ? SwipeView.view.height : 320

    ColumnLayout {
        anchors {
            fill: parent
            margins: 24
        }
        spacing: 16

        // Title
        Label {
            text: "Volume"
            font.pixelSize: 22
            font.weight: Font.Medium
            color: Material.accent
            Layout.alignment: Qt.AlignHCenter
        }

        // ── Master volume ─────────────────────────────────────────────────────
        GroupBox {
            title: "Master Volume"
            Layout.fillWidth: true

            ColumnLayout {
                anchors.fill: parent
                spacing: 12

                // Percentage label
                Label {
                    Layout.alignment: Qt.AlignHCenter
                    text: Math.round(AppModel.masterVolume * 100) + " %"
                    font.pixelSize: 32
                    font.weight: Font.Light
                    color: AppModel.masterMuted ? "#88ffffff" : "white"
                }

                // Volume slider
                Slider {
                    id: masterSlider
                    Layout.fillWidth: true
                    from: 0.0
                    to: 1.0
                    value: AppModel.masterVolume
                    live: true
                    enabled: !AppModel.masterMuted

                    onMoved: AppModel.setMasterVolume(value)

                    Behavior on value {
                        // Only animate external (non-drag) changes
                        enabled: !masterSlider.pressed
                        NumberAnimation { duration: 150; easing.type: Easing.OutCubic }
                    }
                }

                // Mute toggle
                RowLayout {
                    Layout.alignment: Qt.AlignHCenter
                    spacing: 8

                    Label {
                        text: AppModel.masterMuted ? "🔇 Muted" : "🔊 Unmuted"
                        font.pixelSize: 14
                        color: AppModel.masterMuted ? "orangered" : "#aaffffff"
                    }

                    Switch {
                        checked: !AppModel.masterMuted
                        onToggled: AppModel.toggleMasterMute()
                    }
                }
            }
        }

        // ── Per-app mixer placeholder (Stage 2) ───────────────────────────────
        GroupBox {
            title: "Application Mixer"
            Layout.fillWidth: true
            Layout.fillHeight: true

            Label {
                anchors.centerIn: parent
                text: "Per-app volume coming in Stage 2"
                color: "#55ffffff"
                font.pixelSize: 13
            }
        }
    }
}

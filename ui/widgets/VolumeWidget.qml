import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// ── VolumeWidget ──────────────────────────────────────────────────────────
// Master volume slider + mute toggle, compact form for the dashboard.

Item {
    id: root

    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        // ── Volume row ────────────────────────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            // Mute button as icon toggle
            ToolButton {
                text: AppModel.masterMuted ? "🔇" : "🔊"
                font.pixelSize: 18
                implicitWidth: 36; implicitHeight: 36
                onClicked: AppModel.toggleMasterMute()
                ToolTip.visible: hovered
                ToolTip.text: AppModel.masterMuted ? "Unmute" : "Mute"
            }

            Slider {
                id: volSlider
                Layout.fillWidth: true
                from: 0.0; to: 1.0
                value: AppModel.masterVolume
                live: true
                enabled: !AppModel.masterMuted
                onMoved: AppModel.setMasterVolume(value)

                Behavior on value {
                    enabled: !volSlider.pressed
                    NumberAnimation { duration: 120; easing.type: Easing.OutCubic }
                }
            }

            Label {
                text: Math.round(AppModel.masterVolume * 100) + "%"
                font.pixelSize: 13
                color: AppModel.masterMuted ? "#66ffffff" : "white"
                Layout.preferredWidth: 36
                horizontalAlignment: Text.AlignRight
            }
        }

        // ── Status label ──────────────────────────────────────────────────
        Label {
            Layout.alignment: Qt.AlignHCenter
            text: AppModel.masterMuted ? "🔇  Muted" : ""
            color: "orangered"
            font.pixelSize: 12
            visible: AppModel.masterMuted
        }

        // ── App mixer placeholder ─────────────────────────────────────────
        Label {
            Layout.alignment: Qt.AlignHCenter
            text: "Per-app mixer — Stage 2"
            color: "#33ffffff"
            font.pixelSize: 10
        }

        Item { Layout.fillHeight: true }
    }
}

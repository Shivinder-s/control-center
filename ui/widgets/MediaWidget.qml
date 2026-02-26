import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// ── MediaWidget ───────────────────────────────────────────────────────────
// Album art + track info + seek bar + transport controls in one compact block.

Item {
    id: root

    function formatTime(ms) {
        if (ms <= 0) return "0:00"
        var s = Math.floor(ms / 1000)
        return Math.floor(s / 60) + ":" + ("0" + (s % 60)).slice(-2)
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        // ── Art + Info ────────────────────────────────────────────────────
        RowLayout {
            spacing: 12
            Layout.fillWidth: true

            // Album art thumbnail
            Rectangle {
                width: 56; height: 56
                radius: 6
                color: "#33ffffff"

                Image {
                    id: art
                    anchors.fill: parent
                    anchors.margins: 2
                    source: AppModel.mediaAlbumArt
                    fillMode: Image.PreserveAspectCrop
                }
                Label {
                    anchors.centerIn: parent
                    text: "♪"
                    font.pixelSize: 26
                    color: "#88ffffff"
                    visible: art.status !== Image.Ready
                }
            }

            // Title + artist
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Label {
                    Layout.fillWidth: true
                    text: AppModel.mediaTitle.length > 0 ? AppModel.mediaTitle : "Nothing playing"
                    font.pixelSize: 13
                    font.weight: Font.Medium
                    color: "white"
                    elide: Text.ElideRight
                }
                Label {
                    Layout.fillWidth: true
                    text: AppModel.mediaArtist
                    font.pixelSize: 11
                    color: "#88ffffff"
                    elide: Text.ElideRight
                }
            }
        }

        // ── Seek bar ──────────────────────────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            Label {
                text: formatTime(AppModel.mediaPosition)
                font.pixelSize: 10
                color: "#66ffffff"
            }

            Slider {
                id: seekSlider
                Layout.fillWidth: true
                from:  0
                to:    AppModel.mediaDuration > 0 ? AppModel.mediaDuration : 1
                value: AppModel.mediaPosition
                live:  false
                onMoved: AppModel.mediaSeek(Math.round(value))
            }

            Label {
                text: formatTime(AppModel.mediaDuration)
                font.pixelSize: 10
                color: "#66ffffff"
            }
        }

        // ── Transport ─────────────────────────────────────────────────────
        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 16

            RoundButton {
                text: "⏮"
                font.pixelSize: 16
                implicitWidth: 40; implicitHeight: 40
                onClicked: AppModel.mediaPrev()
                ToolTip.visible: hovered; ToolTip.text: "Previous"
            }

            RoundButton {
                text: AppModel.isPlaying ? "⏸" : "▶"
                font.pixelSize: 18
                implicitWidth: 48; implicitHeight: 48
                Material.background: Material.accent
                highlighted: true
                onClicked: AppModel.isPlaying ? AppModel.mediaPause() : AppModel.mediaPlay()
            }

            RoundButton {
                text: "⏭"
                font.pixelSize: 16
                implicitWidth: 40; implicitHeight: 40
                onClicked: AppModel.mediaNext()
                ToolTip.visible: hovered; ToolTip.text: "Next"
            }
        }
    }
}

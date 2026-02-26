import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// ── Media Page ────────────────────────────────────────────────────────────────
// Shows current media session: album art, title, artist, transport controls,
// and a seek slider.  All data comes from AppModel (GSMTCS in Stage 1).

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
            text: "Now Playing"
            font.pixelSize: 22
            font.weight: Font.Medium
            color: Material.accent
            Layout.alignment: Qt.AlignHCenter
        }

        // ── Album art ─────────────────────────────────────────────────────────
        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            width: 140
            height: 140
            radius: 8
            color: "#33ffffff"

            Image {
                id: albumArt
                anchors.fill: parent
                anchors.margins: 2
                source: AppModel.mediaAlbumArt
                fillMode: Image.PreserveAspectCrop
                layer.enabled: true
                layer.effect: null  // Stage 2: add rounded-corner shader
            }

            // Fallback icon when no art is available
            Label {
                anchors.centerIn: parent
                text: "♪"
                font.pixelSize: 56
                color: "#88ffffff"
                visible: albumArt.status !== Image.Ready
            }
        }

        // ── Track info ─────────────────────────────────────────────────────────
        Label {
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: true
            text: AppModel.mediaTitle.length > 0 ? AppModel.mediaTitle : "No media playing"
            font.pixelSize: 18
            font.weight: Font.Medium
            color: "white"
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
        }

        Label {
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: true
            text: AppModel.mediaArtist
            font.pixelSize: 14
            color: "#aaffffff"
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
        }

        // ── Seek slider ────────────────────────────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Label {
                text: formatTime(AppModel.mediaPosition)
                font.pixelSize: 11
                color: "#88ffffff"
            }

            Slider {
                id: seekSlider
                Layout.fillWidth: true
                from: 0
                to: AppModel.mediaDuration > 0 ? AppModel.mediaDuration : 1
                value: AppModel.mediaPosition
                live: false
                onMoved: AppModel.mediaSeek(Math.round(value))
            }

            Label {
                text: formatTime(AppModel.mediaDuration)
                font.pixelSize: 11
                color: "#88ffffff"
            }
        }

        // ── Transport controls ─────────────────────────────────────────────────
        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 24

            RoundButton {
                icon.source: ""
                text: "⏮"
                font.pixelSize: 22
                implicitWidth: 56
                implicitHeight: 56
                onClicked: AppModel.mediaPrev()
            }

            RoundButton {
                text: AppModel.isPlaying ? "⏸" : "▶"
                font.pixelSize: 24
                implicitWidth: 64
                implicitHeight: 64
                Material.background: Material.accent
                highlighted: true
                onClicked: AppModel.isPlaying ? AppModel.mediaPause() : AppModel.mediaPlay()
            }

            RoundButton {
                text: "⏭"
                font.pixelSize: 22
                implicitWidth: 56
                implicitHeight: 56
                onClicked: AppModel.mediaNext()
            }
        }

        Item { Layout.fillHeight: true }
    }

    // Helper: format ms → m:ss
    function formatTime(ms) {
        if (ms <= 0) return "0:00";
        var totalSec = Math.floor(ms / 1000);
        var min = Math.floor(totalSec / 60);
        var sec = totalSec % 60;
        return min + ":" + (sec < 10 ? "0" : "") + sec;
    }
}

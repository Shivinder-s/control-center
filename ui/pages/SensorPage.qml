import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// ── Sensor Page ───────────────────────────────────────────────────────────────
// Displays live CPU / GPU / RAM metrics from AppModel.
// Stage 1 will replace the placeholder ProgressBars with circular arc gauges.

Item {
    id: root
    width: SwipeView.view ? SwipeView.view.width  : 480
    height: SwipeView.view ? SwipeView.view.height : 320

    // ── Layout ────────────────────────────────────────────────────────────────
    ColumnLayout {
        anchors {
            fill: parent
            margins: 24
        }
        spacing: 16

        // Title
        Label {
            text: "System Stats"
            font.pixelSize: 22
            font.weight: Font.Medium
            color: Material.accent
            Layout.alignment: Qt.AlignHCenter
        }

        // ── CPU ───────────────────────────────────────────────────────────────
        GroupBox {
            title: "CPU"
            Layout.fillWidth: true
            Material.foreground: Material.accent

            ColumnLayout {
                anchors.fill: parent
                spacing: 8

                RowLayout {
                    Label { text: "Load"; Layout.fillWidth: true }
                    Label {
                        text: AppModel.cpuLoad.toFixed(1) + " %"
                        color: Material.accent
                    }
                }
                ProgressBar {
                    Layout.fillWidth: true
                    value: AppModel.cpuLoad / 100.0
                    Behavior on value { NumberAnimation { duration: 400; easing.type: Easing.OutCubic } }
                }

                RowLayout {
                    Label { text: "Temp"; Layout.fillWidth: true }
                    Label {
                        text: AppModel.cpuTemp > 0
                              ? AppModel.cpuTemp.toFixed(1) + " °C"
                              : "— °C"
                        color: AppModel.cpuTemp > 85 ? "orangered" : Material.accent
                    }
                }
                ProgressBar {
                    Layout.fillWidth: true
                    value: AppModel.cpuTemp / 100.0
                    Behavior on value { NumberAnimation { duration: 400; easing.type: Easing.OutCubic } }
                }
            }
        }

        // ── GPU ───────────────────────────────────────────────────────────────
        GroupBox {
            title: "GPU"
            Layout.fillWidth: true
            Material.foreground: Material.Primary

            ColumnLayout {
                anchors.fill: parent
                spacing: 8

                RowLayout {
                    Label { text: "Load"; Layout.fillWidth: true }
                    Label {
                        text: AppModel.gpuLoad > 0
                              ? AppModel.gpuLoad.toFixed(1) + " %"
                              : "— %"
                        color: Material.Primary
                    }
                }
                ProgressBar {
                    Layout.fillWidth: true
                    value: AppModel.gpuLoad / 100.0
                    Behavior on value { NumberAnimation { duration: 400; easing.type: Easing.OutCubic } }
                }

                RowLayout {
                    Label { text: "Temp"; Layout.fillWidth: true }
                    Label {
                        text: AppModel.gpuTemp > 0
                              ? AppModel.gpuTemp.toFixed(1) + " °C"
                              : "— °C"
                        color: AppModel.gpuTemp > 85 ? "orangered" : Material.Primary
                    }
                }
                ProgressBar {
                    Layout.fillWidth: true
                    value: AppModel.gpuTemp / 100.0
                    Behavior on value { NumberAnimation { duration: 400; easing.type: Easing.OutCubic } }
                }
            }
        }

        // ── RAM ───────────────────────────────────────────────────────────────
        GroupBox {
            title: "Memory"
            Layout.fillWidth: true

            ColumnLayout {
                anchors.fill: parent
                spacing: 8

                RowLayout {
                    Label { text: "Used"; Layout.fillWidth: true }
                    Label {
                        text: AppModel.ramUsedGb.toFixed(1) + " / "
                              + AppModel.ramTotalGb.toFixed(1) + " GB"
                        color: "white"
                    }
                }
                ProgressBar {
                    Layout.fillWidth: true
                    value: AppModel.ramTotalGb > 0
                           ? AppModel.ramUsedGb / AppModel.ramTotalGb
                           : 0
                    Behavior on value { NumberAnimation { duration: 400; easing.type: Easing.OutCubic } }
                }
            }
        }

        // Spacer
        Item { Layout.fillHeight: true }

        // Status note
        Label {
            Layout.alignment: Qt.AlignHCenter
            text: AppModel.cpuTemp === 0
                  ? "⚠ Temps unavailable — start LibreHardwareMonitor service for full data"
                  : ""
            color: "orange"
            font.pixelSize: 11
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            Layout.fillWidth: true
        }
    }
}

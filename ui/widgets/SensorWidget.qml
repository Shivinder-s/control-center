import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// ── SensorWidget ──────────────────────────────────────────────────────────
// Compact CPU / GPU / RAM live gauges. Designed to sit inside a WidgetCard.

Item {
    id: root

    // ── Layout ────────────────────────────────────────────────────────────
    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        // ── CPU ───────────────────────────────────────────────────────────
        RowLayout {
            spacing: 8
            Layout.fillWidth: true

            Label {
                text: "CPU"
                font.pixelSize: 11
                color: "#88ffffff"
                Layout.preferredWidth: 36
            }

            ProgressBar {
                id: cpuBar
                Layout.fillWidth: true
                value: AppModel.cpuLoad / 100.0
                Behavior on value { NumberAnimation { duration: 400; easing.type: Easing.OutCubic } }
            }

            Label {
                text: AppModel.cpuLoad.toFixed(0) + "%"
                font.pixelSize: 11
                color: Material.accent
                Layout.preferredWidth: 36
                horizontalAlignment: Text.AlignRight
            }

            Label {
                text: AppModel.cpuTemp > 0 ? AppModel.cpuTemp.toFixed(0) + "°" : "—"
                font.pixelSize: 11
                color: AppModel.cpuTemp > 85 ? "orangered" : "#88ffffff"
                Layout.preferredWidth: 30
                horizontalAlignment: Text.AlignRight
            }
        }

        // ── GPU ───────────────────────────────────────────────────────────
        RowLayout {
            spacing: 8
            Layout.fillWidth: true

            Label {
                text: "GPU"
                font.pixelSize: 11
                color: "#88ffffff"
                Layout.preferredWidth: 36
            }

            ProgressBar {
                Layout.fillWidth: true
                value: AppModel.gpuLoad / 100.0
                Behavior on value { NumberAnimation { duration: 400; easing.type: Easing.OutCubic } }
            }

            Label {
                text: AppModel.gpuLoad > 0 ? AppModel.gpuLoad.toFixed(0) + "%" : "—"
                font.pixelSize: 11
                color: Material.accent
                Layout.preferredWidth: 36
                horizontalAlignment: Text.AlignRight
            }

            Label {
                text: AppModel.gpuTemp > 0 ? AppModel.gpuTemp.toFixed(0) + "°" : "—"
                font.pixelSize: 11
                color: AppModel.gpuTemp > 85 ? "orangered" : "#88ffffff"
                Layout.preferredWidth: 30
                horizontalAlignment: Text.AlignRight
            }
        }

        // ── RAM ───────────────────────────────────────────────────────────
        RowLayout {
            spacing: 8
            Layout.fillWidth: true

            Label {
                text: "RAM"
                font.pixelSize: 11
                color: "#88ffffff"
                Layout.preferredWidth: 36
            }

            ProgressBar {
                Layout.fillWidth: true
                value: AppModel.ramTotalGb > 0 ? AppModel.ramUsedGb / AppModel.ramTotalGb : 0
                Behavior on value { NumberAnimation { duration: 400; easing.type: Easing.OutCubic } }
            }

            Label {
                text: AppModel.ramUsedGb.toFixed(1) + "G"
                font.pixelSize: 11
                color: Material.accent
                Layout.preferredWidth: 36
                horizontalAlignment: Text.AlignRight
            }

            Label {
                text: AppModel.ramTotalGb.toFixed(0) + "G"
                font.pixelSize: 11
                color: "#88ffffff"
                Layout.preferredWidth: 30
                horizontalAlignment: Text.AlignRight
            }
        }

        // ── Temp warning ──────────────────────────────────────────────────
        Label {
            Layout.fillWidth: true
            visible: AppModel.cpuTemp === 0
            text: "⚠ Start LibreHardwareMonitor for temps"
            color: "orange"
            font.pixelSize: 10
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }

        Item { Layout.fillHeight: true }
    }
}

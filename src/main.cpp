#define NOMINMAX
#define WIN32_LEAN_AND_MEAN

#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>
#include <QTimer>
#include <QIcon>
#include <QQuickWindow>

#include "backend/AppModel.h"
#include "backend/SensorPoller.h"
#include "backend/MediaController.h"
#include "backend/VolumeController.h"
#include "plugins/PluginManager.h"

// ============================================================================
// main
// ============================================================================
int main(int argc, char *argv[])
{
    // Keep the process alive when the window is hidden to tray
    QApplication::setQuitOnLastWindowClosed(false);

    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);

    QApplication app(argc, argv);
    app.setApplicationName("ControlCenter");
    app.setApplicationVersion("0.1.0");
    app.setOrganizationName("ControlCenter");
    app.setWindowIcon(QIcon(":/com/controlcenter/app/ui/icons/tray.svg"));

    // ── Backend ───────────────────────────────────────────────────────────────
    AppModel         appModel;
    SensorPoller     sensorPoller;
    MediaController  mediaController;
    VolumeController volumeController;
    PluginManager    pluginManager;

    QObject::connect(&sensorPoller,     &SensorPoller::sensorDataUpdated,
                     &appModel,         &AppModel::onSensorData,    Qt::QueuedConnection);
    QObject::connect(&mediaController,  &MediaController::mediaInfoUpdated,
                     &appModel,         &AppModel::onMediaInfo,     Qt::QueuedConnection);
    QObject::connect(&volumeController, &VolumeController::volumeChanged,
                     &appModel,         &AppModel::onVolumeChanged, Qt::QueuedConnection);

    QObject::connect(&appModel, &AppModel::requestMediaPlay,        &mediaController,  &MediaController::onPlay,              Qt::QueuedConnection);
    QObject::connect(&appModel, &AppModel::requestMediaPause,       &mediaController,  &MediaController::onPause,             Qt::QueuedConnection);
    QObject::connect(&appModel, &AppModel::requestMediaNext,        &mediaController,  &MediaController::onNext,              Qt::QueuedConnection);
    QObject::connect(&appModel, &AppModel::requestMediaPrev,        &mediaController,  &MediaController::onPrev,              Qt::QueuedConnection);
    QObject::connect(&appModel, &AppModel::requestMediaSeek,        &mediaController,  &MediaController::onSeek,              Qt::QueuedConnection);
    QObject::connect(&appModel, &AppModel::requestSetMasterVolume,  &volumeController, &VolumeController::onSetMasterVolume,  Qt::QueuedConnection);
    QObject::connect(&appModel, &AppModel::requestToggleMasterMute, &volumeController, &VolumeController::onToggleMasterMute, Qt::QueuedConnection);

    sensorPoller.start();
    mediaController.start();
    volumeController.start();

    // ── QML Engine ────────────────────────────────────────────────────────────
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("AppModel", &appModel);

    const QUrl mainUrl(u"qrc:/com/controlcenter/app/ui/main.qml"_qs);
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreated, &app,
        [mainUrl](QObject *obj, const QUrl &objUrl) {
            if (!obj && objUrl == mainUrl) {
                qCritical("ControlCenter: failed to load ui/main.qml");
                QCoreApplication::exit(1);
            }
        }, Qt::QueuedConnection);

    engine.load(mainUrl);

    // ── Window handle ─────────────────────────────────────────────────────────
    QQuickWindow *win = nullptr;
    const auto roots = engine.rootObjects();
    if (!roots.isEmpty())
        win = qobject_cast<QQuickWindow *>(roots.first());

    // ── System tray ───────────────────────────────────────────────────────────
    QSystemTrayIcon trayIcon(QIcon(":/com/controlcenter/app/ui/icons/tray.svg"), &app);
    trayIcon.setToolTip("Control Center");

    QMenu trayMenu;

    QAction *actionShow = trayMenu.addAction("Show / Hide");
    QObject::connect(actionShow, &QAction::triggered, [win]() {
        if (!win) return;
        if (win->isVisible())
            win->hide();
        else {
            win->show();
            win->raise();
            win->requestActivate();
        }
    });

    trayMenu.addSeparator();

    QAction *actionQuit = trayMenu.addAction("Quit");
    QObject::connect(actionQuit, &QAction::triggered, &app, &QApplication::quit);

    trayIcon.setContextMenu(&trayMenu);
    trayIcon.show();

    // Single-click tray → toggle window visibility
    QObject::connect(&trayIcon, &QSystemTrayIcon::activated,
                     [win](QSystemTrayIcon::ActivationReason reason) {
        if (!win) return;
        if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
            if (win->isVisible())
                win->hide();
            else {
                win->show();
                win->raise();
                win->requestActivate();
            }
        }
    });

    // First-run balloon
    QTimer::singleShot(1500, [&trayIcon]() {
        trayIcon.showMessage(
            "Control Center",
            "Running in the system tray. Click the icon to show or hide the panel.",
            QSystemTrayIcon::Information, 5000);
    });

    return app.exec();
}

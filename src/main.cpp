#define NOMINMAX
#define WIN32_LEAN_AND_MEAN

#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>
#include <QScreen>
#include <QTimer>
#include <QIcon>
#include <QGuiApplication>
#include <QQuickWindow>
#include <QMessageBox>
#include <QSettings>

#include "backend/AppModel.h"
#include "backend/SensorPoller.h"
#include "backend/MediaController.h"
#include "backend/VolumeController.h"
#include "plugins/PluginManager.h"

// ---------------------------------------------------------------------------
// Screen helpers
// ---------------------------------------------------------------------------

static QScreen *chooseTouchScreen()
{
    const QList<QScreen *> screens = QGuiApplication::screens();
    // Prefer the screen index saved in settings
    QSettings settings("ControlCenter", "ControlCenter");
    const int savedIdx = settings.value("display/touchScreenIndex", 1).toInt();

    if (savedIdx > 0 && savedIdx < screens.size())
        return screens.at(savedIdx);

    // Fall back to any non-primary screen
    for (QScreen *s : screens) {
        if (s != QGuiApplication::primaryScreen())
            return s;
    }

    // Last resort: primary screen (useful during development)
    return QGuiApplication::primaryScreen();
}

// ---------------------------------------------------------------------------
// Entry point
// ---------------------------------------------------------------------------

int main(int argc, char *argv[])
{
    // Enable high-DPI scaling (Qt6 default, but explicit for clarity)
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);

    QApplication app(argc, argv);
    app.setApplicationName("ControlCenter");
    app.setApplicationVersion("0.1.0");
    app.setOrganizationName("ControlCenter");
    app.setWindowIcon(QIcon(":/com/controlcenter/app/ui/icons/tray.svg"));

    // ── Backend ──────────────────────────────────────────────────────────────
    AppModel      appModel;
    SensorPoller  sensorPoller;
    MediaController mediaController;
    VolumeController volumeController;
    PluginManager pluginManager;

    // Wire pollers → AppModel (queued across threads)
    QObject::connect(&sensorPoller, &SensorPoller::sensorDataUpdated,
                     &appModel,     &AppModel::onSensorData,
                     Qt::QueuedConnection);

    QObject::connect(&mediaController, &MediaController::mediaInfoUpdated,
                     &appModel,        &AppModel::onMediaInfo,
                     Qt::QueuedConnection);

    QObject::connect(&volumeController, &VolumeController::volumeChanged,
                     &appModel,         &AppModel::onVolumeChanged,
                     Qt::QueuedConnection);

    // Wire AppModel command signals → controller command slots (QueuedConnection
    // so commands are posted to and executed on the respective worker threads)
    QObject::connect(&appModel, &AppModel::requestMediaPlay,
                     &mediaController, &MediaController::onPlay,
                     Qt::QueuedConnection);
    QObject::connect(&appModel, &AppModel::requestMediaPause,
                     &mediaController, &MediaController::onPause,
                     Qt::QueuedConnection);
    QObject::connect(&appModel, &AppModel::requestMediaNext,
                     &mediaController, &MediaController::onNext,
                     Qt::QueuedConnection);
    QObject::connect(&appModel, &AppModel::requestMediaPrev,
                     &mediaController, &MediaController::onPrev,
                     Qt::QueuedConnection);
    QObject::connect(&appModel, &AppModel::requestMediaSeek,
                     &mediaController, &MediaController::onSeek,
                     Qt::QueuedConnection);

    QObject::connect(&appModel, &AppModel::requestSetMasterVolume,
                     &volumeController, &VolumeController::onSetMasterVolume,
                     Qt::QueuedConnection);
    QObject::connect(&appModel, &AppModel::requestToggleMasterMute,
                     &volumeController, &VolumeController::onToggleMasterMute,
                     Qt::QueuedConnection);

    // Start background threads
    sensorPoller.start();
    mediaController.start();
    volumeController.start();

    // ── QML Engine ───────────────────────────────────────────────────────────
    QQmlApplicationEngine engine;

    // Expose AppModel as a context property (Stage 1 will migrate to QML_SINGLETON)
    engine.rootContext()->setContextProperty("AppModel", &appModel);

    const QUrl mainUrl(u"qrc:/com/controlcenter/app/ui/main.qml"_qs);
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreated,
        &app,
        [mainUrl](QObject *obj, const QUrl &objUrl) {
            if (!obj && objUrl == mainUrl) {
                qCritical("Failed to create QML root object — check ui/main.qml");
                QCoreApplication::exit(1);
            }
        },
        Qt::QueuedConnection);

    engine.load(mainUrl);

    // ── Position kiosk window on touch display ────────────────────────────────
    QScreen *touchScreen = chooseTouchScreen();
    const auto roots = engine.rootObjects();
    if (!roots.isEmpty()) {
        if (auto *win = qobject_cast<QQuickWindow *>(roots.first())) {
            win->setScreen(touchScreen);
            win->setGeometry(touchScreen->geometry());
            win->showFullScreen();
        }
    }

    // ── Handle display hot-plug ───────────────────────────────────────────────
    QObject::connect(
        &app, &QGuiApplication::screenAdded,
        [&engine](QScreen *screen) {
            Q_UNUSED(screen)
            // Re-evaluate which screen to use when a new display is connected
            QTimer::singleShot(500, [&engine]() {
                QScreen *ts = chooseTouchScreen();
                const auto roots = engine.rootObjects();
                if (roots.isEmpty()) return;
                if (auto *win = qobject_cast<QQuickWindow *>(roots.first())) {
                    win->setScreen(ts);
                    win->setGeometry(ts->geometry());
                    win->showFullScreen();
                }
            });
        });

    // ── System tray icon ─────────────────────────────────────────────────────
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        qWarning("System tray not available on this platform");
    }

    QSystemTrayIcon trayIcon(QIcon(":/com/controlcenter/app/ui/icons/tray.svg"), &app);
    trayIcon.setToolTip("Control Center");

    QMenu trayMenu;

    QAction *actionShowConfig = trayMenu.addAction("Show Config");
    QObject::connect(actionShowConfig, &QAction::triggered, [&engine]() {
        // TODO Stage 2: open settings window on primary screen
        const auto roots = engine.rootObjects();
        if (!roots.isEmpty()) {
            if (auto *win = qobject_cast<QQuickWindow *>(roots.first()))
                win->raise();
        }
    });

    trayMenu.addSeparator();

    QAction *actionQuit = trayMenu.addAction("Quit");
    QObject::connect(actionQuit, &QAction::triggered, &app, &QApplication::quit);

    trayIcon.setContextMenu(&trayMenu);
    trayIcon.show();

    // Double-click tray icon → bring window to front
    QObject::connect(&trayIcon, &QSystemTrayIcon::activated,
                     [&engine](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::DoubleClick) {
            const auto roots = engine.rootObjects();
            if (!roots.isEmpty()) {
                if (auto *win = qobject_cast<QQuickWindow *>(roots.first()))
                    win->raise();
            }
        }
    });

    return app.exec();
}

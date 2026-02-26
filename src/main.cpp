#define NOMINMAX
#define WIN32_LEAN_AND_MEAN

#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>
#include <QActionGroup>
#include <QScreen>
#include <QTimer>
#include <QIcon>
#include <QGuiApplication>
#include <QQuickWindow>
#include <QSettings>

#include "backend/AppModel.h"
#include "backend/SensorPoller.h"
#include "backend/MediaController.h"
#include "backend/VolumeController.h"
#include "plugins/PluginManager.h"

// ============================================================================
// Screen management helpers
// ============================================================================

// Look up a saved screen by name; return it if still connected, else nullptr.
static QScreen *savedScreen()
{
    QSettings s("ControlCenter", "ControlCenter");
    const QString name = s.value("display/touchScreenName").toString();
    if (name.isEmpty()) return nullptr;
    for (QScreen *sc : QGuiApplication::screens())
        if (sc->name() == name) return sc;
    return nullptr;
}

static void saveScreen(QScreen *sc)
{
    QSettings s("ControlCenter", "ControlCenter");
    s.setValue("display/touchScreenName", sc ? sc->name() : QString());
}

// Move the kiosk window to the given screen, fullscreen, frameless.
static void moveWindowToScreen(QQuickWindow *win, QScreen *sc)
{
    if (!win || !sc) return;
    win->setScreen(sc);
    win->setGeometry(sc->geometry());
    // setFlags loses fullscreen — reapply
    win->setFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    win->showFullScreen();
    win->raise();
}

// Populate / rebuild the "Select Display" submenu.
static void rebuildDisplayMenu(QMenu *displayMenu,
                               QActionGroup *displayGroup,
                               QQuickWindow *win)
{
    // Clear old actions
    displayMenu->clear();
    for (QAction *a : displayGroup->actions()) {
        displayGroup->removeAction(a);
        delete a;
    }

    const QScreen *current = win ? win->screen() : nullptr;
    const QList<QScreen *> screens = QGuiApplication::screens();

    for (int i = 0; i < screens.size(); ++i) {
        QScreen *sc = screens.at(i);

        QString label = QString("%1  \u2014  %2   (%3\xd7%4)")
            .arg(i + 1)
            .arg(sc->name())
            .arg(sc->geometry().width())
            .arg(sc->geometry().height());
        if (sc == QGuiApplication::primaryScreen())
            label += "   [primary]";

        QAction *act = displayMenu->addAction(label);
        act->setCheckable(true);
        act->setChecked(sc == current);
        displayGroup->addAction(act);

        QObject::connect(act, &QAction::triggered, [sc, win]() {
            saveScreen(sc);
            moveWindowToScreen(win, sc);
        });
    }

    if (screens.isEmpty())
        displayMenu->addAction("(No displays detected)")->setEnabled(false);
}

// ============================================================================
// main
// ============================================================================
int main(int argc, char *argv[])
{
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);

    QApplication app(argc, argv);
    app.setApplicationName("ControlCenter");
    app.setApplicationVersion("0.1.0");
    app.setOrganizationName("ControlCenter");
    app.setWindowIcon(QIcon(":/com/controlcenter/app/ui/icons/tray.svg"));

    // ── Backend ──────────────────────────────────────────────────────────────
    AppModel         appModel;
    SensorPoller     sensorPoller;
    MediaController  mediaController;
    VolumeController volumeController;
    PluginManager    pluginManager;

    // Sensor/media/volume data → AppModel
    QObject::connect(&sensorPoller,     &SensorPoller::sensorDataUpdated,
                     &appModel,         &AppModel::onSensorData,    Qt::QueuedConnection);
    QObject::connect(&mediaController,  &MediaController::mediaInfoUpdated,
                     &appModel,         &AppModel::onMediaInfo,     Qt::QueuedConnection);
    QObject::connect(&volumeController, &VolumeController::volumeChanged,
                     &appModel,         &AppModel::onVolumeChanged, Qt::QueuedConnection);

    // AppModel commands → controllers (cross-thread, QueuedConnection)
    QObject::connect(&appModel, &AppModel::requestMediaPlay,         &mediaController,  &MediaController::onPlay,           Qt::QueuedConnection);
    QObject::connect(&appModel, &AppModel::requestMediaPause,        &mediaController,  &MediaController::onPause,          Qt::QueuedConnection);
    QObject::connect(&appModel, &AppModel::requestMediaNext,         &mediaController,  &MediaController::onNext,           Qt::QueuedConnection);
    QObject::connect(&appModel, &AppModel::requestMediaPrev,         &mediaController,  &MediaController::onPrev,           Qt::QueuedConnection);
    QObject::connect(&appModel, &AppModel::requestMediaSeek,         &mediaController,  &MediaController::onSeek,           Qt::QueuedConnection);
    QObject::connect(&appModel, &AppModel::requestSetMasterVolume,   &volumeController, &VolumeController::onSetMasterVolume,  Qt::QueuedConnection);
    QObject::connect(&appModel, &AppModel::requestToggleMasterMute,  &volumeController, &VolumeController::onToggleMasterMute, Qt::QueuedConnection);

    sensorPoller.start();
    mediaController.start();
    volumeController.start();

    // ── QML Engine ───────────────────────────────────────────────────────────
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

    // ── Get kiosk window handle ───────────────────────────────────────────────
    QQuickWindow *win = nullptr;
    {
        const auto roots = engine.rootObjects();
        if (!roots.isEmpty())
            win = qobject_cast<QQuickWindow *>(roots.first());
    }

    // ── Initial screen placement ──────────────────────────────────────────────
    // Use the saved screen if it is still connected; otherwise fall back to
    // the primary screen. The user selects the real touch display from the
    // tray "Select Display" submenu — no guessing needed.
    {
        QScreen *target = savedScreen();
        if (!target) {
            target = QGuiApplication::primaryScreen();
            qInfo("ControlCenter: no display preference saved; showing on primary screen.");
            qInfo("ControlCenter: right-click the tray icon > Select Display to choose your touch screen.");
        }
        moveWindowToScreen(win, target);
    }

    // ── System tray ───────────────────────────────────────────────────────────
    QSystemTrayIcon trayIcon(QIcon(":/com/controlcenter/app/ui/icons/tray.svg"), &app);
    trayIcon.setToolTip("Control Center");

    QMenu        trayMenu;
    QMenu       *displayMenu   = trayMenu.addMenu("Select Display");
    QActionGroup *displayGroup = new QActionGroup(&trayMenu);
    displayGroup->setExclusive(true);
    rebuildDisplayMenu(displayMenu, displayGroup, win);

    trayMenu.addSeparator();

    QAction *actionPrimary = trayMenu.addAction("Move to Primary Screen");
    QObject::connect(actionPrimary, &QAction::triggered, [win]() {
        QScreen *primary = QGuiApplication::primaryScreen();
        saveScreen(primary);
        moveWindowToScreen(win, primary);
    });

    trayMenu.addSeparator();

    QAction *actionQuit = trayMenu.addAction("Quit");
    QObject::connect(actionQuit, &QAction::triggered, &app, &QApplication::quit);

    trayIcon.setContextMenu(&trayMenu);
    trayIcon.show();

    // First-run balloon to guide the user
    {
        QSettings s("ControlCenter", "ControlCenter");
        if (!s.contains("display/touchScreenName")) {
            QTimer::singleShot(1500, [&trayIcon]() {
                trayIcon.showMessage(
                    "Control Center",
                    "Right-click the tray icon and choose Select Display to pick your touch screen.",
                    QSystemTrayIcon::Information, 7000);
            });
        }
    }

    // Double-click tray → raise window
    QObject::connect(&trayIcon, &QSystemTrayIcon::activated,
                     [win](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::DoubleClick && win)
            win->raise();
    });

    // ── Hot-plug: display added ───────────────────────────────────────────────
    QObject::connect(&app, &QGuiApplication::screenAdded,
                     [displayMenu, displayGroup, win](QScreen *) {
        QTimer::singleShot(600, [displayMenu, displayGroup, win]() {
            rebuildDisplayMenu(displayMenu, displayGroup, win);
        });
    });

    // ── Hot-plug: display removed ─────────────────────────────────────────────
    QObject::connect(&app, &QGuiApplication::screenRemoved,
                     [displayMenu, displayGroup, win](QScreen *) {
        QTimer::singleShot(600, [displayMenu, displayGroup, win]() {
            rebuildDisplayMenu(displayMenu, displayGroup, win);
            // If our kiosk screen was unplugged, fall back to primary
            if (win && !QGuiApplication::screens().contains(win->screen())) {
                qWarning("ControlCenter: touch display disconnected — moved to primary screen.");
                saveScreen(nullptr);
                moveWindowToScreen(win, QGuiApplication::primaryScreen());
            }
        });
    });

    return app.exec();
}

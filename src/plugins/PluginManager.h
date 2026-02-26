#pragma once

#include <QObject>
#include <QList>
#include <QString>

class IPlugin;
class QQmlEngine;
class QPluginLoader;

// ---------------------------------------------------------------------------
// PluginManager
//
// Scans the "plugins/" subdirectory relative to the application executable,
// loads every .dll that implements IPlugin, calls initialize(), and tracks
// them for shutdown.
// ---------------------------------------------------------------------------
class PluginManager : public QObject
{
    Q_OBJECT

public:
    explicit PluginManager(QObject *parent = nullptr);
    ~PluginManager() override;

    // Scan pluginDir (default: exe_dir/plugins), load and initialise all plugins.
    void loadPlugins(QQmlEngine *engine, const QString &pluginDir = {});

    // Shutdown and unload all plugins.
    void unloadAll();

    QList<IPlugin *> plugins() const { return m_plugins; }

signals:
    void pluginLoaded(const QString &name);
    void pluginError(const QString &path, const QString &error);

private:
    QList<IPlugin *>       m_plugins;
    QList<QPluginLoader *> m_loaders;
};

#include "PluginManager.h"
#include "IPlugin.h"

#include <QPluginLoader>
#include <QDir>
#include <QCoreApplication>
#include <QQmlEngine>
#include <QDebug>

PluginManager::PluginManager(QObject *parent)
    : QObject(parent)
{}

PluginManager::~PluginManager()
{
    unloadAll();
}

void PluginManager::loadPlugins(QQmlEngine *engine, const QString &pluginDir)
{
    QString dir = pluginDir;
    if (dir.isEmpty())
        dir = QCoreApplication::applicationDirPath() + "/plugins";

    QDir d(dir);
    if (!d.exists()) {
        qDebug("PluginManager: plugin directory does not exist: %s", qPrintable(dir));
        return;
    }

    const QStringList entries = d.entryList({"*.dll"}, QDir::Files);
    for (const QString &entry : entries) {
        const QString path = d.absoluteFilePath(entry);
        auto *loader = new QPluginLoader(path, this);

        QObject *obj = loader->instance();
        if (!obj) {
            qWarning("PluginManager: failed to load %s — %s",
                     qPrintable(path), qPrintable(loader->errorString()));
            emit pluginError(path, loader->errorString());
            delete loader;
            continue;
        }

        auto *plugin = qobject_cast<IPlugin *>(obj);
        if (!plugin) {
            qWarning("PluginManager: %s does not implement IPlugin", qPrintable(path));
            loader->unload();
            delete loader;
            continue;
        }

        plugin->initialize(engine);
        m_plugins.append(plugin);
        m_loaders.append(loader);
        emit pluginLoaded(plugin->name());
        qDebug("PluginManager: loaded plugin '%s'", qPrintable(plugin->name()));
    }
}

void PluginManager::unloadAll()
{
    for (IPlugin *p : m_plugins)
        p->shutdown();
    m_plugins.clear();

    for (QPluginLoader *l : m_loaders) {
        l->unload();
        delete l;
    }
    m_loaders.clear();
}

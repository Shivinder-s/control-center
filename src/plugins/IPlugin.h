#pragma once

#include <QtPlugin>
#include <QString>

QT_BEGIN_NAMESPACE
class QQmlEngine;
class QQmlComponent;
QT_END_NAMESPACE

// ---------------------------------------------------------------------------
// IPlugin — interface every Control Center plugin must implement
//
// Plugins are QPluginLoader-loadable .dll files.  Each plugin declares
// Q_INTERFACES(IPlugin) and Q_PLUGIN_METADATA(IID IPlugin_iid).
//
// Lifecycle (called by PluginManager on the main thread):
//   initialize() → [plugin is active] → shutdown()
// ---------------------------------------------------------------------------
#define IPlugin_iid "com.controlcenter.IPlugin/1.0"

class IPlugin
{
public:
    virtual ~IPlugin() = default;

    // Called once after the plugin is loaded.
    // engine is the application's QQmlEngine — use it to add import paths,
    // register types, etc.
    virtual void initialize(QQmlEngine *engine) = 0;

    // Called before the plugin is unloaded.
    virtual void shutdown() = 0;

    // Human-readable plugin name shown in the plugin manager UI.
    virtual QString name() const = 0;

    // Optionally return a QML component that will be inserted as a new page
    // in the SwipeView.  Return nullptr if the plugin adds no top-level page.
    virtual QQmlComponent *pageComponent(QQmlEngine *engine) { Q_UNUSED(engine) return nullptr; }
};

Q_DECLARE_INTERFACE(IPlugin, IPlugin_iid)

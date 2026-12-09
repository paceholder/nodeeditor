#pragma once

#include <QtNodes/NodeDelegateModelRegistry>

#include <QtCore/QtPlugin>

/// What an application needs from a plugin. This interface belongs to the application, not to
/// QtNodes. A plugin registers its node models in the registry the application gives it.
class PluginInterface
{
public:
    virtual ~PluginInterface() = default;

    virtual void registerModels(QtNodes::NodeDelegateModelRegistry &registry) = 0;
};

Q_DECLARE_INTERFACE(PluginInterface, "QtNodes.examples.PluginInterface/1.0")

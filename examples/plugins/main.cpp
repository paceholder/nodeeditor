#include "PluginInterface.hpp"

#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/DataFlowGraphicsScene>
#include <QtNodes/GraphicsView>
#include <QtNodes/NodeDelegateModelRegistry>

#include <QtCore/QDebug>
#include <QtCore/QDir>
#include <QtCore/QPluginLoader>
#include <QtWidgets/QApplication>

using QtNodes::ConnectionId;
using QtNodes::DataFlowGraphicsScene;
using QtNodes::DataFlowGraphModel;
using QtNodes::GraphicsView;
using QtNodes::InvalidNodeId;
using QtNodes::NodeDelegateModelRegistry;
using QtNodes::NodeId;
using QtNodes::NodeRole;

/// Loads every plugin in the folder "plugins" next to the executable. The application chooses
/// the folder, the plugins to trust and what to do when a load fails. Plugin and application
/// must be built with the same compiler, Qt and QtNodes.
///
/// A loader that goes out of scope does not unload its plugin. The plugin stays in memory until
/// the application ends. To unload or reload plugins, keep their loaders and call unload(). Then
/// the registry must not hold models of the plugin any more, and QtNodes has no call to remove a
/// model from the registry.
static void loadPlugins(NodeDelegateModelRegistry &registry)
{
    QDir folder(QApplication::applicationDirPath() + "/plugins");

    for (QString const &fileName : folder.entryList(QDir::Files)) {
        QPluginLoader loader(folder.absoluteFilePath(fileName));
        auto *plugin = qobject_cast<PluginInterface *>(loader.instance());

        if (plugin) {
            plugin->registerModels(registry);
        } else {
            qWarning() << "Not loaded:" << fileName << loader.errorString();
        }
    }
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    loadPlugins(*registry);

    DataFlowGraphModel dataFlowGraphModel(registry);
    DataFlowGraphicsScene scene(dataFlowGraphModel);

    // A node from each plugin, connected. Both are also in the scene menu.
    NodeId const source = dataFlowGraphModel.addNode("NumberSource");
    NodeId const display = dataFlowGraphModel.addNode("NumberDisplay");
    if (source != InvalidNodeId && display != InvalidNodeId) {
        dataFlowGraphModel.setNodeData(display, NodeRole::Position, QPointF(250, 0));
        dataFlowGraphModel.addConnection(ConnectionId{source, 0, display, 0});
    }

    GraphicsView view(&scene);

    view.setWindowTitle("Plugins");
    view.resize(800, 500);
    view.show();

    return app.exec();
}

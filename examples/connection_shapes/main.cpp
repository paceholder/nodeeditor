#include "ShapesConnectionPainter.hpp"

#include "SimpleGraphModel.hpp"

#include <QtNodes/BasicGraphicsScene>
#include <QtNodes/GraphicsView>

#include <QtWidgets/QApplication>
#include <QtWidgets/QLabel>
#include <QtWidgets/QSplitter>
#include <QtWidgets/QVBoxLayout>

#include <memory>

using QtNodes::BasicGraphicsScene;
using QtNodes::ConnectionId;
using QtNodes::GraphicsView;
using QtNodes::NodeId;
using QtNodes::NodeRole;

namespace {

/// A view with a title above it.
QWidget *titledView(QString const &title, BasicGraphicsScene *scene)
{
    auto *box = new QWidget;
    auto *layout = new QVBoxLayout(box);
    layout->addWidget(new QLabel(title));
    layout->addWidget(new GraphicsView(scene));
    return box;
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    SimpleGraphModel model;

    NodeId const a = model.addNode();
    NodeId const b = model.addNode();
    NodeId const c = model.addNode();
    NodeId const d = model.addNode();
    model.setNodeData(a, NodeRole::Position, QPointF(0, 0));
    model.setNodeData(b, NodeRole::Position, QPointF(250, -100));
    model.setNodeData(c, NodeRole::Position, QPointF(250, 100));
    model.setNodeData(d, NodeRole::Position, QPointF(500, 0));

    // The model allows one connection per port, so the nodes form a chain.
    model.addConnection(ConnectionId{a, 0, b, 0});
    // The input is left of the output: the rectilinear route goes around.
    model.addConnection(ConnectionId{b, 0, c, 0});
    model.addConnection(ConnectionId{c, 0, d, 0});

    // Two scenes show the same model, so that each can have its own connection painter. Changes
    // in one view appear in the other. This is for comparing painters only. The usual setup is
    // one scene per model with several views: each scene has its own undo history, and an
    // embedded widget can live in one scene only.
    auto *bezierScene = new BasicGraphicsScene(model, &app);
    bezierScene->setConnectionPainter(
        std::make_unique<ShapesConnectionPainter>(ShapesConnectionPainter::Route::Bezier));

    auto *rectilinearScene = new BasicGraphicsScene(model, &app);
    rectilinearScene->setConnectionPainter(
        std::make_unique<ShapesConnectionPainter>(ShapesConnectionPainter::Route::Rectilinear));

    QSplitter window;
    window.addWidget(titledView(QStringLiteral("Bezier with arrows"), bezierScene));
    window.addWidget(titledView(QStringLiteral("Rectilinear with arrows"), rectilinearScene));
    window.setWindowTitle(QStringLiteral("Connection Shapes"));
    window.resize(1200, 600);
    window.show();

    return app.exec();
}

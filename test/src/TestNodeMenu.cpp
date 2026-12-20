#include "ApplicationSetup.hpp"
#include "TestGraphModel.hpp"
#include "UITestHelper.hpp"

#include <QtNodes/BasicGraphicsScene>
#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/DataFlowGraphicsScene>
#include <QtNodes/GraphicsView>
#include <QtNodes/NodeDelegateModel>
#include <QtNodes/NodeDelegateModelRegistry>

#include <catch2/catch_all.hpp>

#include <QAction>
#include <QContextMenuEvent>
#include <QMenu>
#include <QTimer>

#include <memory>

using QtNodes::BasicGraphicsScene;
using QtNodes::DataFlowGraphicsScene;
using QtNodes::DataFlowGraphModel;
using QtNodes::GraphicsView;
using QtNodes::InvalidNodeId;
using QtNodes::NodeData;
using QtNodes::NodeDataType;
using QtNodes::NodeDelegateModel;
using QtNodes::NodeDelegateModelRegistry;
using QtNodes::NodeId;
using QtNodes::NodeRole;

namespace {

class NodeMenuScene : public BasicGraphicsScene
{
public:
    using BasicGraphicsScene::BasicGraphicsScene;

    QMenu *createNodeMenu(NodeId const nodeId, QPointF const scenePos) override
    {
        requestedNode = nodeId;
        requestedPos = scenePos;

        if (!showMenu)
            return nullptr;

        QMenu *menu = BasicGraphicsScene::createNodeMenu(nodeId, scenePos);
        defaultActionCount = static_cast<int>(menu->actions().size());
        menu->addAction(QStringLiteral("Custom"));

        // exec() blocks. Record the open menu, then close it from its event loop.
        QObject::connect(menu, &QMenu::aboutToShow, menu, [this, menu]() {
            shownActionCount = static_cast<int>(menu->actions().size());
            QTimer::singleShot(0, menu, &QMenu::close);
        });
        return menu;
    }

    bool showMenu = true;
    NodeId requestedNode = InvalidNodeId;
    QPointF requestedPos;
    int defaultActionCount = 0;
    int shownActionCount = 0;
};

class PlainModel : public NodeDelegateModel
{
public:
    QString name() const override { return QStringLiteral("PlainModel"); }
    QString caption() const override { return name(); }

    unsigned int nPorts(PortType) const override { return 0; }
    NodeDataType dataType(PortType, PortIndex) const override { return {}; }
    void setInData(std::shared_ptr<NodeData>, PortIndex) override {}
    std::shared_ptr<NodeData> outData(PortIndex) override { return nullptr; }
    QWidget *embeddedWidget() override { return nullptr; }
};

class ActionModel : public PlainModel
{
public:
    QString name() const override { return QStringLiteral("ActionModel"); }

    QList<QAction *> contextActions() override
    {
        if (!_action) {
            _action = new QAction(QStringLiteral("Reload"), this);
            QObject::connect(_action, &QAction::triggered, this, [this]() { ++reloadCount; });
        }
        return {_action};
    }

    int reloadCount = 0;

private:
    QAction *_action = nullptr;
};

void rightClick(GraphicsView &view, QPoint pos)
{
    QContextMenuEvent event(QContextMenuEvent::Mouse, pos, view.viewport()->mapToGlobal(pos));
    QApplication::sendEvent(view.viewport(), &event);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
}

} // namespace

TEST_CASE("The scene chooses the context menu of a node", "[ui][context-menu]")
{
    auto app = applicationSetup();

    TestGraphModel model;
    NodeMenuScene scene(model);
    GraphicsView view(&scene);
    view.resize(800, 600);
    view.show();
    REQUIRE(QTest::qWaitForWindowExposed(&view));

    model.addNode(QStringLiteral("other"));
    NodeId const node = model.addNode(QStringLiteral("clicked"));
    model.setNodeData(node, NodeRole::Position, QPointF(200, 200));
    UITestHelper::waitForUI();

    // No style is loaded in tests, so the default opacity is 0 and Qt would
    // skip the node when hit-testing.
    auto *nodeItem = scene.nodeGraphicsObject(node);
    nodeItem->setOpacity(1.0);

    QPoint const pos = view.mapFromScene(nodeItem->sceneBoundingRect().center());
    REQUIRE(view.itemAt(pos) == nodeItem);

    SECTION("A right click asks for the menu of the clicked node at the clicked point")
    {
        rightClick(view, pos);

        CHECK(scene.requestedNode == node);
        CHECK(scene.requestedPos == view.mapToScene(pos));
    }

    SECTION("An action added to the default menu is shown with the default actions")
    {
        rightClick(view, pos);

        CHECK(scene.defaultActionCount > 0);
        CHECK(scene.shownActionCount == scene.defaultActionCount + 1);
    }

    SECTION("No menu is shown when the scene returns none")
    {
        scene.showMenu = false;

        // If another menu opens, close it, so that the test fails and does not hang.
        bool menuShown = false;
        QTimer guard;
        QObject::connect(&guard, &QTimer::timeout, [&menuShown]() {
            for (QWidget *widget : QApplication::topLevelWidgets()) {
                if (qobject_cast<QMenu *>(widget) && widget->isVisible()) {
                    menuShown = true;
                    widget->close();
                }
            }
        });
        guard.start(20);

        rightClick(view, pos);

        CHECK(scene.requestedNode == node);
        CHECK_FALSE(menuShown);
    }
}

TEST_CASE("The node menu shows the actions of the node", "[context-menu]")
{
    auto app = applicationSetup();

    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel<PlainModel>();
    registry->registerModel<ActionModel>();

    DataFlowGraphModel model(registry);
    DataFlowGraphicsScene scene(model);

    NodeId const plainNode = model.addNode(QStringLiteral("PlainModel"));
    NodeId const actionNode = model.addNode(QStringLiteral("ActionModel"));
    auto *delegate = model.delegateModel<ActionModel>(actionNode);
    REQUIRE(delegate != nullptr);
    QAction *action = delegate->contextActions().first();

    std::unique_ptr<QMenu> stdMenu(scene.createStdMenu(QPointF()));
    std::unique_ptr<QMenu> menu(scene.createNodeMenu(actionNode, QPointF()));
    auto const stdCount = stdMenu->actions().size();

    SECTION("The actions come after the default actions and a separator")
    {
        REQUIRE(menu->actions().size() == stdCount + 2);
        CHECK(menu->actions().at(stdCount)->isSeparator());
        CHECK(menu->actions().last() == action);
    }

    SECTION("A node without actions has the default menu")
    {
        std::unique_ptr<QMenu> plainMenu(scene.createNodeMenu(plainNode, QPointF()));
        CHECK(plainMenu->actions().size() == stdCount);
    }

    SECTION("A triggered action runs in the node")
    {
        menu->actions().last()->trigger();
        CHECK(delegate->reloadCount == 1);
    }

    SECTION("The actions stay alive when the menu is deleted")
    {
        menu.reset();
        menu.reset(scene.createNodeMenu(actionNode, QPointF()));
        CHECK(menu->actions().last() == action);
    }

    SECTION("A node action can delete its own node from the open menu")
    {
        QObject::connect(action, &QAction::triggered, &model, [&model, actionNode]() {
            model.deleteNode(actionNode);
        });

        // Choose the action in the open menu, as a user does.
        QMenu *openMenu = menu.release();
        openMenu->setAttribute(Qt::WA_DeleteOnClose);
        QTimer::singleShot(0, openMenu, [openMenu, action]() {
            openMenu->setActiveAction(action);
            QTest::keyClick(openMenu, Qt::Key_Return);
        });
        // Close the menu if the key did not, so that the test does not hang.
        QTimer::singleShot(3000, openMenu, &QWidget::close);
        openMenu->exec();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

        CHECK_FALSE(model.nodeExists(actionNode));
        CHECK(scene.nodeGraphicsObject(actionNode) == nullptr);
    }

    SECTION("The actions leave the menu when the node is deleted")
    {
        REQUIRE(menu->actions().contains(action));
        model.deleteNode(actionNode);
        CHECK(menu->actions().size() == stdCount + 1);
    }
}

TEST_CASE("A custom graph model gives node actions through the Actions role", "[context-menu]")
{
    auto app = applicationSetup();

    TestGraphModel model;
    BasicGraphicsScene scene(model);
    NodeId const node = model.addNode(QStringLiteral("node"));

    QAction action(QStringLiteral("Rename"));
    model.setNodeData(node, NodeRole::Actions, QVariant::fromValue(QList<QAction *>{&action}));

    std::unique_ptr<QMenu> menu(scene.createNodeMenu(node, QPointF()));
    CHECK(menu->actions().last() == &action);
}

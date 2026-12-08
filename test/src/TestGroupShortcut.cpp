#include "ApplicationSetup.hpp"
#include "TestGraphModel.hpp"
#include "UITestHelper.hpp"

#include <QtNodes/BasicGraphicsScene>
#include <QtNodes/GraphicsView>
#include <QtNodes/internal/NodeGraphicsObject.hpp>

#include <catch2/catch_all.hpp>

#include <QAction>
#include <QTest>

using QtNodes::BasicGraphicsScene;
using QtNodes::GraphicsView;
using QtNodes::NodeId;

namespace {

struct ShortcutFixture
{
    TestGraphModel model;
    BasicGraphicsScene scene{model};
    GraphicsView view{&scene};
    NodeId a = model.addNode("TestNode");
    NodeId b = model.addNode("TestNode");

    ShortcutFixture()
    {
        view.resize(800, 600);
        view.show();
        REQUIRE(QTest::qWaitForWindowExposed(&view));
        scene.nodeGraphicsObject(a)->setSelected(true);
        scene.nodeGraphicsObject(b)->setSelected(true);
    }
};

/// The window may not be active when the whole suite runs, and Qt then drops key events. So
/// the tests trigger the action that owns the shortcut.
QAction *groupAction(GraphicsView &view)
{
    for (QAction *action : view.actions()) {
        if (action->shortcut() == QKeySequence(Qt::CTRL | Qt::Key_G))
            return action;
    }
    return nullptr;
}

} // namespace

TEST_CASE("Ctrl+G puts the selected nodes into one group", "[node-group][ui]")
{
    auto app = applicationSetup();
    ShortcutFixture f;

    QAction *action = groupAction(f.view);
    REQUIRE(action != nullptr);
    action->trigger();
    UITestHelper::waitForUI();

    REQUIRE(f.scene.groups().size() == 1);
    CHECK(f.scene.groups().begin()->second->childNodes().size() == 2);
}

TEST_CASE("Ctrl+G does nothing when grouping is disabled", "[node-group][ui]")
{
    auto app = applicationSetup();
    ShortcutFixture f;
    f.scene.setGroupingEnabled(false);

    QAction *action = groupAction(f.view);
    REQUIRE(action != nullptr);
    action->trigger();
    UITestHelper::waitForUI();

    CHECK(f.scene.groups().empty());
}

TEST_CASE("Ctrl+G with no selected node makes no group", "[node-group][ui]")
{
    auto app = applicationSetup();
    ShortcutFixture f;
    f.scene.clearSelection();

    QAction *action = groupAction(f.view);
    REQUIRE(action != nullptr);
    action->trigger();
    UITestHelper::waitForUI();

    CHECK(f.scene.groups().empty());
}

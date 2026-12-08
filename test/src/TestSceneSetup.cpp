#include "ApplicationSetup.hpp"
#include "TestGraphModel.hpp"

#include <QtNodes/BasicGraphicsScene>
#include <QtNodes/GraphicsView>
#include <QtNodes/UndoCommands>

#include <catch2/catch_all.hpp>

#include <QAction>
#include <QUndoStack>

using QtNodes::BasicGraphicsScene;
using QtNodes::CreateCommand;
using QtNodes::GraphicsView;

namespace {

int countActionsWithShortcut(GraphicsView &view, QKeySequence::StandardKey key)
{
    int n = 0;
    for (QAction *action : view.actions()) {
        if (action->shortcuts().contains(QKeySequence(key)))
            ++n;
    }
    return n;
}

} // namespace

TEST_CASE("Clearing the scene empties the undo stack", "[undo]")
{
    auto app = applicationSetup();
    TestGraphModel model;
    BasicGraphicsScene scene(model);

    scene.undoStack().push(new CreateCommand(&scene, "TestNode", QPointF(0, 0)));
    REQUIRE(scene.undoStack().count() == 1);

    scene.clearScene();

    CHECK(scene.undoStack().count() == 0);
}

TEST_CASE("A model reset empties the undo stack", "[undo]")
{
    auto app = applicationSetup();
    TestGraphModel model;
    BasicGraphicsScene scene(model);

    scene.undoStack().push(new CreateCommand(&scene, "TestNode", QPointF(0, 0)));
    REQUIRE(scene.undoStack().count() == 1);

    Q_EMIT model.modelReset();

    CHECK(scene.undoStack().count() == 0);
}

TEST_CASE("Setting the scene of a view again keeps one Undo and one Redo action", "[view]")
{
    auto app = applicationSetup();
    TestGraphModel model;
    BasicGraphicsScene first(model);
    BasicGraphicsScene second(model);

    GraphicsView view(&first);
    view.setScene(&second);
    view.setScene(&first);

    CHECK(countActionsWithShortcut(view, QKeySequence::Undo) == 1);
    CHECK(countActionsWithShortcut(view, QKeySequence::Redo) == 1);

    // The actions belong to the stack of the current scene.
    first.undoStack().push(new CreateCommand(&first, "TestNode", QPointF(0, 0)));
    for (QAction *action : view.actions()) {
        if (action->shortcuts().contains(QKeySequence(QKeySequence::Undo)))
            CHECK(action->isEnabled());
    }

    view.setScene(nullptr);
    CHECK(countActionsWithShortcut(view, QKeySequence::Undo) == 0);
    CHECK(countActionsWithShortcut(view, QKeySequence::Redo) == 0);
}

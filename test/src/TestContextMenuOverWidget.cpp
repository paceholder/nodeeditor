#include "ApplicationSetup.hpp"
#include "UITestHelper.hpp"

#include <QtNodes/BasicGraphicsScene>
#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/DataFlowGraphicsScene>
#include <QtNodes/GraphicsView>
#include <QtNodes/NodeDelegateModel>
#include <QtNodes/NodeDelegateModelRegistry>

#include <catch2/catch_all.hpp>

#include <QContextMenuEvent>
#include <QGraphicsProxyWidget>
#include <QLineEdit>
#include <QMenu>
#include <QPointer>
#include <QTimer>

#include <memory>

using QtNodes::DataFlowGraphicsScene;
using QtNodes::DataFlowGraphModel;
using QtNodes::GraphicsView;
using QtNodes::NodeData;
using QtNodes::NodeDataType;
using QtNodes::NodeDelegateModel;
using QtNodes::NodeDelegateModelRegistry;
using QtNodes::NodeId;
using QtNodes::NodeRole;
using QtNodes::PortIndex;
using QtNodes::PortType;

namespace {

class MenuLineEditModel : public NodeDelegateModel
{
public:
    MenuLineEditModel()
        : _edit(new QLineEdit(QStringLiteral("abc")))
    {}

    ~MenuLineEditModel() override { delete _edit; }

    QString name() const override { return QStringLiteral("MenuLineEditModel"); }
    QString caption() const override { return QStringLiteral("Line"); }

    unsigned int nPorts(PortType) const override { return 0; }
    NodeDataType dataType(PortType, PortIndex) const override { return {}; }
    void setInData(std::shared_ptr<NodeData>, PortIndex) override {}
    std::shared_ptr<NodeData> outData(PortIndex) override { return nullptr; }

    QWidget *embeddedWidget() override { return _edit; }

private:
    QPointer<QLineEdit> _edit;
};

enum class PopupKind { None, LineEditMenu, NodeMenu };

// Sends a context menu event at a scene position and tells which menu opened.
PopupKind openContextMenu(GraphicsView &view, QPointF scenePos)
{
    PopupKind kind = PopupKind::None;

    QTimer::singleShot(100, [&kind]() {
        QWidget *popup = QApplication::activePopupWidget();
        if (!popup) {
            // Some platforms do not track popups. Look for a visible menu.
            for (QWidget *top : QApplication::topLevelWidgets()) {
                if (qobject_cast<QMenu *>(top) && top->isVisible()) {
                    popup = top;
                    break;
                }
            }
        }
        if (!popup)
            return;
        // The line edit owns its menu. The node menu has no parent.
        kind = qobject_cast<QLineEdit *>(popup->parent()) ? PopupKind::LineEditMenu
                                                          : PopupKind::NodeMenu;
        popup->close();
    });

    QPoint const pos = view.mapFromScene(scenePos);
    QContextMenuEvent event(QContextMenuEvent::Mouse, pos, view.viewport()->mapToGlobal(pos));
    QApplication::sendEvent(view.viewport(), &event);

    QTest::qWait(300);
    return kind;
}

} // namespace

TEST_CASE("A context menu over an embedded widget is the widget menu, not the node menu",
          "[ui][context-menu]")
{
    auto app = applicationSetup();

    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel<MenuLineEditModel>();

    DataFlowGraphModel model(registry);
    DataFlowGraphicsScene scene(model);
    GraphicsView view(&scene);
    view.resize(800, 600);
    view.show();
    REQUIRE(QTest::qWaitForWindowExposed(&view));

    NodeId const node = model.addNode(QStringLiteral("MenuLineEditModel"));
    model.setNodeData(node, NodeRole::Position, QPointF(0, 0));
    UITestHelper::waitForUI();

    // No style is loaded in tests, so the default opacity is 0 and Qt would
    // skip the node when hit-testing.
    auto *nodeItem = scene.nodeGraphicsObject(node);
    nodeItem->setOpacity(1.0);

    auto *edit = qobject_cast<QLineEdit *>(
        model.delegateModel<MenuLineEditModel>(node)->embeddedWidget());
    REQUIRE(edit != nullptr);
    QGraphicsProxyWidget *proxy = edit->graphicsProxyWidget();
    REQUIRE(proxy != nullptr);

    SECTION("Right click on the widget opens the widget menu")
    {
        QPointF const target = proxy->mapToScene(proxy->boundingRect().center());

        // A real right click focuses the widget first. The proxy shows
        // the widget menu only when it has focus.
        UITestHelper::simulateMousePress(&view, target);
        UITestHelper::simulateMouseRelease(&view, target);
        UITestHelper::waitForUI();
        REQUIRE(proxy->hasFocus());

        CHECK(openContextMenu(view, target) == PopupKind::LineEditMenu);
    }

    SECTION("Right click on the node outside the widget opens the node menu")
    {
        QRectF const body = nodeItem->mapRectToScene(nodeItem->boundingRect());
        QRectF const widgetRect = proxy->mapRectToScene(proxy->boundingRect());
        QPointF const target(body.center().x(), (body.top() + widgetRect.top()) / 2.0);
        REQUIRE(body.contains(target));
        REQUIRE(!widgetRect.contains(target));
        REQUIRE(view.itemAt(view.mapFromScene(target)) != nullptr);

        CHECK(openContextMenu(view, target) == PopupKind::NodeMenu);
    }
}

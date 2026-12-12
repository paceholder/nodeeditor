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
#include <QLabel>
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

class MenuLabelModel : public NodeDelegateModel
{
public:
    MenuLabelModel()
        : _label(new QLabel(QStringLiteral("label")))
    {}

    ~MenuLabelModel() override { delete _label; }

    QString name() const override { return QStringLiteral("MenuLabelModel"); }
    QString caption() const override { return QStringLiteral("Label"); }

    unsigned int nPorts(PortType) const override { return 0; }
    NodeDataType dataType(PortType, PortIndex) const override { return {}; }
    void setInData(std::shared_ptr<NodeData>, PortIndex) override {}
    std::shared_ptr<NodeData> outData(PortIndex) override { return nullptr; }

    QWidget *embeddedWidget() override { return _label; }

private:
    QPointer<QLabel> _label;
};

enum class PopupKind { None, LineEditMenu, NodeMenu };

// Sends a context menu event at a scene position and tells which menu opened.
PopupKind openContextMenu(GraphicsView &view, QPointF scenePos, int timeoutMs = 3000)
{
    PopupKind kind = PopupKind::None;

    // Records which menu is open and closes it.
    auto closeMenu = [&kind](QWidget *popup) {
        if (kind == PopupKind::None) {
            // The line edit owns its menu. The node menu has no parent.
            kind = qobject_cast<QLineEdit *>(popup->parent()) ? PopupKind::LineEditMenu
                                                              : PopupKind::NodeMenu;
        }
        popup->close();
    };

    // Poll for the popup. The node menu blocks in exec(), so this runs inside it.
    QTimer poll;
    poll.setInterval(20);
    QObject::connect(&poll, &QTimer::timeout, [&]() {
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
        if (popup)
            closeMenu(popup);
    });
    poll.start();

    // At the deadline, close every visible menu. Then exec() returns and the
    // test fails instead of hanging.
    QTimer deadline;
    deadline.setSingleShot(true);
    QObject::connect(&deadline, &QTimer::timeout, [&]() {
        if (QWidget *popup = QApplication::activePopupWidget())
            closeMenu(popup);
        for (QWidget *widget : QApplication::allWidgets()) {
            if (qobject_cast<QMenu *>(widget) && widget->isVisible())
                closeMenu(widget);
        }
    });
    deadline.start(timeoutMs);

    QPoint const pos = view.mapFromScene(scenePos);
    QContextMenuEvent event(QContextMenuEvent::Mouse, pos, view.viewport()->mapToGlobal(pos));
    QApplication::sendEvent(view.viewport(), &event);

    QTest::qWaitFor([&kind]() { return kind != PopupKind::None; }, timeoutMs);

    // The menus delete themselves on close with deleteLater(). Run it now, so
    // no menu is alive when the test ends.
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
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

        // The proxy shows the widget menu only when it has focus. A real
        // click gives it focus, but that needs an active window. Activate
        // the scene and set the focus directly, so no window manager is needed.
        QEvent activate(QEvent::WindowActivate);
        QApplication::sendEvent(&scene, &activate);
        proxy->setFocus(Qt::MouseFocusReason);
        REQUIRE(scene.focusItem() == proxy);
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

TEST_CASE("A context menu over an embedded widget without its own menu shows no menu",
          "[ui][context-menu]")
{
    auto app = applicationSetup();

    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel<MenuLabelModel>();

    DataFlowGraphModel model(registry);
    DataFlowGraphicsScene scene(model);
    GraphicsView view(&scene);
    view.resize(800, 600);
    view.show();
    REQUIRE(QTest::qWaitForWindowExposed(&view));

    NodeId const node = model.addNode(QStringLiteral("MenuLabelModel"));
    model.setNodeData(node, NodeRole::Position, QPointF(0, 0));
    UITestHelper::waitForUI();

    // No style is loaded in tests, so the default opacity is 0.
    auto *nodeItem = scene.nodeGraphicsObject(node);
    nodeItem->setOpacity(1.0);

    auto *label = qobject_cast<QLabel *>(
        model.delegateModel<MenuLabelModel>(node)->embeddedWidget());
    REQUIRE(label != nullptr);
    QGraphicsProxyWidget *proxy = label->graphicsProxyWidget();
    REQUIRE(proxy != nullptr);

    SECTION("Right click on the widget opens no menu")
    {
        QPointF const target = proxy->mapToScene(proxy->boundingRect().center());
        REQUIRE(view.itemAt(view.mapFromScene(target)) == proxy);

        CHECK(openContextMenu(view, target, 500) == PopupKind::None);
    }

    SECTION("Right click on the node outside the widget opens the node menu")
    {
        QRectF const body = nodeItem->mapRectToScene(nodeItem->boundingRect());
        QRectF const widgetRect = proxy->mapRectToScene(proxy->boundingRect());
        QPointF const target(body.center().x(), (body.top() + widgetRect.top()) / 2.0);
        REQUIRE(body.contains(target));
        REQUIRE(!widgetRect.contains(target));

        CHECK(openContextMenu(view, target) == PopupKind::NodeMenu);
    }
}

TEST_CASE("The node menu deletes itself after it is closed", "[ui][context-menu]")
{
    auto app = applicationSetup();

    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel<MenuLabelModel>();

    DataFlowGraphModel model(registry);
    DataFlowGraphicsScene scene(model);
    GraphicsView view(&scene);
    view.resize(800, 600);
    view.show();
    REQUIRE(QTest::qWaitForWindowExposed(&view));

    NodeId const node = model.addNode(QStringLiteral("MenuLabelModel"));
    model.setNodeData(node, NodeRole::Position, QPointF(0, 0));
    UITestHelper::waitForUI();

    // No style is loaded in tests, so the default opacity is 0.
    auto *nodeItem = scene.nodeGraphicsObject(node);
    nodeItem->setOpacity(1.0);

    auto countMenus = []() {
        int count = 0;
        for (QWidget *widget : QApplication::allWidgets()) {
            if (qobject_cast<QMenu *>(widget))
                ++count;
        }
        return count;
    };

    QRectF const body = nodeItem->mapRectToScene(nodeItem->boundingRect());
    QPointF const target(body.center().x(), body.top() + 2.0);
    REQUIRE(view.itemAt(view.mapFromScene(target)) == nodeItem);

    int const before = countMenus();
    REQUIRE(openContextMenu(view, target) == PopupKind::NodeMenu);

    // openContextMenu() ran the pending deleteLater() calls.
    CHECK(countMenus() == before);
}

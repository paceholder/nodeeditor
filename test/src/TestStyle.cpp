#include "ApplicationSetup.hpp"
#include "TestDelegateModels.hpp"
#include "TestGraphModel.hpp"

#include <catch2/catch_all.hpp>

#include <QtNodes/BasicGraphicsScene>
#include <QtNodes/ConnectionStyle>
#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/GraphicsViewStyle>
#include <QtNodes/GroupStyle>
#include <QtNodes/NodeDelegateModel>
#include <QtNodes/NodeDelegateModelRegistry>
#include <QtNodes/NodeStyle>
#include <QtNodes/StyleCollection>
#include <QtNodes/internal/AbstractNodeGeometry.hpp>
#include <QtNodes/internal/DefaultNodePainter.hpp>
#include <QtNodes/internal/GraphicsView.hpp>
#include <QtNodes/internal/GroupGraphicsObject.hpp>
#include <QtNodes/internal/NodeGraphicsObject.hpp>
#include <QtNodes/internal/NodeGroup.hpp>

#include <QApplication>
#include <QGraphicsEffect>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPainter>
#include <QPointer>
#include <QSignalSpy>

using QtNodes::BasicGraphicsScene;
using QtNodes::ConnectionStyle;
using QtNodes::DataFlowGraphModel;
using QtNodes::GraphicsViewStyle;
using QtNodes::GroupStyle;
using QtNodes::NodeDelegateModel;
using QtNodes::NodeDelegateModelRegistry;
using QtNodes::NodeGraphicsObject;
using QtNodes::NodeId;
using QtNodes::NodeRole;
using QtNodes::NodeStyle;
using QtNodes::PortIndex;
using QtNodes::StyleCollection;

namespace {

/// Puts the default group style back when the test ends.
struct GroupStyleGuard
{
    GroupStyle saved = StyleCollection::groupStyle();
    ~GroupStyleGuard() { StyleCollection::setGroupStyle(saved); }
};

std::shared_ptr<QtNodes::NodeGroup> makeGroup(TestGraphModel &model, BasicGraphicsScene &scene)
{
    NodeId const a = model.addNode("TestNode");
    std::vector<NodeGraphicsObject *> nodes{scene.nodeGraphicsObject(a)};
    return scene.createGroup(nodes, "Group").lock();
}

/// Delegate that sets its own style in the constructor.
class StyledModel : public StubDelegateModel
{
public:
    StyledModel()
        : StubDelegateModel("Styled", "Styled")
    {
        NodeStyle style = nodeStyle();
        style.PenWidth = 7.0f;
        style.setBackgroundColor(QColor(10, 20, 30));
        setNodeStyle(style);
    }

    void changeStyle(QColor const &color)
    {
        NodeStyle style = nodeStyle();
        style.setBackgroundColor(color);
        setNodeStyle(style);
    }

    void requestUpdate() { Q_EMIT requestNodeUpdate(); }
};

/// Delegate that never sets its style. It keeps the global style copied at construction.
std::unique_ptr<NodeDelegateModel> createPlainModel()
{
    return std::make_unique<StubDelegateModel>("Plain", "Plain");
}

NodeStyle styleOf(DataFlowGraphModel &model, NodeId id)
{
    QVariant const v = model.nodeData(id, NodeRole::Style);
    REQUIRE(v.isValid());
    return NodeStyle(QJsonDocument::fromVariant(v).object());
}

std::shared_ptr<NodeDelegateModelRegistry> makeRegistry()
{
    auto registry = std::make_shared<NodeDelegateModelRegistry>();
    registry->registerModel<StyledModel>("Test");
    return registry;
}

/// Restores the global node style when the test ends.
struct GlobalStyleGuard
{
    NodeStyle saved{StyleCollection::nodeStyle()};
    ~GlobalStyleGuard() { StyleCollection::setNodeStyle(saved); }
};

// Grabs a view that is zoomed in on a node. The node is larger than the view.
// Returns the grabbed image and the part of the view that shows the node body.
QImage grabZoomedNode(bool shadowEnabled, bool paintedShadowEnabled, QRect &bodyInView)
{
    QtNodes::NodeStyle style;
    style.ShadowEnabled = shadowEnabled;
    style.PaintedShadowEnabled = paintedShadowEnabled;

    TestGraphModel model;
    auto const id = model.addNode("zoom");
    REQUIRE(model.setNodeData(id, QtNodes::NodeRole::Style, style.toJson().toVariantMap()));

    QtNodes::BasicGraphicsScene scene(model);
    QtNodes::GraphicsView view(&scene);
    view.resize(400, 300);
    view.show();

    QSize const size = scene.nodeGeometry().size(id);
    view.resetTransform();
    view.scale(8.0, 8.0);
    view.centerOn(QPointF(size.width() / 2.0, size.height() / 2.0));
    QApplication::processEvents();

    QRect const nodeInView = view.mapFromScene(QRectF(QPointF(0, 0), size)).boundingRect();
    // Stay a few pixels away from the node edge, where the shadow and the border are.
    bodyInView = nodeInView.adjusted(4, 4, -4, -4).intersected(view.viewport()->rect());
    return view.grab().toImage();
}

} // namespace

TEST_CASE("A group style JSON: formats, defaults, missing keys and out-of-range values",
          "[style][group]")
{
    SECTION("The default group style is the one in DefaultStyle.json")
    {
        GroupStyle const defaults;
        GroupStyle const fromCode(QString("{}"));

        CHECK(defaults.FillColor == fromCode.FillColor);
        CHECK(defaults.LockedFillColor == fromCode.LockedFillColor);
        CHECK(defaults.NormalBoundaryColor == fromCode.NormalBoundaryColor);
        CHECK(defaults.CornerRadius == fromCode.CornerRadius);
    }

    SECTION("A group style keeps the alpha of its colors in a JSON round trip")
    {
        GroupStyle style;
        style.FillColor = QColor(10, 20, 30, 40);

        GroupStyle const loaded(style.toJson());

        CHECK(loaded.FillColor == QColor(10, 20, 30, 40));
    }

    SECTION("A group style JSON reads colors as arrays of three or four numbers or as names")
    {
        GroupStyle const style(QString(R"({"GroupStyle": {
        "FillColor": [1, 2, 3],
        "HoveredFillColor": [1, 2, 3, 4],
        "LockedFillColor": "red"}})"));

        CHECK(style.FillColor == QColor(1, 2, 3, 255));
        CHECK(style.HoveredFillColor == QColor(1, 2, 3, 4));
        CHECK(style.LockedFillColor == QColor("red"));
    }

    SECTION("A group style JSON without a key keeps the value of that key")
    {
        GroupStyle style;
        style.PenWidth = 4.0f;

        style.loadJson(QJsonDocument::fromJson(R"({"GroupStyle": {"CornerRadius": 9}})").object());

        CHECK(style.CornerRadius == 9.0f);
        CHECK(style.PenWidth == 4.0f);
    }

    SECTION("A group style JSON color that is out of range keeps the value of that key")
    {
        GroupStyle const style(QString(R"({"GroupStyle": {
        "FillColor": [300, 0, 0],
        "HoveredFillColor": [1, 2, 3, -5],
        "LockedFillColor": [1, 2]}})"));
        GroupStyle const defaults;

        CHECK(style.FillColor.isValid());
        CHECK(style.FillColor == defaults.FillColor);
        CHECK(style.HoveredFillColor == defaults.HoveredFillColor);
        CHECK(style.LockedFillColor == defaults.LockedFillColor);
    }
}

namespace {

/// Returns the JSON of `style` with the value of `key` replaced by `value`.
/// `section` is the name of the style object, such as "NodeStyle".
QJsonObject withValue(QtNodes::Style const &style,
                      QString const &section,
                      QString const &key,
                      QJsonValue const &value)
{
    QJsonObject json = style.toJson();
    QJsonObject obj = json[section].toObject();
    obj[key] = value;
    json[section] = obj;
    return json;
}

/// Loads `json` into `style`. GraphicsViewStyle hides loadJson(), Style does not.
void load(QtNodes::Style &style, QJsonObject const &json)
{
    style.loadJson(json);
}

/// GraphicsViewStyle hides toJson(), Style does not.
QJsonObject jsonOf(QtNodes::Style const &style)
{
    return style.toJson();
}

} // namespace

TEST_CASE("Node, connection and view styles keep the alpha of their colors in a JSON round trip",
          "[style]")
{
    QColor const translucent(10, 20, 30, 40);

    SECTION("NodeStyle")
    {
        NodeStyle style;
        style.GradientColor0 = translucent;
        style.ShadowColor = translucent;

        NodeStyle const loaded(style.toJson());

        CHECK(loaded.GradientColor0 == translucent);
        CHECK(loaded.ShadowColor == translucent);
    }

    SECTION("ConnectionStyle")
    {
        ConnectionStyle style;
        load(style, withValue(style, "ConnectionStyle", "NormalColor", "#280a141e"));
        REQUIRE(style.normalColor() == translucent);

        ConnectionStyle loaded;
        load(loaded, jsonOf(style));

        CHECK(loaded.normalColor() == translucent);
    }

    SECTION("GraphicsViewStyle")
    {
        GraphicsViewStyle style;
        style.FineGridColor = translucent;

        GraphicsViewStyle loaded;
        load(loaded, jsonOf(style));

        CHECK(loaded.FineGridColor == translucent);
    }
}

TEST_CASE("An opaque style color is written as #RRGGBB, as before", "[style]")
{
    NodeStyle style;
    style.FontColor = QColor(1, 2, 3);

    CHECK(style.toJson()["NodeStyle"].toObject()["FontColor"].toString() == "#010203");
}

TEST_CASE("A style color given as an array of four numbers keeps the fourth number as alpha",
          "[style]")
{
    QJsonArray const rgba{1, 2, 3, 4};

    NodeStyle node;
    load(node, withValue(node, "NodeStyle", "FontColor", rgba));
    CHECK(node.FontColor == QColor(1, 2, 3, 4));

    ConnectionStyle connection;
    load(connection, withValue(connection, "ConnectionStyle", "NormalColor", rgba));
    CHECK(connection.normalColor() == QColor(1, 2, 3, 4));

    GraphicsViewStyle view;
    load(view, withValue(view, "GraphicsViewStyle", "BackgroundColor", rgba));
    CHECK(view.BackgroundColor == QColor(1, 2, 3, 4));
}

TEST_CASE("A style color array with fewer than three numbers keeps the value of that key", "[style]")
{
    NodeStyle node;
    QColor const fontColor = node.FontColor;
    load(node, withValue(node, "NodeStyle", "FontColor", QJsonArray{1, 2}));
    CHECK(node.FontColor == fontColor);

    ConnectionStyle connection;
    QColor const normalColor = connection.normalColor();
    load(connection, withValue(connection, "ConnectionStyle", "NormalColor", QJsonArray{1}));
    CHECK(connection.normalColor() == normalColor);

    GraphicsViewStyle view;
    QColor const background = view.BackgroundColor;
    load(view, withValue(view, "GraphicsViewStyle", "BackgroundColor", QJsonArray{}));
    CHECK(view.BackgroundColor == background);
}

TEST_CASE("A group takes its colors and widths from the group style of the collection",
          "[style][group]")
{
    auto app = applicationSetup();
    GroupStyleGuard guard;

    GroupStyle style;
    style.FillColor = QColor(1, 2, 3, 4);
    style.LockedFillColor = QColor(5, 6, 7, 8);
    style.NormalBoundaryColor = QColor(9, 10, 11);
    StyleCollection::setGroupStyle(style);

    TestGraphModel model;
    BasicGraphicsScene scene(model);
    auto group = makeGroup(model, scene);
    REQUIRE(group);
    auto &box = group->groupGraphicsObject();

    // A new group is locked.
    CHECK(box._currentFillColor == QColor(5, 6, 7, 8));

    box.lock(false);
    CHECK(box._currentFillColor == QColor(1, 2, 3, 4));
    CHECK(box._borderPen.color() == QColor(9, 10, 11));
}

TEST_CASE("A group draws its border inside its box so that the corners are not clipped",
          "[style][group]")
{
    auto app = applicationSetup();
    GroupStyleGuard guard;

    GroupStyle style;
    style.NormalBoundaryColor = QColor(255, 0, 255);
    style.PenWidth = 4.0f;
    style.HoveredPenWidth = 4.0f;
    StyleCollection::setGroupStyle(style);

    TestGraphModel model;
    BasicGraphicsScene scene(model);
    auto group = makeGroup(model, scene);
    REQUIRE(group);

    QRectF const source = group->groupGraphicsObject().sceneBoundingRect();
    QImage image(source.size().toSize(), QImage::Format_ARGB32);
    image.fill(Qt::black);
    QPainter painter(&image);
    scene.render(&painter, QRectF(image.rect()), source);
    painter.end();

    // The stroke is 4 pixels wide. A clipped stroke would be only 2 pixels wide.
    int width = 0;
    for (int x = 0; x < 10; ++x)
        if (image.pixelColor(x, image.height() / 2) == QColor(255, 0, 255))
            ++width;
    CHECK(width == 4);
}

TEST_CASE("A group draws its name and its padlock in the font color of the style", "[style][group]")
{
    auto app = applicationSetup();
    GroupStyleGuard guard;

    SECTION("The name")
    {
        auto const countMagentaPixels = [](QColor const &fontColor) {
            GroupStyle style;
            style.FontColor = fontColor;
            StyleCollection::setGroupStyle(style);

            TestGraphModel model;
            BasicGraphicsScene scene(model);
            auto group = makeGroup(model, scene);
            REQUIRE(group);

            QImage image(400, 300, QImage::Format_ARGB32);
            image.fill(Qt::black);
            QPainter painter(&image);
            scene.render(&painter);
            painter.end();

            int count = 0;
            for (int y = 0; y < image.height(); ++y)
                for (int x = 0; x < image.width(); ++x)
                    if (image.pixelColor(x, y) == QColor(255, 0, 255))
                        ++count;
            return count;
        };

        CHECK(countMagentaPixels(QColor(255, 0, 0)) == 0);
        CHECK(countMagentaPixels(QColor(255, 0, 255)) > 0);
    }

    SECTION("The padlock shows the lock state")
    {
        GroupStyle style;
        style.FontColor = QColor(255, 0, 255);
        StyleCollection::setGroupStyle(style);

        TestGraphModel model;
        BasicGraphicsScene scene(model);
        auto group = makeGroup(model, scene);
        REQUIRE(group);
        auto &box = group->groupGraphicsObject();

        // The padlock is in the top right 50 by 50 pixels. The name is further left.
        auto const padlockImage = [&](bool locked) {
            box.lock(locked);
            QRectF const source = box.sceneBoundingRect();
            QImage image(source.size().toSize(), QImage::Format_ARGB32);
            image.fill(Qt::black);
            QPainter painter(&image);
            scene.render(&painter, QRectF(image.rect()), source);
            painter.end();
            return image.copy(image.width() - 50, 0, 50, 50);
        };

        QImage const locked = padlockImage(true);
        QImage const unlocked = padlockImage(false);

        auto const hasMagenta = [](QImage const &image) {
            for (int y = 0; y < image.height(); ++y)
                for (int x = 0; x < image.width(); ++x)
                    if (image.pixelColor(x, y).red() > 128 && image.pixelColor(x, y).blue() > 128
                        && image.pixelColor(x, y).green() < 128)
                        return true;
            return false;
        };

        CHECK(hasMagenta(locked));
        CHECK(hasMagenta(unlocked));
        CHECK(locked != unlocked);
    }
}

TEST_CASE("The style role of a node", "[core][graphics][style]")
{
    GlobalStyleGuard guard;

    SECTION("It returns the style set on the delegate model, not the global one")
    {
        DataFlowGraphModel model(makeRegistry());
        NodeId const id = model.addNode("Styled");
        REQUIRE(model.nodeExists(id));

        NodeStyle const global = StyleCollection::nodeStyle();
        REQUIRE(global.PenWidth != 7.0f);
        REQUIRE(global.GradientColor0 != QColor(10, 20, 30));

        NodeStyle const style = styleOf(model, id);
        CHECK(style.PenWidth == 7.0f);
        CHECK(style.GradientColor0 == QColor(10, 20, 30));
        CHECK(style.GradientColor3 == QColor(10, 20, 30));
    }

    SECTION("Two nodes of the same type keep their own styles")
    {
        DataFlowGraphModel model(makeRegistry());
        NodeId const a = model.addNode("Styled");
        NodeId const b = model.addNode("Styled");

        model.delegateModel<StyledModel>(a)->changeStyle(QColor(200, 0, 0));
        model.delegateModel<StyledModel>(b)->changeStyle(QColor(0, 200, 0));

        CHECK(styleOf(model, a).GradientColor0 == QColor(200, 0, 0));
        CHECK(styleOf(model, b).GradientColor0 == QColor(0, 200, 0));

        model.delegateModel<StyledModel>(a)->changeStyle(QColor(0, 0, 200));
        CHECK(styleOf(model, a).GradientColor0 == QColor(0, 0, 200));
        CHECK(styleOf(model, b).GradientColor0 == QColor(0, 200, 0));
    }

    SECTION("A node that never sets a style keeps the global style from the time it was created")
    {
        auto registry = std::make_shared<NodeDelegateModelRegistry>();
        registry->registerModel(createPlainModel, "Test");
        DataFlowGraphModel model(registry);

        NodeStyle changed = StyleCollection::nodeStyle();
        changed.PenWidth = 3.0f;
        StyleCollection::setNodeStyle(changed);
        NodeId const early = model.addNode("Plain");

        changed.PenWidth = 5.0f;
        StyleCollection::setNodeStyle(changed);
        NodeId const late = model.addNode("Plain");

        CHECK(styleOf(model, early).PenWidth == 3.0f);
        CHECK(styleOf(model, late).PenWidth == 5.0f);
    }

    SECTION("A node update request after a style change makes the model emit nodeUpdated")
    {
        auto app = applicationSetup();
        DataFlowGraphModel model(makeRegistry());
        NodeId const id = model.addNode("Styled");
        QtNodes::BasicGraphicsScene scene(model);
        REQUIRE(scene.nodeGraphicsObject(id) != nullptr);

        QSignalSpy spy(&model, &DataFlowGraphModel::nodeUpdated);
        auto *delegate = model.delegateModel<StyledModel>(id);

        delegate->changeStyle(QColor(1, 2, 3));
        CHECK(spy.count() == 0);

        delegate->requestUpdate();
        REQUIRE(spy.count() == 1);
        CHECK(spy.first().first().value<NodeId>() == id);
        CHECK(styleOf(model, id).GradientColor0 == QColor(1, 2, 3));
    }

    SECTION("It keeps the alpha of a translucent color set on the delegate model")
    {
        DataFlowGraphModel model(makeRegistry());
        NodeId const id = model.addNode("Styled");

        model.delegateModel<StyledModel>(id)->changeStyle(QColor(10, 20, 30, 128));

        CHECK(styleOf(model, id).GradientColor0 == QColor(10, 20, 30, 128));
    }
}

TEST_CASE("The graphics effect of a node and the painted shadow", "[graphics][shadows][style]")
{
    auto app = applicationSetup();

    SECTION("Painted shadows are on by default and a style JSON without the key keeps the "
            "graphics effect")
    {
        QtNodes::NodeStyle legacyStyle;
        legacyStyle.ShadowEnabled = true;
        CHECK(legacyStyle.PaintedShadowEnabled);

        auto legacyJson = legacyStyle.toJson();
        QJsonObject legacyNodeJson = legacyJson.value("NodeStyle").toObject();
        legacyNodeJson.remove("PaintedShadowEnabled");
        legacyJson["NodeStyle"] = legacyNodeJson;
        CHECK_FALSE(QtNodes::NodeStyle(legacyJson).PaintedShadowEnabled);

        QtNodes::NodeStyle paintedStyle;
        paintedStyle.ShadowEnabled = true;
        paintedStyle.PaintedShadowEnabled = true;
        CHECK(QtNodes::NodeStyle(paintedStyle.toJson()).PaintedShadowEnabled);

        paintedStyle.loadJson(legacyJson);
        CHECK_FALSE(paintedStyle.PaintedShadowEnabled);
    }

    SECTION("The graphics effect exists only if the shadow is on and the painted shadow is off")
    {
        bool const shadowEnabled = GENERATE(false, true);
        bool const paintedShadowEnabled = GENERATE(false, true);
        CAPTURE(shadowEnabled, paintedShadowEnabled);

        QtNodes::NodeStyle style;
        style.ShadowEnabled = shadowEnabled;
        style.PaintedShadowEnabled = paintedShadowEnabled;

        TestGraphModel model;
        auto const id = model.addNode("shadow");
        // Match DataFlowGraphModel and the documented NodeRole::Style representation.
        REQUIRE(model.setNodeData(id, QtNodes::NodeRole::Style, style.toJson().toVariantMap()));

        QtNodes::BasicGraphicsScene scene(model);
        auto *node = scene.nodeGraphicsObject(id);
        REQUIRE(node != nullptr);
        CHECK((node->graphicsEffect() != nullptr) == (shadowEnabled && !paintedShadowEnabled));
    }
}

TEST_CASE("The painted shadow draws only inside the node margins and only when the shadow is on",
          "[graphics][shadows][style]")
{
    bool const vertical = GENERATE(false, true);
    bool const shadowEnabled = GENERATE(false, true);
    CAPTURE(vertical, shadowEnabled);
    auto app = applicationSetup();

    TestGraphModel model;
    auto const id = model.addNode("painted");

    QtNodes::NodeStyle style;
    style.ShadowEnabled = shadowEnabled;
    style.PaintedShadowEnabled = true;
    style.ShadowColor = QColor(0, 0, 0);
    REQUIRE(model.setNodeData(id, QtNodes::NodeRole::Style, style.toJson().toVariantMap()));

    QtNodes::BasicGraphicsScene scene(model);
    scene.setOrientation(vertical ? Qt::Vertical : Qt::Horizontal);
    auto *node = scene.nodeGraphicsObject(id);
    REQUIRE(node != nullptr);

    QSize const size = scene.nodeGeometry().size(id);
    REQUIRE(size.width() > 0);
    REQUIRE(size.height() > 0);

    // The default horizontal and vertical geometries reserve 20 px per side.
    QImage image(size.width() + 60, size.height() + 60, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.translate(25, 25);
    QTransform const transform = painter.transform();
    auto const renderHints = painter.renderHints();
    QtNodes::DefaultNodePainter nodePainter;
    nodePainter.drawNodeRect(&painter, *node);
    CHECK(painter.transform() == transform);
    CHECK(painter.renderHints() == renderHints);
    CHECK(painter.pen().style() != Qt::NoPen);
    CHECK(painter.brush().style() == Qt::LinearGradientPattern);
    painter.end();

    int const midX = 25 + size.width() / 2;
    CHECK((qAlpha(image.pixel(midX, 25 + size.height() + 6)) > 0) == shadowEnabled);
    CHECK(qAlpha(image.pixel(midX, 25 + size.height() + 19)) == 0);

    QRectF const bounds = scene.nodeGeometry().boundingRect(id).translated(25, 25);
    unsigned int pixelsOutsideBounds = 0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (qAlpha(image.pixel(x, y)) != 0 && !bounds.contains(QPointF(x, y))) {
                ++pixelsOutsideBounds;
            }
        }
    }
    CHECK(pixelsOutsideBounds == 0);
}

TEST_CASE("A node larger than the view is drawn completely when the view is zoomed in",
          "[graphics][shadows][style]")
{
    auto app = applicationSetup();

    QRect body;
    QRect bodyWithoutShadow;
    QImage const withoutShadow = grabZoomedNode(false, false, bodyWithoutShadow);
    QImage const withShadow = grabZoomedNode(true, true, body);

    REQUIRE(body == bodyWithoutShadow);
    // The node must fill most of the view, otherwise the test does not prove anything.
    REQUIRE(body.width() * body.height() > 100 * 100);

    unsigned int differentPixels = 0;
    for (int y = body.top(); y <= body.bottom(); ++y) {
        for (int x = body.left(); x <= body.right(); ++x) {
            if (withShadow.pixel(x, y) != withoutShadow.pixel(x, y)) {
                ++differentPixels;
            }
        }
    }
    CHECK(differentPixels == 0);
}

TEST_CASE("A node follows a changed style: opacity and shadow update when the node is updated",
          "[graphics][shadows][style]")
{
    auto app = applicationSetup();

    auto setStyle = [](TestGraphModel &model, NodeId id, bool shadow, float opacity) {
        QtNodes::NodeStyle style;
        style.ShadowEnabled = shadow;
        style.PaintedShadowEnabled = false;
        style.Opacity = opacity;
        REQUIRE(model.setNodeData(id, NodeRole::Style, style.toJson().toVariantMap()));
        // TestGraphModel does not emit a signal for the style role.
        Q_EMIT model.nodeUpdated(id);
    };

    TestGraphModel model;
    auto const id = model.addNode("style");
    {
        QtNodes::NodeStyle style;
        style.ShadowEnabled = false;
        style.Opacity = 1.0f;
        REQUIRE(model.setNodeData(id, NodeRole::Style, style.toJson().toVariantMap()));
    }

    BasicGraphicsScene scene(model);
    auto *node = scene.nodeGraphicsObject(id);
    REQUIRE(node != nullptr);
    CHECK(node->graphicsEffect() == nullptr);
    CHECK(node->opacity() == Catch::Approx(1.0));

    setStyle(model, id, true, 0.5f);
    CHECK(node->graphicsEffect() != nullptr);
    CHECK(node->opacity() == Catch::Approx(0.5));

    setStyle(model, id, false, 1.0f);
    CHECK(node->graphicsEffect() == nullptr);
    CHECK(node->opacity() == Catch::Approx(1.0));
}

namespace {

/// Delegate that can set its node style after the node exists.
class LiveStyleModel : public StubDelegateModel
{
public:
    LiveStyleModel()
        : StubDelegateModel("Live", "Live")
    {}

    void changeStyle(NodeStyle const &style)
    {
        setNodeStyle(style);
        Q_EMIT requestNodeUpdate();
    }
};

NodeStyle shadowStyle(bool shadow, float opacity, QColor color = QColor(0, 0, 0))
{
    NodeStyle style;
    style.ShadowEnabled = shadow;
    style.PaintedShadowEnabled = false;
    style.ShadowColor = color;
    style.Opacity = opacity;
    return style;
}

struct LiveNode
{
    LiveNode()
        : model(makeRegistry())
        , scene(model)
    {
        id = model.addNode("Live");
        delegate = model.delegateModel<LiveStyleModel>(id);
        node = scene.nodeGraphicsObject(id);
        REQUIRE(delegate != nullptr);
        REQUIRE(node != nullptr);
    }

    static std::shared_ptr<NodeDelegateModelRegistry> makeRegistry()
    {
        auto registry = std::make_shared<NodeDelegateModelRegistry>();
        registry->registerModel<LiveStyleModel>("Test");
        return registry;
    }

    DataFlowGraphModel model;
    BasicGraphicsScene scene;
    NodeId id{};
    LiveStyleModel *delegate{};
    NodeGraphicsObject *node{};
};

} // namespace

TEST_CASE("A style set on the delegate model after node creation changes opacity and shadow",
          "[graphics][shadows][style]")
{
    auto app = applicationSetup();
    GlobalStyleGuard guard;

    LiveNode live;
    // The first style is the global default. Make it plain and update the node.
    live.delegate->changeStyle(shadowStyle(false, 1.0f));
    CHECK(live.node->graphicsEffect() == nullptr);
    CHECK(live.node->opacity() == Catch::Approx(1.0));

    live.delegate->changeStyle(shadowStyle(true, 0.5f));
    CHECK(qobject_cast<QGraphicsDropShadowEffect *>(live.node->graphicsEffect()) != nullptr);
    CHECK(live.node->opacity() == Catch::Approx(0.5));

    live.delegate->changeStyle(shadowStyle(false, 1.0f));
    CHECK(live.node->graphicsEffect() == nullptr);
    CHECK(live.node->opacity() == Catch::Approx(1.0));
}

TEST_CASE("The shadow color follows the style color", "[graphics][shadows][style]")
{
    auto app = applicationSetup();
    GlobalStyleGuard guard;

    LiveNode live;
    live.delegate->changeStyle(shadowStyle(true, 1.0f, QColor(255, 0, 0)));
    auto *shadow = qobject_cast<QGraphicsDropShadowEffect *>(live.node->graphicsEffect());
    REQUIRE(shadow != nullptr);
    CHECK(shadow->color() == QColor(255, 0, 0));

    live.delegate->changeStyle(shadowStyle(true, 1.0f, QColor(0, 0, 255)));
    CHECK(live.node->graphicsEffect() == shadow);
    CHECK(shadow->color() == QColor(0, 0, 255));
}

TEST_CASE("A graphics effect of the application is left alone by a style update",
          "[graphics][shadows][style]")
{
    auto app = applicationSetup();
    GlobalStyleGuard guard;

    bool const shadowOn = GENERATE(false, true);
    CAPTURE(shadowOn);

    LiveNode live;
    auto *blur = new QGraphicsBlurEffect;
    live.node->setGraphicsEffect(blur);
    QPointer<QGraphicsBlurEffect> guardBlur(blur);

    live.delegate->changeStyle(shadowStyle(shadowOn, 0.5f));
    REQUIRE(guardBlur != nullptr);
    CHECK(live.node->graphicsEffect() == blur);
    CHECK(live.node->opacity() == Catch::Approx(0.5));
}

TEST_CASE("A drop shadow effect of the application is left alone by a style update",
          "[graphics][shadows][style]")
{
    auto app = applicationSetup();
    GlobalStyleGuard guard;

    bool const shadowOn = GENERATE(false, true);
    CAPTURE(shadowOn);

    LiveNode live;
    auto *own = new QGraphicsDropShadowEffect;
    own->setColor(QColor(1, 2, 3));
    live.node->setGraphicsEffect(own);
    QPointer<QGraphicsDropShadowEffect> guardOwn(own);

    live.delegate->changeStyle(shadowStyle(shadowOn, 0.5f, QColor(200, 100, 50)));
    REQUIRE(guardOwn != nullptr);
    CHECK(live.node->graphicsEffect() == own);
    CHECK(own->color() == QColor(1, 2, 3));
}

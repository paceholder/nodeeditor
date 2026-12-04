#include "ApplicationSetup.hpp"
#include "TestGraphModel.hpp"

#include <QtNodes/BasicGraphicsScene>
#include <QtNodes/GroupStyle>
#include <QtNodes/StyleCollection>
#include <QtNodes/internal/GroupGraphicsObject.hpp>
#include <QtNodes/internal/NodeGroup.hpp>

#include "TestDelegateModels.hpp"

#include <QtNodes/DataFlowGraphModel>
#include <QtNodes/NodeDelegateModelRegistry>
#include <QtNodes/NodeStyle>
#include <QtNodes/internal/NodeGraphicsObject.hpp>

#include <catch2/catch.hpp>

#include <QImage>
#include <QJsonDocument>
#include <QPainter>

using QtNodes::BasicGraphicsScene;
using QtNodes::GroupStyle;
using QtNodes::NodeGraphicsObject;
using QtNodes::NodeId;
using QtNodes::NodeRole;
using QtNodes::StyleCollection;

namespace {

/// Puts the default group style back when the test ends.
struct GroupStyleGuard
{
    GroupStyle saved = StyleCollection::groupStyle();
    ~GroupStyleGuard() { StyleCollection::setGroupStyle(saved); }
};

std::shared_ptr<QtNodes::NodeGroup> makeGroup(TestGraphModel &model,
                                               BasicGraphicsScene &scene)
{
    NodeId const a = model.addNode("TestNode");
    std::vector<NodeGraphicsObject *> nodes{scene.nodeGraphicsObject(a)};
    return scene.createGroup(nodes, "Group").lock();
}

class ResizableNode : public StubDelegateModel
{
public:
    ResizableNode()
        : StubDelegateModel(QStringLiteral("ResizableNode"), QStringLiteral("Resizable"))
    {
        // The color of the resize handle.
        QtNodes::NodeStyle style = nodeStyle();
        style.FontColorFaded = QColor(255, 0, 255);
        setNodeStyle(style);
    }

    bool resizable() const override { return true; }
};

} // namespace

TEST_CASE("The default group style is the one in DefaultStyle.json", "[style][group]")
{
    GroupStyle const defaults;
    GroupStyle const fromCode(QString("{}"));

    CHECK(defaults.FillColor == fromCode.FillColor);
    CHECK(defaults.LockedFillColor == fromCode.LockedFillColor);
    CHECK(defaults.NormalBoundaryColor == fromCode.NormalBoundaryColor);
    CHECK(defaults.CornerRadius == fromCode.CornerRadius);
}

TEST_CASE("A group style keeps the alpha of its colors in a JSON round trip", "[style][group]")
{
    GroupStyle style;
    style.FillColor = QColor(10, 20, 30, 40);

    GroupStyle const loaded(style.toJson());

    CHECK(loaded.FillColor == QColor(10, 20, 30, 40));
}

TEST_CASE("A group style JSON reads colors as arrays of three or four numbers or as names",
          "[style][group]")
{
    GroupStyle const style(QString(R"({"GroupStyle": {
        "FillColor": [1, 2, 3],
        "HoveredFillColor": [1, 2, 3, 4],
        "LockedFillColor": "red"}})"));

    CHECK(style.FillColor == QColor(1, 2, 3, 255));
    CHECK(style.HoveredFillColor == QColor(1, 2, 3, 4));
    CHECK(style.LockedFillColor == QColor("red"));
}

TEST_CASE("A group style JSON without a key keeps the value of that key", "[style][group]")
{
    GroupStyle style;
    style.PenWidth = 4.0f;

    style.loadJson(QJsonDocument::fromJson(R"({"GroupStyle": {"CornerRadius": 9}})").object());

    CHECK(style.CornerRadius == 9.0f);
    CHECK(style.PenWidth == 4.0f);
}

TEST_CASE("A group style JSON color that is out of range keeps the value of that key",
          "[style][group]")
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

TEST_CASE("A group draws a solid border", "[style][group]")
{
    auto app = applicationSetup();
    TestGraphModel model;
    BasicGraphicsScene scene(model);
    auto group = makeGroup(model, scene);
    REQUIRE(group);

    QImage image(300, 300, QImage::Format_ARGB32);
    QPainter painter(&image);
    scene.render(&painter);
    painter.end();

    CHECK(group->groupGraphicsObject()._borderPen.style() == Qt::SolidLine);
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

TEST_CASE("A group draws its name in the font color of the style", "[style][group]")
{
    auto app = applicationSetup();
    GroupStyleGuard guard;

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

TEST_CASE("A group draws a padlock in the font color and the padlock shows the lock state",
          "[style][group]")
{
    auto app = applicationSetup();
    GroupStyleGuard guard;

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

TEST_CASE("A resizable node draws a corner handle of two lines, not a dot", "[style][node]")
{
    auto app = applicationSetup();
    GroupStyleGuard guard;

    auto registry = std::make_shared<QtNodes::NodeDelegateModelRegistry>();
    registry->registerModel([] { return std::make_unique<ResizableNode>(); }, "Test");
    QtNodes::DataFlowGraphModel model(registry);
    BasicGraphicsScene scene(model);

    NodeId const id = model.addNode(QStringLiteral("ResizableNode"));
    auto *node = scene.nodeGraphicsObject(id);
    REQUIRE(node != nullptr);
    node->setOpacity(1.0);

    QRectF const source = node->sceneBoundingRect();
    int const zoom = 4;
    QImage image((source.size() * zoom).toSize(), QImage::Format_ARGB32);
    image.fill(Qt::black);
    QPainter painter(&image);
    scene.render(&painter, QRectF(image.rect()), source);
    painter.end();

    QRectF const handle = scene.nodeGeometry().resizeHandleRect(id);
    QRectF const area = node->mapRectToScene(handle);
    int magenta = 0;
    int total = 0;
    for (int y = int((area.top() - source.top()) * zoom);
         y < int((area.bottom() - source.top()) * zoom);
         ++y) {
        for (int x = int((area.left() - source.left()) * zoom);
             x < int((area.right() - source.left()) * zoom);
             ++x) {
            ++total;
            if (image.pixelColor(x, y).red() > 128 && image.pixelColor(x, y).blue() > 128
                && image.pixelColor(x, y).green() < 128)
                ++magenta;
        }
    }

    CHECK(magenta > 0);
    // A filled dot covers about 78 percent of its square. Two thin lines cover far less.
    CHECK(magenta < total / 2);
}

#include "GroupGraphicsObject.hpp"
#include "BasicGraphicsScene.hpp"
#include "LucideIcons.hpp"
#include "NodeConnectionInteraction.hpp"
#include "NodeGraphicsObject.hpp"
#include "StyleCollection.hpp"
#include "UndoCommands.hpp"
#include <QGraphicsSceneMouseEvent>
#include <QFontMetricsF>
#include <QPainter>
#include <QStyleOptionGraphicsItem>
#include <algorithm>
#include <QtNodes/DataFlowGraphModel>

using QtNodes::BasicGraphicsScene;
using QtNodes::ConnectionId;
using QtNodes::DataFlowGraphModel;
using QtNodes::GroupGraphicsObject;
using QtNodes::NodeConnectionInteraction;
using QtNodes::NodeGraphicsObject;
using QtNodes::NodeGroup;

IconGraphicsItem::IconGraphicsItem(QGraphicsItem *parent)
    : QGraphicsPixmapItem(parent)
{}

IconGraphicsItem::IconGraphicsItem(const QPixmap &pixmap, QGraphicsItem *parent)
    : QGraphicsPixmapItem(pixmap, parent)
{
    _scaleFactor = _iconSize / pixmap.size().width();
    setScale(_scaleFactor);
}

double IconGraphicsItem::scaleFactor() const
{
    return _scaleFactor;
}

GroupGraphicsObject::GroupGraphicsObject(BasicGraphicsScene &scene, NodeGroup &nodeGroup)
    : _scene(scene)
    , _group(nodeGroup)
    , _possibleChild(nullptr)
    , _locked(false)
    , _style(StyleCollection::groupStyle())
{
    kUnlockedFillColor = _style.FillColor;
    kUnlockedHoverColor = _style.HoveredFillColor;
    kLockedFillColor = _style.LockedFillColor;
    kLockedHoverColor = _style.LockedHoveredFillColor;
    kSelectedBorderColor = _style.SelectedBoundaryColor;
    kUnselectedBorderColor = _style.NormalBoundaryColor;

    setRect(0, 0, _defaultWidth, _defaultHeight);

    _scene.addItem(this);

    setFlag(QGraphicsItem::ItemIsMovable, true);
    setFlag(QGraphicsItem::ItemIsFocusable, true);
    setFlag(QGraphicsItem::ItemIsSelectable, true);
    setFlag(QGraphicsItem::ItemDoesntPropagateOpacityToChildren, true);

    _currentFillColor = kUnlockedFillColor;
    _currentBorderColor = kUnselectedBorderColor;

    _borderPen = QPen(_currentBorderColor, _style.PenWidth);

    setZValue(-_groupAreaZValue);

    setAcceptHoverEvents(true);

    updateGeometry();
}

GroupGraphicsObject::~GroupGraphicsObject()
{
    _scene.removeItem(this);
}

NodeGroup &GroupGraphicsObject::group()
{
    return _group;
}

NodeGroup const &GroupGraphicsObject::group() const
{
    return _group;
}

QRectF GroupGraphicsObject::boundingRect() const
{
    return rect();
}

void GroupGraphicsObject::updateGeometry()
{
    QRectF ret{};
    for (auto &node : _group.childNodes()) {
        ret |= node->mapRectToScene(node->boundingRect());
    }
    if (_possibleChild) {
        ret |= _possibleChild->mapRectToScene(_possibleChild->boundingRect());
    }

    QRectF const newRect = mapRectFromScene(ret.marginsAdded(_margins));
    if (newRect == rect())
        return;

    // setRect() calls prepareGeometryChange().
    setRect(newRect);
    positionLockedIcon();
}

void GroupGraphicsObject::setFillColor(const QColor &color)
{
    _currentFillColor = color;
    update();
}

void GroupGraphicsObject::setBorderColor(const QColor &color)
{
    _currentBorderColor = color;
    _borderPen.setColor(_currentBorderColor);
}

void GroupGraphicsObject::moveConnections()
{
    for (auto &node : group().childNodes()) {
        node->moveConnections();
    }
}

void GroupGraphicsObject::moveNodes(const QPointF &offset)
{
    // Writes to the model. No undo command is pushed.
    auto &model = _scene.graphModel();
    for (auto &node : group().childNodes()) {
        auto const pos = model.nodeData<QPointF>(node->nodeId(), NodeRole::Position);
        model.setNodeData(node->nodeId(), NodeRole::Position, pos + offset);
    }
}

void GroupGraphicsObject::lock(bool locked)
{
    for (auto &node : _group.childNodes()) {
        node->lock(locked);
    }
    setFillColor(locked ? kLockedFillColor : kUnlockedFillColor);
    _locked = locked;
    setZValue(locked ? _groupAreaZValue : -_groupAreaZValue);
}

bool GroupGraphicsObject::locked() const
{
    return _locked;
}

void GroupGraphicsObject::positionLockedIcon()
{
    update();
}

void GroupGraphicsObject::setHovered(bool hovered)
{
    _hovered = hovered;
    hovered ? setFillColor(locked() ? kLockedHoverColor : kUnlockedHoverColor)
            : setFillColor(locked() ? kLockedFillColor : kUnlockedFillColor);

    for (auto &node : _group.childNodes()) {
        auto ngo = node->nodeScene()->nodeGraphicsObject(node->nodeId());
        ngo->nodeState().setHovered(hovered);
        node->update();
    }
    update();
}

void GroupGraphicsObject::setPossibleChild(QtNodes::NodeGraphicsObject *possibleChild)
{
    _possibleChild = possibleChild;
    updateGeometry();
}

void GroupGraphicsObject::unsetPossibleChild()
{
    _possibleChild = nullptr;
    updateGeometry();
}

std::vector<std::shared_ptr<ConnectionId>> GroupGraphicsObject::connections() const
{
    return _scene.connectionsWithinGroup(group().id());
}

void GroupGraphicsObject::setPosition(const QPointF &position)
{
    QPointF diffPos = position - scenePos();
    moveNodes(diffPos);
    moveConnections();
}

void GroupGraphicsObject::hoverEnterEvent(QGraphicsSceneHoverEvent *event)
{
    Q_UNUSED(event);
    setHovered(true);
}

void GroupGraphicsObject::hoverLeaveEvent(QGraphicsSceneHoverEvent *event)
{
    Q_UNUSED(event);
    setHovered(false);
}

void GroupGraphicsObject::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    // A new press starts a new drag. Its moves must not merge into an earlier undo step.
    MoveNodeCommand::beginMove();

    QGraphicsRectItem::mousePressEvent(event);
}

void GroupGraphicsObject::mouseMoveEvent(QGraphicsSceneMouseEvent *event)
{
    if (event->lastPos() != event->pos()) {
        auto diff = event->pos() - event->lastPos();

        // Children of the group plus any other selected nodes move together.
        std::unordered_set<NodeId> nodeIds;
        for (auto &node : group().childNodes()) {
            nodeIds.insert(node->nodeId());
        }
        for (QGraphicsItem *item : _scene.selectedItems()) {
            if (auto node = qgraphicsitem_cast<NodeGraphicsObject *>(item)) {
                nodeIds.insert(node->nodeId());
            }
        }

        _scene.undoStack().push(new MoveNodeCommand(&_scene, nodeIds, diff));
        moveConnections();
    }
}

void GroupGraphicsObject::mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event)
{
    QGraphicsItem::mouseDoubleClickEvent(event);
    lock(!locked());
}

void GroupGraphicsObject::paint(QPainter *painter,
                                const QStyleOptionGraphicsItem *option,
                                QWidget *widget)
{
    Q_UNUSED(widget);
    painter->setClipRect(option->exposedRect);
    painter->setBrush(_currentFillColor);

    setBorderColor(isSelected() ? kSelectedBorderColor : kUnselectedBorderColor);
    _borderPen.setWidthF(_hovered ? _style.HoveredPenWidth : _style.PenWidth);
    painter->setPen(_borderPen);

    // The pen is centered on the line. Draw inside the item, or the item clips half of it.
    double const inset = std::max(_style.PenWidth, _style.HoveredPenWidth) / 2.0;
    painter->drawRoundedRect(rect().adjusted(inset, inset, -inset, -inset),
                             _style.CornerRadius,
                             _style.CornerRadius);

    // The name sits in the top margin, left of the lock icon.
    // The icon is small and thin, like the border of a node. It sits at the right end of the
    // slot and is centered on the name.
    double const lockSize = 16.0;
    QRectF const iconRect(rect().right() - _iconOffset - lockSize,
                          rect().top() + _iconOffset + (IconGraphicsItem::iconSize() - lockSize) / 2,
                          lockSize,
                          lockSize);
    QtNodes::lucide::paintLock(painter, iconRect, _locked, _style.FontColor, 1.5);

    double const gap = 6.0;
    QRectF const nameRect(rect().left() + _groupBorderX,
                          rect().top() + _iconOffset,
                          rect().width() - _groupBorderX - _iconOffset - IconGraphicsItem::iconSize()
                              - gap,
                          IconGraphicsItem::iconSize());
    if (nameRect.width() > 0.0) {
        painter->setPen(_style.FontColor);
        QFontMetricsF const metrics(painter->font());
        painter->drawText(nameRect,
                          Qt::AlignLeft | Qt::AlignVCenter,
                          metrics.elidedText(_group.name(), Qt::ElideRight, nameRect.width()));
    }
}

#include "NodeGraphicsObject.hpp"
#include "AbstractGraphModel.hpp"
#include "AbstractNodeGeometry.hpp"
#include "AbstractNodePainter.hpp"
#include "BasicGraphicsScene.hpp"
#include "ConnectionGraphicsObject.hpp"
#include "ConnectionIdUtils.hpp"
#include "NodeConnectionInteraction.hpp"
#include "NodeDelegateModel.hpp"
#include "NodeGroup.hpp"
#include "StyleCollection.hpp"
#include "UndoCommands.hpp"
#include <QString>
#include <QtCore/QJsonDocument>

#include <QtWidgets/QGraphicsEffect>
#include <QtWidgets/QtWidgets>

#include <cstdlib>

namespace QtNodes {

// Marks the drop shadow effect that the library creates. Other effects belong to the application.
static QString const shadowEffectName = QStringLiteral("QtNodesShadow");

NodeGraphicsObject::NodeGraphicsObject(BasicGraphicsScene &scene, NodeId nodeId)
    : _nodeId(nodeId)
    , _graphModel(scene.graphModel())
    , _nodeState(*this)
    , _locked(false)
    , _possibleGroup(nullptr)
    , _originalGroupSize()
    , _proxyWidget(nullptr)
{
    scene.addItem(this);

    setFlag(QGraphicsItem::ItemDoesntPropagateOpacityToChildren, true);
    setFlag(QGraphicsItem::ItemIsFocusable, true);
    // Connections follow the node through itemChange(), also when the node is locked.
    setFlag(QGraphicsItem::ItemSendsScenePositionChanges, true);

    setLockedState();

    setCacheMode(QGraphicsItem::DeviceCoordinateCache);

    applyStyle();

    setAcceptHoverEvents(true);

    setZValue(0);

    embedQWidget();

    nodeScene()->nodeGeometry().recomputeSize(_nodeId);

    QPointF const pos = _graphModel.nodeData<QPointF>(_nodeId, NodeRole::Position);

    setPos(pos);

    connect(&_graphModel, &AbstractGraphModel::nodeFlagsUpdated, this, [this](NodeId const nodeId) {
        if (_nodeId == nodeId)
            setLockedState();
    });
}

void NodeGraphicsObject::applyStyle()
{
    // The model returns the style as a QVariantMap. Convert it like DefaultNodePainter does.
    // QVariant::toJsonObject() gave an empty object on an older Qt version (#459).
    QJsonObject nodeStyleJson
        = QJsonDocument::fromVariant(_graphModel.nodeData(_nodeId, NodeRole::Style)).object();

    NodeStyle nodeStyle(nodeStyleJson);

    // The library owns only the drop shadow that it created, marked by its object name.
    // Any other effect belongs to the application and stays as it is. If the style wants
    // the shadow and the node has such an effect, the node gets no library shadow.
    auto *effect = graphicsEffect();
    bool const ownShadow = effect && effect->objectName() == shadowEffectName
                           && qobject_cast<QGraphicsDropShadowEffect *>(effect);

    // The painted shadow is drawn by DefaultNodePainter.
    if (nodeStyle.ShadowEnabled && !nodeStyle.PaintedShadowEnabled) {
        if (!effect) {
            auto *shadow = new QGraphicsDropShadowEffect;
            shadow->setObjectName(shadowEffectName);
            shadow->setOffset(4, 4);
            shadow->setBlurRadius(20);
            shadow->setColor(nodeStyle.ShadowColor);
            setGraphicsEffect(shadow);
        } else if (ownShadow) {
            static_cast<QGraphicsDropShadowEffect *>(effect)->setColor(nodeStyle.ShadowColor);
        }
    } else if (ownShadow) {
        setGraphicsEffect(nullptr);
    }

    setOpacity(nodeStyle.Opacity);
}

AbstractGraphModel &NodeGraphicsObject::graphModel() const
{
    return _graphModel;
}

BasicGraphicsScene *NodeGraphicsObject::nodeScene() const
{
    return dynamic_cast<BasicGraphicsScene *>(scene());
}

void NodeGraphicsObject::updateQWidgetEmbedPos()
{
    if (_proxyWidget) {
        AbstractNodeGeometry &geometry = nodeScene()->nodeGeometry();
        _proxyWidget->setPos(geometry.widgetPosition(_nodeId));
    }
}

void NodeGraphicsObject::embedQWidget()
{
    AbstractNodeGeometry &geometry = nodeScene()->nodeGeometry();
    geometry.recomputeSize(_nodeId);

    if (auto w = _graphModel.nodeData(_nodeId, NodeRole::Widget).value<QWidget *>()) {
        _proxyWidget = new QGraphicsProxyWidget(this);

        _proxyWidget->setWidget(w);

        _proxyWidget->setPreferredWidth(5);

        geometry.recomputeSize(_nodeId);

        if (w->sizePolicy().verticalPolicy() & QSizePolicy::ExpandFlag) {
            unsigned int widgetHeight = geometry.size(_nodeId).height()
                                        - geometry.captionRect(_nodeId).height();

            // If the widget wants to use as much vertical space as possible, set
            // it to have the geom's equivalentWidgetHeight.
            _proxyWidget->setMinimumHeight(widgetHeight);
        }

        updateQWidgetEmbedPos();

        //update();

        _proxyWidget->setOpacity(1.0);
        _proxyWidget->setFlag(QGraphicsItem::ItemIgnoresParentOpacity);
    }
}

void NodeGraphicsObject::setLockedState()
{
    bool const modelLocked = _graphModel.nodeFlags(_nodeId).testFlag(NodeFlag::Locked);

    // The model lock and the group lock both write these flags. Set them in one place,
    // so that one lock does not undo the other.
    setFlag(QGraphicsItem::ItemIsMovable, !modelLocked);
    setFlag(QGraphicsItem::ItemIsSelectable, !modelLocked && !_locked);
    setFlag(QGraphicsItem::ItemIsFocusable, !_locked);
}

QRectF NodeGraphicsObject::boundingRect() const
{
    AbstractNodeGeometry &geometry = nodeScene()->nodeGeometry();
    return geometry.boundingRect(_nodeId);
    //return NodeGeometry(_nodeId, _graphModel, nodeScene()).boundingRect();
}

void NodeGraphicsObject::setGeometryChanged()
{
    prepareGeometryChange();
}

void NodeGraphicsObject::setNodeGroup(std::shared_ptr<NodeGroup> group)
{
    _nodeGroup = group;
}

void NodeGraphicsObject::moveConnections() const
{
    auto const &connected = _graphModel.allConnectionIds(_nodeId);

    for (auto &cnId : connected) {
        auto cgo = nodeScene()->connectionGraphicsObject(cnId);

        if (cgo)
            cgo->move();
    }
}

void NodeGraphicsObject::updateGroupGeometry() const
{
    // The box of the group contains this node, so it follows each change of the node area.
    if (auto group = _nodeGroup.lock())
        group->groupGraphicsObject().updateGeometry();
}

void NodeGraphicsObject::reactToConnection(ConnectionGraphicsObject const *cgo)
{
    _nodeState.storeConnectionForReaction(cgo);

    update();
}

void NodeGraphicsObject::paint(QPainter *painter, QStyleOptionGraphicsItem const *option, QWidget *)
{
    QString tooltip;
    QVariant var = _graphModel.nodeData(_nodeId, NodeRole::ValidationState);
    if (var.canConvert<NodeValidationState>()) {
        auto state = var.value<NodeValidationState>();
        if (state._state != NodeValidationState::State::Valid) {
            tooltip = state._stateMessage;
        }
    }
    setToolTip(tooltip);

    painter->setClipRect(option->exposedRect);

    nodeScene()->nodePainter().paint(painter, *this);
}

QVariant NodeGraphicsObject::itemChange(GraphicsItemChange change, const QVariant &value)
{
    if (change == ItemScenePositionHasChanged && scene()) {
        moveConnections();
        updateGroupGeometry();
    }

    return QGraphicsObject::itemChange(change, value);
}

void NodeGraphicsObject::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    // Position updates from setup or undo must not count as a drag.
    nodeScene()->_nodeDrag = false;

    // A new press starts a new drag. Its moves must not merge into an earlier undo step.
    MoveNodeCommand::beginMove();

    if (_graphModel.nodeFlags(_nodeId) & NodeFlag::Locked) {
        return;
    }

    if (_locked) {
        nodeScene()->clearSelection();
        return;
    }

    AbstractNodeGeometry &geometry = nodeScene()->nodeGeometry();

    for (PortType portToCheck : {PortType::In, PortType::Out}) {
        QPointF nodeCoord = sceneTransform().inverted().map(event->scenePos());

        PortIndex const portIndex = geometry.checkPortHit(_nodeId, portToCheck, nodeCoord);

        if (portIndex == InvalidPortIndex)
            continue;

        auto const &connected = _graphModel.connections(_nodeId, portToCheck, portIndex);

        // Start dragging existing connection.
        if (!connected.empty() && portToCheck == PortType::In) {
            auto const &cnId = *connected.begin();

            // Need ConnectionGraphicsObject

            NodeConnectionInteraction interaction(*this,
                                                  *nodeScene()->connectionGraphicsObject(cnId),
                                                  *nodeScene());

            if (_graphModel.detachPossible(cnId))
                interaction.disconnect(portToCheck);
        } else // initialize new Connection
        {
            if (portToCheck == PortType::Out) {
                auto const outPolicy = _graphModel
                                           .portData(_nodeId,
                                                     portToCheck,
                                                     portIndex,
                                                     PortRole::ConnectionPolicyRole)
                                           .value<ConnectionPolicy>();

                if (!connected.empty() && outPolicy == ConnectionPolicy::One) {
                    for (auto &cnId : connected) {
                        _graphModel.deleteConnection(cnId);
                    }
                }
            } // if port == out

            ConnectionId const incompleteConnectionId = makeIncompleteConnectionId(_nodeId,
                                                                                   portToCheck,
                                                                                   portIndex);

            // From the moment of creation a draft connection
            // grabs the mouse events and waits for the mouse button release
            nodeScene()->makeDraftConnection(incompleteConnectionId);
        }
    }

    if (_graphModel.nodeFlags(_nodeId) & NodeFlag::Resizable) {
        auto pos = event->pos();
        bool const hit = geometry.resizeHandleRect(_nodeId).contains(QPoint(pos.x(), pos.y()));
        _nodeState.setResizing(hit);
    }

    QGraphicsObject::mousePressEvent(event);

    if (isSelected()) {
        Q_EMIT nodeScene()->nodeSelected(_nodeId);
    }
}

void NodeGraphicsObject::mouseMoveEvent(QGraphicsSceneMouseEvent *event)
{
    // Deselect all other items after this one is selected.
    // Unless we press a CTRL button to add the item to the selected group before
    // starting moving.
    if (!isSelected()) {
        if (!event->modifiers().testFlag(Qt::ControlModifier))
            scene()->clearSelection();

        setSelected(true);
    }

    if (_nodeState.resizing()) {
        auto diff = event->pos() - event->lastPos();

        if (auto w = _graphModel.nodeData<QWidget *>(_nodeId, NodeRole::Widget)) {
            prepareGeometryChange();

            auto oldSize = w->size();

            oldSize += QSize(diff.x(), diff.y());

            w->resize(oldSize);

            AbstractNodeGeometry &geometry = nodeScene()->nodeGeometry();

            // Passes the new size to the model.
            geometry.recomputeSize(_nodeId);

            update();

            moveConnections();
            updateGroupGeometry();

            event->accept();
        }
    } else {
        if (event->lastPos() != event->pos()) {
            auto diff = event->pos() - event->lastPos();

            // The model moves the nodes, the scene follows its signals.
            // itemChange() then moves the connections of each moved node.
            nodeScene()->undoStack().push(new MoveNodeCommand(nodeScene(), diff));

            if (nodeScene()->groupingEnabled()) {
                if (auto nodeGroup = _nodeGroup.lock(); nodeGroup) {
                    nodeGroup->groupGraphicsObject().moveConnections();
                } else {
                    // _originalGroupSize is the box before it grew to show this node.
                    if (_possibleGroup) {
                        if (!boundingRect().intersects(mapRectFromScene(_originalGroupSize))) {
                            _possibleGroup->unsetPossibleChild();
                            _possibleGroup = nullptr;
                            _originalGroupSize = QRectF();
                        }
                    } else {
                        for (QGraphicsItem *item : collidingItems()) {
                            auto ggo = qgraphicsitem_cast<GroupGraphicsObject *>(item);
                            if (ggo && !ggo->locked()) {
                                _possibleGroup = ggo;
                                _originalGroupSize = ggo->mapRectToScene(ggo->rect());
                                ggo->setPossibleChild(this);
                                break;
                            }
                        }
                    }
                }
            }
        }
        event->ignore();
    }

    QRectF r = nodeScene()->sceneRect();

    r = r.united(mapToScene(boundingRect()).boundingRect());

    nodeScene()->setSceneRect(r);
}

void NodeGraphicsObject::mouseReleaseEvent(QGraphicsSceneMouseEvent *event)
{
    _nodeState.setResizing(false);

    QGraphicsObject::mouseReleaseEvent(event);

    // position connections precisely after fast node move
    moveConnections();

    if (_possibleGroup) {
        if (nodeScene()->groupingEnabled() && _nodeGroup.expired())
            nodeScene()->addNodeToGroup(_nodeId, _possibleGroup->group().id());
        _possibleGroup->unsetPossibleChild();
        _possibleGroup = nullptr;
        _originalGroupSize = QRectF();
    }

    nodeScene()->nodeClicked(_nodeId);
}

void NodeGraphicsObject::hoverEnterEvent(QGraphicsSceneHoverEvent *event)
{
    // bring all the colliding nodes to background
    // Only raised items change. Check the z value before the collision test.
    // A collision test with a connection builds its stroke, and connections are not raised.
    QList<QGraphicsItem *> const items = scene()->items();

    for (QGraphicsItem *item : items) {
        if (item == this || item->zValue() <= 0.0)
            continue;

        if (qgraphicsitem_cast<GroupGraphicsObject *>(item))
            continue;

        if (collidesWithItem(item))
            item->setZValue(0.0);
    }

    // bring this node forward
    setZValue(1.0);

    _nodeState.setHovered(true);

    update();

    Q_EMIT nodeScene()->nodeHovered(_nodeId, event->screenPos());

    event->accept();
}

void NodeGraphicsObject::hoverLeaveEvent(QGraphicsSceneHoverEvent *event)
{
    _nodeState.setHovered(false);

    setZValue(0.0);

    update();

    Q_EMIT nodeScene()->nodeHoverLeft(_nodeId);

    event->accept();
}

void NodeGraphicsObject::hoverMoveEvent(QGraphicsSceneHoverEvent *event)
{
    auto pos = event->pos();

    //NodeGeometry geometry(_nodeId, _graphModel, nodeScene());
    AbstractNodeGeometry &geometry = nodeScene()->nodeGeometry();

    if ((_graphModel.nodeFlags(_nodeId) & NodeFlag::Resizable)
        && geometry.resizeHandleRect(_nodeId).contains(QPoint(pos.x(), pos.y()))) {
        setCursor(QCursor(Qt::SizeFDiagCursor));
    } else {
        setCursor(QCursor());
    }

    event->accept();
}

void NodeGraphicsObject::mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event)
{
    QGraphicsItem::mouseDoubleClickEvent(event);

    Q_EMIT nodeScene()->nodeDoubleClicked(_nodeId);
}

void NodeGraphicsObject::contextMenuEvent(QGraphicsSceneContextMenuEvent *event)
{
    Q_EMIT nodeScene()->nodeContextMenu(_nodeId, mapToScene(event->pos()));
}

void NodeGraphicsObject::lock(bool locked)
{
    _locked = locked;

    setLockedState();
}

QJsonObject NodeGraphicsObject::save() const
{
    QJsonObject nodeJson = _graphModel.saveNode(_nodeId);
    if (nodeJson.isEmpty()) {
        nodeJson["id"] = QString::number(_nodeId);
        QJsonObject obj;
        obj["x"] = pos().x();
        obj["y"] = pos().y();
        nodeJson["position"] = obj;
    }

    return nodeJson;
}
} // namespace QtNodes

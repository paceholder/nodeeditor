#include "GraphicsView.hpp"

#include "AbstractConnectionPainter.hpp"
#include "AbstractNodePainter.hpp"
#include "BasicGraphicsScene.hpp"
#include "ConnectionGraphicsObject.hpp"
#include "Definitions.hpp"
#include "DataFlowGraphModel.hpp"
#include "Definitions.hpp"
#include "GroupGraphicsObject.hpp"
#include "NodeDelegateModel.hpp"
#include "NodeGraphicsObject.hpp"
#include "StyleCollection.hpp"
#include "UndoCommands.hpp"

#include <QtWidgets/QLineEdit>

#include <QtWidgets/QGraphicsProxyWidget>
#include <QtWidgets/QGraphicsScene>

#include <QtGui/QBrush>
#include <QtGui/QPainter>
#include <QtGui/QPen>

#include <QtWidgets/QMenu>

#include <QtCore/QDebug>
#include <QtCore/QPointF>
#include <QtCore/QRectF>

#include <QtOpenGL>
#include <QtWidgets>

#include <cmath>

using QtNodes::BasicGraphicsScene;
using QtNodes::ConnectionGraphicsObject;
using QtNodes::DataFlowGraphModel;
using QtNodes::DetailLevel;
using QtNodes::GraphicsView;
using QtNodes::GroupGraphicsObject;
using QtNodes::NodeDelegateModel;
using QtNodes::NodeGraphicsObject;

GraphicsView::GraphicsView(QWidget *parent)
    : QGraphicsView(parent)
    , _clearSelectionAction(Q_NULLPTR)
    , _deleteSelectionAction(Q_NULLPTR)
    , _cutSelectionAction(Q_NULLPTR)
    , _duplicateSelectionAction(Q_NULLPTR)
    , _copySelectionAction(Q_NULLPTR)
    , _pasteAction(Q_NULLPTR)
    , _groupSelectionAction(Q_NULLPTR)
{
    setDragMode(QGraphicsView::ScrollHandDrag);
    setRenderHint(QPainter::Antialiasing);

    auto const &flowViewStyle = StyleCollection::flowViewStyle();

    setBackgroundBrush(flowViewStyle.BackgroundColor);

    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);

    setCacheMode(QGraphicsView::CacheBackground);
    setViewportUpdateMode(QGraphicsView::BoundingRectViewportUpdate);

    setScaleRange(0.3, 2);

    // Sets the scene rect to its maximum possible ranges to avoid autu scene range
    // re-calculation when expanding the all QGraphicsItems common rect.
    int maxSize = 32767;
    setSceneRect(-maxSize, -maxSize, (maxSize * 2), (maxSize * 2));
}

GraphicsView::GraphicsView(BasicGraphicsScene *scene, QWidget *parent)
    : GraphicsView(parent)
{
    setScene(scene);
}

GraphicsView::~GraphicsView()
{
    // The label editor is a child. It loses focus while the window of the view closes, and its
    // handler uses members of the view. Delete it here, while the view is complete.
    delete _labelEdit;
}

QAction *GraphicsView::clearSelectionAction() const
{
    return _clearSelectionAction;
}

QAction *GraphicsView::deleteSelectionAction() const
{
    return _deleteSelectionAction;
}

namespace {

// The undo and redo actions have no member pointer. Find the ones of the previous scene by name.
QString const undoActionName = QStringLiteral("QtNodesUndoAction");
QString const redoActionName = QStringLiteral("QtNodesRedoAction");

} // namespace

void GraphicsView::setScene(BasicGraphicsScene *scene)
{
    if (QGraphicsScene *previous = QGraphicsView::scene())
        disconnect(previous, &QGraphicsScene::changed, this, nullptr);

    QGraphicsView::setScene(scene);

    // Draw the minimal picture again after any change in the scene.
    _minimalPictureValid = false;
    if (scene) {
        connect(scene, &QGraphicsScene::changed, this, [this]() {
            if (_detailLevel != DetailLevel::Full) {
                _minimalPictureValid = false;
                viewport()->update();
            }
        });
    }

    for (QString const &name : {undoActionName, redoActionName}) {
        qDeleteAll(findChildren<QAction *>(name, Qt::FindDirectChildrenOnly));
    }

    if (!scene) {
        // Clear actions.
        delete _clearSelectionAction;
        delete _deleteSelectionAction;
        delete _cutSelectionAction;
        delete _duplicateSelectionAction;
        delete _copySelectionAction;
        delete _pasteAction;
        delete _groupSelectionAction;
        _clearSelectionAction = nullptr;
        _deleteSelectionAction = nullptr;
        _cutSelectionAction = nullptr;
        _duplicateSelectionAction = nullptr;
        _copySelectionAction = nullptr;
        _pasteAction = nullptr;
        _groupSelectionAction = nullptr;
        return;
    }

    {
        // setup actions
        delete _clearSelectionAction;
        _clearSelectionAction = new QAction(QStringLiteral("Clear Selection"), this);
        _clearSelectionAction->setShortcut(Qt::Key_Escape);

        connect(_clearSelectionAction, &QAction::triggered, scene, &QGraphicsScene::clearSelection);

        addAction(_clearSelectionAction);
    }

    {
        delete _deleteSelectionAction;
        _deleteSelectionAction = new QAction(QStringLiteral("Delete Selection"), this);
        _deleteSelectionAction->setShortcutContext(Qt::ShortcutContext::WidgetShortcut);
        _deleteSelectionAction->setShortcut(QKeySequence(QKeySequence::Delete));
        _deleteSelectionAction->setAutoRepeat(false);
        connect(_deleteSelectionAction,
                &QAction::triggered,
                this,
                &GraphicsView::onDeleteSelectedObjects);

        addAction(_deleteSelectionAction);
    }

    {
        delete _cutSelectionAction;
        _cutSelectionAction = new QAction(QStringLiteral("Cut Selection"), this);
        _cutSelectionAction->setShortcutContext(Qt::ShortcutContext::WidgetShortcut);
        _cutSelectionAction->setShortcut(QKeySequence(QKeySequence::Cut));
        _cutSelectionAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_X));
        _cutSelectionAction->setAutoRepeat(false);
        connect(_cutSelectionAction, &QAction::triggered, [this] {
            onCopySelectedObjects();
            onDeleteSelectedObjects();
        });

        addAction(_cutSelectionAction);
    }

    {
        delete _duplicateSelectionAction;
        _duplicateSelectionAction = new QAction(QStringLiteral("Duplicate Selection"), this);
        _duplicateSelectionAction->setShortcutContext(Qt::ShortcutContext::WidgetShortcut);
        _duplicateSelectionAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_D));
        _duplicateSelectionAction->setAutoRepeat(false);
        connect(_duplicateSelectionAction,
                &QAction::triggered,
                this,
                &GraphicsView::onDuplicateSelectedObjects);

        addAction(_duplicateSelectionAction);
    }

    {
        delete _copySelectionAction;
        _copySelectionAction = new QAction(QStringLiteral("Copy Selection"), this);
        _copySelectionAction->setShortcutContext(Qt::ShortcutContext::WidgetShortcut);
        _copySelectionAction->setShortcut(QKeySequence(QKeySequence::Copy));
        _copySelectionAction->setAutoRepeat(false);
        connect(_copySelectionAction,
                &QAction::triggered,
                this,
                &GraphicsView::onCopySelectedObjects);

        addAction(_copySelectionAction);
    }

    {
        delete _pasteAction;
        _pasteAction = new QAction(QStringLiteral("Paste Selection"), this);
        _pasteAction->setShortcutContext(Qt::ShortcutContext::WidgetShortcut);
        _pasteAction->setShortcut(QKeySequence(QKeySequence::Paste));
        _pasteAction->setAutoRepeat(false);
        connect(_pasteAction, &QAction::triggered, this, &GraphicsView::onPasteObjects);

        addAction(_pasteAction);
    }

    {
        delete _groupSelectionAction;
        _groupSelectionAction = new QAction(QStringLiteral("Group Selection"), this);
        _groupSelectionAction->setShortcutContext(Qt::ShortcutContext::WidgetShortcut);
        _groupSelectionAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_G));
        _groupSelectionAction->setAutoRepeat(false);
        connect(_groupSelectionAction,
                &QAction::triggered,
                this,
                &GraphicsView::onGroupSelectedObjects);

        addAction(_groupSelectionAction);
    }

    auto undoAction = scene->undoStack().createUndoAction(this, tr("&Undo"));
    undoAction->setObjectName(undoActionName);
    undoAction->setShortcuts(QKeySequence::Undo);
    addAction(undoAction);

    auto redoAction = scene->undoStack().createRedoAction(this, tr("&Redo"));
    redoAction->setObjectName(redoActionName);
    redoAction->setShortcuts(QKeySequence::Redo);
    addAction(redoAction);
}

void GraphicsView::centerScene()
{
    if (scene()) {
        scene()->setSceneRect(QRectF());

        QRectF sceneRect = scene()->sceneRect();

        if (sceneRect.width() > this->rect().width() || sceneRect.height() > this->rect().height()) {
            fitInView(sceneRect, Qt::KeepAspectRatio);
        }

        centerOn(sceneRect.center());
    }
}

void GraphicsView::contextMenuEvent(QContextMenuEvent *event)
{
    QGraphicsView::contextMenuEvent(event);

    // A click on an embedded widget goes to the widget. The node menu is not
    // shown over it. A widget without its own menu shows no menu.
    if (qgraphicsitem_cast<QGraphicsProxyWidget *>(itemAt(event->pos()))) {
        return;
    }

    QMenu *menu = nullptr;
    const QPointF scenePos = mapToScene(event->pos());

    auto clickedItems = items(event->pos());

    for (QGraphicsItem *item : clickedItems) {
        if (auto *nodeItem = qgraphicsitem_cast<NodeGraphicsObject *>(item)) {
            // The scene may return no menu. Then nothing is shown.
            menu = nodeScene()->createNodeMenu(nodeItem->nodeId(), scenePos);
            if (!menu)
                return;
            break;
        }

        if (auto *groupItem = qgraphicsitem_cast<GroupGraphicsObject *>(item)) {
            menu = nodeScene()->createGroupMenu(scenePos, groupItem);
            break;
        }
    }

    if (!menu) {
        if (!clickedItems.empty()) {
            menu = nodeScene()->createStdMenu(scenePos);
        } else {
            menu = nodeScene()->createSceneMenu(scenePos);
        }
    }

    if (menu) {
        menu->exec(event->globalPos());
    }

    return;
}

void GraphicsView::wheelEvent(QWheelEvent *event)
{
    QPoint delta = event->angleDelta();

    if (delta.y() == 0) {
        event->ignore();
        return;
    }

    double const d = delta.y() / std::abs(delta.y());

    if (d > 0.0)
        scaleUp();
    else
        scaleDown();
}

double GraphicsView::getScale() const
{
    return transform().m11();
}

void GraphicsView::setScaleRange(double minimum, double maximum)
{
    if (maximum < minimum)
        std::swap(minimum, maximum);
    minimum = std::max(0.0, minimum);
    maximum = std::max(0.0, maximum);

    _scaleRange = {minimum, maximum};

    setupScale(transform().m11());
}

void GraphicsView::setScaleRange(ScaleRange range)
{
    setScaleRange(range.minimum, range.maximum);
}

void GraphicsView::scaleUp()
{
    double const step = 1.2;
    double const factor = std::pow(step, 1.0);

    if (_scaleRange.maximum > 0) {
        QTransform t = transform();
        t.scale(factor, factor);
        if (t.m11() >= _scaleRange.maximum) {
            setupScale(t.m11());
            return;
        }
    }

    scale(factor, factor);
    Q_EMIT scaleChanged(transform().m11());
}

void GraphicsView::scaleDown()
{
    double const step = 1.2;
    double const factor = std::pow(step, -1.0);

    if (_scaleRange.minimum > 0) {
        QTransform t = transform();
        t.scale(factor, factor);
        if (t.m11() <= _scaleRange.minimum) {
            setupScale(t.m11());
            return;
        }
    }

    scale(factor, factor);
    Q_EMIT scaleChanged(transform().m11());
}

void GraphicsView::setupScale(double scale)
{
    scale = std::max(_scaleRange.minimum, std::min(_scaleRange.maximum, scale));

    if (scale <= 0)
        return;

    if (scale == transform().m11())
        return;

    QTransform matrix;
    matrix.scale(scale, scale);
    setTransform(matrix, false);

    Q_EMIT scaleChanged(scale);
}

void GraphicsView::onDeleteSelectedObjects()
{
    if (!nodeScene())
        return;

    nodeScene()->undoStack().push(new DeleteCommand(nodeScene()));
}

void GraphicsView::onDuplicateSelectedObjects()
{
    if (!nodeScene())
        return;

    QPointF const pastePosition = scenePastePosition();

    nodeScene()->undoStack().push(new CopyCommand(nodeScene()));
    nodeScene()->undoStack().push(new PasteCommand(nodeScene(), pastePosition));
}

void GraphicsView::onGroupSelectedObjects()
{
    if (!nodeScene())
        return;

    nodeScene()->createGroupFromSelection();
}

void GraphicsView::onCopySelectedObjects()
{
    if (!nodeScene())
        return;

    nodeScene()->undoStack().push(new CopyCommand(nodeScene()));
}

void GraphicsView::onPasteObjects()
{
    if (!nodeScene())
        return;

    QPointF const pastePosition = scenePastePosition();
    nodeScene()->undoStack().push(new PasteCommand(nodeScene(), pastePosition));
}

void GraphicsView::keyPressEvent(QKeyEvent *event)
{
    // An embedded widget with the focus gets the key first. Backspace and Delete edit its text.
    if (auto *focusItem = scene() ? scene()->focusItem() : nullptr) {
        if (qgraphicsitem_cast<QGraphicsProxyWidget *>(focusItem)) {
            QGraphicsView::keyPressEvent(event);
            return;
        }
    }

    switch (event->key()) {
#ifdef Q_OS_MACOS
    case Qt::Key_Backspace:
#endif
    case Qt::Key_Delete: {
        onDeleteSelectedObjects();
        event->accept();
        return;
    }
    case Qt::Key_F2: {
        BasicGraphicsScene *sc = nodeScene();

        if (sc) {
            QList<QGraphicsItem *> items = sc->selectedItems();
            NodeGraphicsObject *ngo = nullptr;
            for (QGraphicsItem *it : items) {
                ngo = qgraphicsitem_cast<NodeGraphicsObject *>(it);

                if (ngo)
                    break;
            }

            if (ngo) {
                bool const labelEditable
                    = sc->graphModel().nodeData(ngo->nodeId(), NodeRole::LabelEditable).toBool();

                if (!labelEditable)
                    break;

                if (!_labelEdit) {
                    _labelEdit = new QLineEdit(this);
                    _labelEdit->setMaxLength(32);

                    connect(_labelEdit, &QLineEdit::editingFinished, [this]() {
                        if (_editingNodeId != InvalidNodeId) {
                            nodeScene()->graphModel().setNodeData(_editingNodeId,
                                                                  NodeRole::LabelVisible,
                                                                  true);
                            nodeScene()->graphModel().setNodeData(_editingNodeId,
                                                                  NodeRole::Label,
                                                                  _labelEdit->text());
                        }

                        _labelEdit->hide();
                        _editingNodeId = InvalidNodeId;
                    });
                }

                _editingNodeId = ngo->nodeId();

                sc->graphModel().setNodeData(_editingNodeId, NodeRole::LabelVisible, true);

                AbstractNodeGeometry &geom = sc->nodeGeometry();
                QSize sz = _labelEdit->sizeHint();

                // The editor covers the caption, like an in-place rename. The caption rect is
                // measured from the baseline, so its center is the center of the text.
                QPointF const captionPos = geom.captionPosition(_editingNodeId);
                QRectF const captionRect = geom.captionRect(_editingNodeId);
                QPointF const center = captionRect.isNull()
                                           ? captionPos - QPointF(0, sz.height() / 2.0)
                                           : captionPos + captionRect.center();
                QPointF scenePos = ngo->mapToScene(center);
                QPoint viewPos = mapFromScene(scenePos);
                _labelEdit->move(viewPos.x() - sz.width() / 2, viewPos.y() - sz.height() / 2);
                bool visible
                    = sc->graphModel().nodeData(_editingNodeId, NodeRole::LabelVisible).toBool();
                QString current
                    = sc->graphModel().nodeData(_editingNodeId, NodeRole::Label).toString();

                if (!visible && current.isEmpty())
                    _labelEdit->clear();
                else
                    _labelEdit->setText(current);
                _labelEdit->resize(sz);
                _labelEdit->show();
                _labelEdit->setFocus();
                return;
            }
        }
    }

    break;
    case Qt::Key_Shift:
        setDragMode(QGraphicsView::RubberBandDrag);
        break;

    default:
        break;
    }

    QGraphicsView::keyPressEvent(event);
}

void GraphicsView::keyReleaseEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Shift:
        setDragMode(QGraphicsView::ScrollHandDrag);
        break;

    default:
        break;
    }
    QGraphicsView::keyReleaseEvent(event);
}

void GraphicsView::mousePressEvent(QMouseEvent *event)
{
    // The view may miss the Shift release, for example when another widget has the focus.
    // The modifiers of the press are always right.
    bool const shift = (event->modifiers() & Qt::ShiftModifier) != 0;
    setDragMode(shift ? QGraphicsView::RubberBandDrag : QGraphicsView::ScrollHandDrag);

    QGraphicsView::mousePressEvent(event);
    if (event->button() == Qt::LeftButton) {
        _clickPos = mapToScene(event->pos());
    }
}

void GraphicsView::mouseMoveEvent(QMouseEvent *event)
{
    QGraphicsView::mouseMoveEvent(event);

    if (!scene())
        return;

    if (scene()->mouseGrabberItem() == nullptr && event->buttons() == Qt::LeftButton) {
        // Make sure shift is not being pressed
        if ((event->modifiers() & Qt::ShiftModifier) == 0) {
            QPointF difference = _clickPos - mapToScene(event->pos());
            setSceneRect(sceneRect().translated(difference.x(), difference.y()));
        }
    }
}

void GraphicsView::drawBackground(QPainter *painter, const QRectF &r)
{
    QGraphicsView::drawBackground(painter, r);

    auto drawGrid = [&](double gridStep) {
        QRect windowRect = rect();
        QPointF tl = mapToScene(windowRect.topLeft());
        QPointF br = mapToScene(windowRect.bottomRight());

        double left = std::floor(tl.x() / gridStep - 0.5);
        double right = std::floor(br.x() / gridStep + 1.0);
        double bottom = std::floor(tl.y() / gridStep - 0.5);
        double top = std::floor(br.y() / gridStep + 1.0);

        // vertical lines
        for (int xi = int(left); xi <= int(right); ++xi) {
            QLineF line(xi * gridStep, bottom * gridStep, xi * gridStep, top * gridStep);

            painter->drawLine(line);
        }

        // horizontal lines
        for (int yi = int(bottom); yi <= int(top); ++yi) {
            QLineF line(left * gridStep, yi * gridStep, right * gridStep, yi * gridStep);
            painter->drawLine(line);
        }
    };

    auto const &flowViewStyle = StyleCollection::flowViewStyle();

    QPen pfine(flowViewStyle.FineGridColor, 1.0);

    painter->setPen(pfine);
    drawGrid(15);

    QPen p(flowViewStyle.CoarseGridColor, 1.0);

    painter->setPen(p);
    drawGrid(150);
}

void GraphicsView::showEvent(QShowEvent *event)
{
    QGraphicsView::showEvent(event);

    centerScene();
}

namespace {

/// Draws the items for `DetailLevel::Minimal`. Calls the minimal functions of the painters.
void drawMinimal(QPainter *painter, BasicGraphicsScene &scene, QRectF const &exposed)
{
    auto const items = scene.items(exposed, Qt::IntersectsItemBoundingRect, Qt::AscendingOrder);
    for (QGraphicsItem const *item : items) {
        if (!item->isVisible())
            continue;

        painter->save();
        painter->setTransform(item->sceneTransform(), true);

        if (auto const *node = qgraphicsitem_cast<NodeGraphicsObject const *>(item))
            scene.nodePainter().paintMinimal(painter, *node);
        else if (auto const *connection = qgraphicsitem_cast<ConnectionGraphicsObject const *>(item))
            scene.connectionPainter().paintMinimal(painter, *connection);
        else if (auto const *group = qgraphicsitem_cast<GroupGraphicsObject const *>(item))
            painter->fillRect(group->rect(), group->fillColor());

        painter->restore();
    }
}

} // namespace

void GraphicsView::setDetailLevel(DetailLevel level)
{
    _detailLevel = level;
    _minimalPictureValid = false;
    viewport()->update();
}

void GraphicsView::paintEvent(QPaintEvent *event)
{
    if (_detailLevel == DetailLevel::Full || !nodeScene()) {
        QGraphicsView::paintEvent(event);
        return;
    }

    // The view draws the items itself. Qt's item painting would use the cached pictures of the
    // nodes, and a change would then reach only one of the views.
    QRect const area = viewport()->rect();
    qreal const ratio = viewport()->devicePixelRatioF();
    QTransform const transform = viewportTransform();

    if (!_minimalPictureValid || _minimalPictureTransform != transform
        || _minimalPicture.size() != area.size() * ratio) {
        _minimalPicture = QPixmap(area.size() * ratio);
        _minimalPicture.setDevicePixelRatio(ratio);
        _minimalPicture.fill(Qt::transparent);

        QPainter picturePainter(&_minimalPicture);
        picturePainter.setRenderHint(QPainter::Antialiasing);
        picturePainter.setTransform(transform);

        QRectF const visible = mapToScene(area).boundingRect();
        drawBackground(&picturePainter, visible);
        drawMinimal(&picturePainter, *nodeScene(), visible);

        _minimalPictureTransform = transform;
        _minimalPictureValid = true;
    }

    QPainter painter(viewport());
    painter.setClipRect(event->rect());
    painter.drawPixmap(0, 0, _minimalPicture);

    painter.setRenderHint(QPainter::Antialiasing);
    painter.setTransform(transform);
    drawForeground(&painter, mapToScene(event->rect()).boundingRect());
}

BasicGraphicsScene *GraphicsView::nodeScene()
{
    return dynamic_cast<BasicGraphicsScene *>(scene());
}

QPointF GraphicsView::scenePastePosition()
{
    QPoint origin = mapFromGlobal(QCursor::pos());

    QRect const viewRect = rect();
    if (!viewRect.contains(origin))
        origin = viewRect.center();

    return mapToScene(origin);
}

void GraphicsView::zoomFitAll()
{
    fitInView(scene()->itemsBoundingRect(), Qt::KeepAspectRatio);
}

void GraphicsView::zoomFitSelected()
{
    if (scene()->selectedItems().count() > 0) {
        QRectF unitedBoundingRect{};

        for (QGraphicsItem *item : scene()->selectedItems()) {
            unitedBoundingRect = unitedBoundingRect.united(
                item->mapRectToScene(item->boundingRect()));
        }

        fitInView(unitedBoundingRect, Qt::KeepAspectRatio);
    }
}

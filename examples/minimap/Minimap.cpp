#include "Minimap.hpp"

#include <QtNodes/AbstractGraphModel>
#include <QtNodes/BasicGraphicsScene>
#include <QtNodes/Definitions>

#include <QtGui/QContextMenuEvent>
#include <QtGui/QKeyEvent>
#include <QtGui/QMouseEvent>
#include <QtGui/QPainter>
#include <QtGui/QWheelEvent>
#include <QtWidgets/QScrollBar>

#include <algorithm>

using QtNodes::AbstractGraphModel;
using QtNodes::DetailLevel;
using QtNodes::GraphicsView;
using QtNodes::NodeId;
using QtNodes::NodeRole;

namespace {

constexpr int Width = 200;
constexpr int DistanceToCorner = 12;
/// The part of the minimap that stays free around the graph.
constexpr double Margin = 0.06;

QColor const FrameColor(255, 165, 0);

} // namespace

Minimap::Minimap(GraphicsView &mainView)
    : GraphicsView(mainView.getNodeScene(), &mainView)
    , _mainView(mainView)
{
    setDetailLevel(DetailLevel::Minimal);

    setFocusPolicy(Qt::NoFocus);
    setMouseTracking(true);
    setDragMode(QGraphicsView::NoDrag);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    // The frame is drawn over the scene. Draw all of the minimap again when it moves.
    setViewportUpdateMode(QGraphicsView::FullViewportUpdate);

    AbstractGraphModel const &model = _mainView.getNodeScene()->graphModel();

    connect(&model, &AbstractGraphModel::nodeCreated, this, &Minimap::fitGraph);
    connect(&model, &AbstractGraphModel::nodeDeleted, this, &Minimap::fitGraph);
    connect(&model, &AbstractGraphModel::nodeUpdated, this, &Minimap::fitGraph);
    connect(&model, &AbstractGraphModel::nodePositionUpdated, this, &Minimap::fitGraph);
    connect(&model, &AbstractGraphModel::modelReset, this, &Minimap::fitGraph);

    // A pan changes the values of the scroll bars. A zoom changes their ranges.
    for (QScrollBar *bar : {_mainView.horizontalScrollBar(), _mainView.verticalScrollBar()}) {
        connect(bar, &QScrollBar::valueChanged, this, &Minimap::fitGraph);
        connect(bar, &QScrollBar::rangeChanged, this, &Minimap::fitGraph);
    }

    _mainView.installEventFilter(this);
    placeInCorner();
}

bool Minimap::eventFilter(QObject *object, QEvent *event)
{
    if (object == &_mainView && event->type() == QEvent::Resize)
        placeInCorner();

    return GraphicsView::eventFilter(object, event);
}

void Minimap::placeInCorner()
{
    // The minimap has the shape of the main view.
    int const height = Width * _mainView.height() / std::max(1, _mainView.width());

    setGeometry(_mainView.width() - Width - DistanceToCorner,
                _mainView.height() - height - DistanceToCorner,
                Width,
                height);
    fitGraph();
}

QRectF Minimap::visibleArea() const
{
    return _mainView.mapToScene(_mainView.viewport()->rect()).boundingRect();
}

void Minimap::fitGraph()
{
    viewport()->update();

    if (_dragging)
        return;

    AbstractGraphModel const &model = _mainView.getNodeScene()->graphModel();

    QRectF area = visibleArea();
    for (NodeId const nodeId : model.allNodeIds()) {
        area |= QRectF(model.nodeData<QPointF>(nodeId, NodeRole::Position),
                       QSizeF(model.nodeData<QSize>(nodeId, NodeRole::Size)));
    }

    double const margin = Margin * std::max(area.width(), area.height());
    fitInView(area.adjusted(-margin, -margin, margin, margin), Qt::KeepAspectRatio);
}

void Minimap::showEvent(QShowEvent *event)
{
    // GraphicsView centers the scene here. The minimap fits the graph instead.
    QGraphicsView::showEvent(event);
    fitGraph();
}

void Minimap::drawBackground(QPainter *painter, QRectF const &rect)
{
    // No grid.
    QGraphicsView::drawBackground(painter, rect);
}

void Minimap::drawForeground(QPainter *painter, QRectF const &)
{
    // A cosmetic pen keeps its width at every zoom.
    QPen pen(FrameColor, 1.0);
    pen.setCosmetic(true);

    QColor fill = FrameColor;
    fill.setAlpha(40);

    painter->setPen(pen);
    painter->setBrush(fill);
    painter->drawRect(visibleArea());
}

void Minimap::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
        return;

    QPointF const scenePos = mapToScene(event->pos());
    QRectF const visible = visibleArea();

    _dragging = true;
    if (visible.contains(scenePos)) {
        _dragOffset = scenePos - visible.center();
    } else {
        _dragOffset = QPointF();
        _mainView.centerOn(scenePos);
    }
    viewport()->setCursor(Qt::ClosedHandCursor);
}

void Minimap::mouseMoveEvent(QMouseEvent *event)
{
    // The mouse can leave the minimap during a drag. The frame stays inside.
    QPoint const pos(qBound(0, event->pos().x(), viewport()->width()),
                     qBound(0, event->pos().y(), viewport()->height()));
    QPointF const scenePos = mapToScene(pos);

    if (_dragging) {
        _mainView.centerOn(scenePos - _dragOffset);
    } else {
        viewport()->setCursor(visibleArea().contains(scenePos) ? Qt::OpenHandCursor
                                                               : Qt::PointingHandCursor);
    }
}

void Minimap::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
        return;

    _dragging = false;
    viewport()->setCursor(Qt::OpenHandCursor);
    fitGraph();
}

void Minimap::mouseDoubleClickEvent(QMouseEvent *event)
{
    mousePressEvent(event);
}

void Minimap::contextMenuEvent(QContextMenuEvent *event)
{
    event->accept();
}

void Minimap::wheelEvent(QWheelEvent *event)
{
    // The wheel would zoom the minimap.
    event->accept();
}

void Minimap::keyPressEvent(QKeyEvent *event)
{
    // The keys of GraphicsView would edit the graph.
    event->ignore();
}

#pragma once

#include <QtNodes/GraphicsView>

#include <QtCore/QPointF>
#include <QtCore/QRectF>

/// A small view of the whole graph in the bottom right corner of a main view.
///
/// It shows the scene at the minimal detail level and does not let the user edit the graph. A
/// frame marks the area that the main view shows. Drag the frame to pan the main view, or press
/// outside the frame to move the main view there.
class Minimap : public QtNodes::GraphicsView
{
    Q_OBJECT

public:
    /// The main view must show a scene. It owns the minimap.
    explicit Minimap(QtNodes::GraphicsView &mainView);

protected:
    bool eventFilter(QObject *object, QEvent *event) override;

    void showEvent(QShowEvent *event) override;

    void drawBackground(QPainter *painter, QRectF const &rect) override;

    void drawForeground(QPainter *painter, QRectF const &rect) override;

    void mousePressEvent(QMouseEvent *event) override;

    void mouseMoveEvent(QMouseEvent *event) override;

    void mouseReleaseEvent(QMouseEvent *event) override;

    void mouseDoubleClickEvent(QMouseEvent *event) override;

    void contextMenuEvent(QContextMenuEvent *event) override;

    void wheelEvent(QWheelEvent *event) override;

    void keyPressEvent(QKeyEvent *event) override;

private:
    /// The part of the scene that the main view shows.
    QRectF visibleArea() const;

    /// Shows the nodes and the visible area together.
    void fitGraph();

    void placeInCorner();

private:
    QtNodes::GraphicsView &_mainView;

    /// The minimap does not move during a drag. The frame then stays under the mouse.
    bool _dragging = false;
    /// From the center of the frame to the mouse, in scene coordinates.
    QPointF _dragOffset;
};

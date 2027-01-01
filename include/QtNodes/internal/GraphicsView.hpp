#pragma once

#include <QtGui/QPixmap>
#include <QtGui/QTransform>
#include <QtWidgets/QGraphicsView>

#include "Definitions.hpp"
#include "Export.hpp"

class QLineEdit;

namespace QtNodes {

class BasicGraphicsScene;

/**
 * @brief A central view able to render objects from `BasicGraphicsScene`.
 */
class NODE_EDITOR_PUBLIC GraphicsView : public QGraphicsView
{
    Q_OBJECT
public:
    struct ScaleRange
    {
        double minimum = 0;
        double maximum = 0;
    };

public:
    GraphicsView(QWidget *parent = Q_NULLPTR);
    GraphicsView(BasicGraphicsScene *scene, QWidget *parent = Q_NULLPTR);

    ~GraphicsView() override;

    GraphicsView(const GraphicsView &) = delete;
    GraphicsView operator=(const GraphicsView &) = delete;

    QAction *clearSelectionAction() const;

    QAction *deleteSelectionAction() const;

    void setScene(BasicGraphicsScene *scene);

    void centerScene();

    /// @brief max=0/min=0 indicates infinite zoom in/out
    void setScaleRange(double minimum = 0, double maximum = 0);

    void setScaleRange(ScaleRange range);

    double getScale() const;

    /// Sets how much of the graph this view draws. Use `DetailLevel::Minimal` for a small view
    /// of a large graph, such as a minimap. The other views of the scene do not change.
    void setDetailLevel(DetailLevel level);

    DetailLevel detailLevel() const { return _detailLevel; }

    BasicGraphicsScene *getNodeScene() { return nodeScene(); }

public Q_SLOTS:
    void scaleUp();

    void scaleDown();

    void setupScale(double scale);

    virtual void onDeleteSelectedObjects();

    virtual void onDuplicateSelectedObjects();

    virtual void onCopySelectedObjects();

    /// Puts the selected nodes into a new group. Does nothing when grouping is disabled.
    virtual void onGroupSelectedObjects();

    virtual void onPasteObjects();

    void zoomFitAll();

    void zoomFitSelected();

Q_SIGNALS:
    void scaleChanged(double scale);

protected:
    void contextMenuEvent(QContextMenuEvent *event) override;

    void wheelEvent(QWheelEvent *event) override;

    void keyPressEvent(QKeyEvent *event) override;

    void keyReleaseEvent(QKeyEvent *event) override;

    void mousePressEvent(QMouseEvent *event) override;

    void mouseMoveEvent(QMouseEvent *event) override;

    void drawBackground(QPainter *painter, const QRectF &r) override;

    void showEvent(QShowEvent *event) override;

    void paintEvent(QPaintEvent *event) override;

protected:
    BasicGraphicsScene *nodeScene();

    /// Computes scene position for pasting the copied/duplicated node groups.
    QPointF scenePastePosition();

private:
    QAction *_clearSelectionAction = nullptr;
    QAction *_deleteSelectionAction = nullptr;
    QAction *_cutSelectionAction = nullptr;
    QAction *_duplicateSelectionAction = nullptr;
    QAction *_copySelectionAction = nullptr;
    QAction *_pasteAction = nullptr;
    QAction *_groupSelectionAction = nullptr;

    QPointF _clickPos;
    ScaleRange _scaleRange;
    DetailLevel _detailLevel = DetailLevel::Full;

    /// The graph at `DetailLevel::Minimal`. Qt caches only items, and this level does not paint
    /// the items. The frame of a minimap and other foreground are drawn over it.
    QPixmap _minimalPicture;
    QTransform _minimalPictureTransform;
    bool _minimalPictureValid = false;

    QLineEdit *_labelEdit = nullptr;
    NodeId _editingNodeId = InvalidNodeId;
};
} // namespace QtNodes

#include "LucideIcons.hpp"

#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtGui/QPen>

namespace QtNodes {
namespace lucide {

namespace {

// Lucide draws on a 24 by 24 grid with round caps and round joins.
constexpr double kGrid = 24.0;

class Grid
{
public:
    Grid(QPainter *painter, QRectF const &rect, QColor const &color, double stroke)
        : _painter(painter)
        , _origin(rect.topLeft())
        , _scale(rect.width() / kGrid)
    {
        _painter->save();
        _painter->setRenderHint(QPainter::Antialiasing);
        _painter->setBrush(Qt::NoBrush);
        _painter->setPen(QPen(color, stroke * _scale, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    }

    ~Grid() { _painter->restore(); }

    QPointF point(double x, double y) const { return _origin + QPointF(x, y) * _scale; }

    QRectF rect(double x, double y, double w, double h) const
    {
        return QRectF(point(x, y), QSizeF(w, h) * _scale);
    }

    double scale() const { return _scale; }

private:
    QPainter *_painter;
    QPointF _origin;
    double _scale;
};

} // namespace

void paintLock(QPainter *painter,
               QRectF const &rect,
               bool locked,
               QColor const &color,
               double stroke)
{
    Grid g(painter, rect, color, stroke);

    // <rect width="18" height="11" x="3" y="11" rx="2" ry="2" />
    painter->drawRoundedRect(g.rect(3, 11, 18, 11), 2.0 * g.scale(), 2.0 * g.scale());

    // lock:      <path d="M7 11V7a5 5 0 0 1 10 0v4" />
    // lock-open: <path d="M7 11V7a5 5 0 0 1 9.9-1" />
    // Both arcs have the center (12, 7) and the radius 5. The open one ends at (16.9, 6).
    double const endAngle = locked ? 0.0 : 11.5;

    QPainterPath shackle;
    shackle.moveTo(g.point(7, 11));
    shackle.lineTo(g.point(7, 7));
    shackle.arcTo(g.rect(7, 2, 10, 10), 180.0, endAngle - 180.0);
    if (locked)
        shackle.lineTo(g.point(17, 11));
    painter->drawPath(shackle);
}

void paintHandleBottomRight(QPainter *painter,
                            QRectF const &rect,
                            QColor const &color,
                            double stroke)
{
    Grid g(painter, rect, color, stroke);

    // <path d="M21 8 8 21" />
    painter->drawLine(g.point(21, 8), g.point(8, 21));
    // <path d="m21 15-6 6" />
    painter->drawLine(g.point(21, 15), g.point(15, 21));
}

} // namespace lucide
} // namespace QtNodes

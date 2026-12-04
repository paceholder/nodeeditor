#pragma once

#include <QtCore/QRectF>
#include <QtGui/QColor>

class QPainter;

namespace QtNodes {

/// Icons from Lucide (https://lucide.dev, ISC license, see resources/lucide/LICENSE).
/// The shapes are the paths of the SVG files, drawn with QPainter. The icons stay sharp at
/// any zoom and take their color from the caller. Each icon fills the square `rect`.
/// `stroke` is the line width in units of the 24 by 24 grid. Lucide uses 2. A small icon
/// looks lighter with a smaller value.
namespace lucide {

/// `lock` and `lock-open`.
void paintLock(QPainter *painter,
               QRectF const &rect,
               bool locked,
               QColor const &color,
               double stroke = 2.0);

/// `handle-bottom-right`.
void paintHandleBottomRight(QPainter *painter,
                            QRectF const &rect,
                            QColor const &color,
                            double stroke = 2.0);

} // namespace lucide
} // namespace QtNodes

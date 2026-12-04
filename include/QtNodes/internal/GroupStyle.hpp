#pragma once

#include <QtGui/QColor>

#include "Export.hpp"
#include "Style.hpp"

namespace QtNodes {

/// Colors and line widths of a node group. The default values match `NodeStyle`.
/// A group copies the style when it is created. A later `StyleCollection::setGroupStyle()`
/// does not change groups that already exist.
class NODE_EDITOR_PUBLIC GroupStyle : public Style
{
public:
    GroupStyle();

    GroupStyle(QString jsonText);

    GroupStyle(QJsonObject const &json);

    virtual ~GroupStyle() = default;

public:
    static void setGroupStyle(QString jsonText);

public:
    /// Keys that the JSON does not contain keep their current value.
    void loadJson(QJsonObject const &json) override;

    QJsonObject toJson() const override;

public:
    QColor FillColor{255, 255, 255, 16};
    QColor HoveredFillColor{255, 255, 255, 28};
    QColor LockedFillColor{255, 255, 255, 36};
    QColor LockedHoveredFillColor{255, 255, 255, 48};

    QColor NormalBoundaryColor{140, 140, 140};
    QColor SelectedBoundaryColor{255, 165, 0};

    /// Color of the group name.
    QColor FontColor{220, 220, 220};

    float PenWidth{1.0f};
    float HoveredPenWidth{1.5f};

    float CornerRadius{3.0f};
};
} // namespace QtNodes

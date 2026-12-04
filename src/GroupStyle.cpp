#include "GroupStyle.hpp"

#include "StyleCollection.hpp"

#include <QtCore/QJsonArray>
#include <QtCore/QJsonObject>

using QtNodes::GroupStyle;

inline void initResources()
{
    Q_INIT_RESOURCE(resources);
}

namespace {

// Colors are written as "#AARRGGBB", because the fill of a group is translucent.
// The JSON may also hold [r, g, b] or [r, g, b, a], or any name that QColor knows.
// A value that does not make a valid color, such as 300 or -1, keeps the fallback.
QColor colorFromJson(QJsonValue const &value, QColor const &fallback)
{
    if (value.isArray()) {
        QJsonArray const a = value.toArray();
        if (a.size() < 3)
            return fallback;
        QColor const color(a[0].toInt(),
                           a[1].toInt(),
                           a[2].toInt(),
                           a.size() > 3 ? a[3].toInt() : 255);
        return color.isValid() ? color : fallback;
    }
    QColor const color(value.toString());
    return color.isValid() ? color : fallback;
}

} // namespace

#define GROUP_STYLE_READ_COLOR(values, variable) \
    if (values.contains(#variable)) \
        variable = colorFromJson(values[#variable], variable);

#define GROUP_STYLE_READ_FLOAT(values, variable) \
    if (values.contains(#variable)) \
        variable = values[#variable].toDouble();

#define GROUP_STYLE_WRITE_COLOR(values, variable) \
    values[#variable] = variable.name(QColor::HexArgb);

#define GROUP_STYLE_WRITE_FLOAT(values, variable) values[#variable] = variable;

GroupStyle::GroupStyle()
{
    // See NodeStyle::NodeStyle() for why the resources are initialized here.
    initResources();

    loadJsonFile(":DefaultStyle.json");
}

GroupStyle::GroupStyle(QString jsonText)
{
    loadJsonText(jsonText);
}

GroupStyle::GroupStyle(QJsonObject const &json)
{
    loadJson(json);
}

void GroupStyle::setGroupStyle(QString jsonText)
{
    GroupStyle style(jsonText);

    StyleCollection::setGroupStyle(style);
}

void GroupStyle::loadJson(QJsonObject const &json)
{
    QJsonObject const obj = json["GroupStyle"].toObject();

    GROUP_STYLE_READ_COLOR(obj, FillColor);
    GROUP_STYLE_READ_COLOR(obj, HoveredFillColor);
    GROUP_STYLE_READ_COLOR(obj, LockedFillColor);
    GROUP_STYLE_READ_COLOR(obj, LockedHoveredFillColor);
    GROUP_STYLE_READ_COLOR(obj, NormalBoundaryColor);
    GROUP_STYLE_READ_COLOR(obj, SelectedBoundaryColor);
    GROUP_STYLE_READ_COLOR(obj, FontColor);

    GROUP_STYLE_READ_FLOAT(obj, PenWidth);
    GROUP_STYLE_READ_FLOAT(obj, HoveredPenWidth);
    GROUP_STYLE_READ_FLOAT(obj, CornerRadius);
}

QJsonObject GroupStyle::toJson() const
{
    QJsonObject obj;

    GROUP_STYLE_WRITE_COLOR(obj, FillColor);
    GROUP_STYLE_WRITE_COLOR(obj, HoveredFillColor);
    GROUP_STYLE_WRITE_COLOR(obj, LockedFillColor);
    GROUP_STYLE_WRITE_COLOR(obj, LockedHoveredFillColor);
    GROUP_STYLE_WRITE_COLOR(obj, NormalBoundaryColor);
    GROUP_STYLE_WRITE_COLOR(obj, SelectedBoundaryColor);
    GROUP_STYLE_WRITE_COLOR(obj, FontColor);

    GROUP_STYLE_WRITE_FLOAT(obj, PenWidth);
    GROUP_STYLE_WRITE_FLOAT(obj, HoveredPenWidth);
    GROUP_STYLE_WRITE_FLOAT(obj, CornerRadius);

    QJsonObject root;
    root["GroupStyle"] = obj;

    return root;
}

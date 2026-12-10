#include "GroupStyle.hpp"

#include "StyleCollection.hpp"
#include "StyleJson.hpp"

#include <QtCore/QJsonObject>

using QtNodes::GroupStyle;

inline void initResources()
{
    Q_INIT_RESOURCE(resources);
}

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
    using namespace styleJson;

    QJsonObject const obj = json["GroupStyle"].toObject();
    IfAbsent const ifAbsent = IfAbsent::KeepCurrent;

    STYLE_READ_COLOR(obj, FillColor, ifAbsent);
    STYLE_READ_COLOR(obj, HoveredFillColor, ifAbsent);
    STYLE_READ_COLOR(obj, LockedFillColor, ifAbsent);
    STYLE_READ_COLOR(obj, LockedHoveredFillColor, ifAbsent);
    STYLE_READ_COLOR(obj, NormalBoundaryColor, ifAbsent);
    STYLE_READ_COLOR(obj, SelectedBoundaryColor, ifAbsent);
    STYLE_READ_COLOR(obj, FontColor, ifAbsent);

    STYLE_READ_FLOAT(obj, PenWidth, ifAbsent);
    STYLE_READ_FLOAT(obj, HoveredPenWidth, ifAbsent);
    STYLE_READ_FLOAT(obj, CornerRadius, ifAbsent);
}

QJsonObject GroupStyle::toJson() const
{
    QJsonObject obj;

    STYLE_WRITE_COLOR(obj, FillColor);
    STYLE_WRITE_COLOR(obj, HoveredFillColor);
    STYLE_WRITE_COLOR(obj, LockedFillColor);
    STYLE_WRITE_COLOR(obj, LockedHoveredFillColor);
    STYLE_WRITE_COLOR(obj, NormalBoundaryColor);
    STYLE_WRITE_COLOR(obj, SelectedBoundaryColor);
    STYLE_WRITE_COLOR(obj, FontColor);

    STYLE_WRITE_FLOAT(obj, PenWidth);
    STYLE_WRITE_FLOAT(obj, HoveredPenWidth);
    STYLE_WRITE_FLOAT(obj, CornerRadius);

    QJsonObject root;
    root["GroupStyle"] = obj;

    return root;
}

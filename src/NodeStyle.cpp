#include "NodeStyle.hpp"

#include "StyleCollection.hpp"
#include "StyleJson.hpp"

#include <QtCore/QJsonObject>

using QtNodes::NodeStyle;

inline void initResources()
{
    Q_INIT_RESOURCE(resources);
}

NodeStyle::NodeStyle()
{
    // Explicit resources inialization for preventing the static initialization
    // order fiasco: https://isocpp.org/wiki/faq/ctors#static-init-order
    initResources();

    // Initialize status icons after resources are loaded
    statusUpdated = QIcon(":/status_icons/updated.svg");
    statusProcessing = QIcon(":/status_icons/processing.svg");
    statusPending = QIcon(":/status_icons/pending.svg");
    statusInvalid = QIcon(":/status_icons/failed.svg");
    statusEmpty = QIcon(":/status_icons/empty.svg");
    statusPartial = QIcon(":/status_icons/partial.svg");

    // This configuration is stored inside the compiled unit and is loaded statically
    loadJsonFile(":DefaultStyle.json");
}

NodeStyle::NodeStyle(QString jsonText)
{
    loadJsonText(jsonText);
}

NodeStyle::NodeStyle(QJsonObject const &json)
{
    loadJson(json);
}

void NodeStyle::setNodeStyle(QString jsonText)
{
    NodeStyle style(jsonText);

    StyleCollection::setNodeStyle(style);
}

void NodeStyle::loadJson(QJsonObject const &json)
{
    using namespace styleJson;

    QJsonObject const obj = json["NodeStyle"].toObject();
    IfAbsent const ifAbsent = IfAbsent::Clear;

    STYLE_READ_COLOR(obj, NormalBoundaryColor, ifAbsent);
    STYLE_READ_COLOR(obj, SelectedBoundaryColor, ifAbsent);
    STYLE_READ_COLOR(obj, GradientColor0, ifAbsent);
    STYLE_READ_COLOR(obj, GradientColor1, ifAbsent);
    STYLE_READ_COLOR(obj, GradientColor2, ifAbsent);
    STYLE_READ_COLOR(obj, GradientColor3, ifAbsent);
    STYLE_READ_COLOR(obj, ShadowColor, ifAbsent);
    STYLE_READ_BOOL(obj, ShadowEnabled, ifAbsent);
    STYLE_READ_BOOL(obj, PaintedShadowEnabled, ifAbsent);
    STYLE_READ_COLOR(obj, FontColor, ifAbsent);
    STYLE_READ_COLOR(obj, FontColorFaded, ifAbsent);
    STYLE_READ_COLOR(obj, ConnectionPointColor, ifAbsent);
    STYLE_READ_COLOR(obj, FilledConnectionPointColor, ifAbsent);
    STYLE_READ_COLOR(obj, WarningColor, ifAbsent);
    STYLE_READ_COLOR(obj, ErrorColor, ifAbsent);

    STYLE_READ_FLOAT(obj, PenWidth, ifAbsent);
    STYLE_READ_FLOAT(obj, HoveredPenWidth, ifAbsent);
    STYLE_READ_FLOAT(obj, ConnectionPointDiameter, ifAbsent);

    STYLE_READ_FLOAT(obj, Opacity, ifAbsent);
}

QJsonObject NodeStyle::toJson() const
{
    QJsonObject obj;

    STYLE_WRITE_COLOR(obj, NormalBoundaryColor);
    STYLE_WRITE_COLOR(obj, SelectedBoundaryColor);
    STYLE_WRITE_COLOR(obj, GradientColor0);
    STYLE_WRITE_COLOR(obj, GradientColor1);
    STYLE_WRITE_COLOR(obj, GradientColor2);
    STYLE_WRITE_COLOR(obj, GradientColor3);
    STYLE_WRITE_COLOR(obj, ShadowColor);
    STYLE_WRITE_BOOL(obj, ShadowEnabled);
    STYLE_WRITE_BOOL(obj, PaintedShadowEnabled);
    STYLE_WRITE_COLOR(obj, FontColor);
    STYLE_WRITE_COLOR(obj, FontColorFaded);
    STYLE_WRITE_COLOR(obj, ConnectionPointColor);
    STYLE_WRITE_COLOR(obj, FilledConnectionPointColor);
    STYLE_WRITE_COLOR(obj, WarningColor);
    STYLE_WRITE_COLOR(obj, ErrorColor);

    STYLE_WRITE_FLOAT(obj, PenWidth);
    STYLE_WRITE_FLOAT(obj, HoveredPenWidth);
    STYLE_WRITE_FLOAT(obj, ConnectionPointDiameter);

    STYLE_WRITE_FLOAT(obj, Opacity);

    QJsonObject root;
    root["NodeStyle"] = obj;

    return root;
}

void NodeStyle::setBackgroundColor(QColor const &color)
{
    GradientColor0 = color;
    GradientColor1 = color;
    GradientColor2 = color;
    GradientColor3 = color;
}

QColor NodeStyle::backgroundColor() const
{
    return GradientColor0;
}

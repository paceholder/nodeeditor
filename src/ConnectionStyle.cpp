#include "ConnectionStyle.hpp"

#include "StyleCollection.hpp"
#include "StyleJson.hpp"

#include <QtCore/QJsonObject>

#include <random>

using QtNodes::ConnectionStyle;

inline void initResources()
{
    Q_INIT_RESOURCE(resources);
}

ConnectionStyle::ConnectionStyle()
{
    // Explicit resources inialization for preventing the static initialization
    // order fiasco: https://isocpp.org/wiki/faq/ctors#static-init-order
    initResources();

    // This configuration is stored inside the compiled unit and is loaded statically
    loadJsonFile(":DefaultStyle.json");
}

ConnectionStyle::ConnectionStyle(QString jsonText)
{
    loadJsonFile(":DefaultStyle.json");
    loadJsonText(jsonText);
}

void ConnectionStyle::setConnectionStyle(QString jsonText)
{
    ConnectionStyle style(jsonText);

    StyleCollection::setConnectionStyle(style);
}

void ConnectionStyle::loadJson(QJsonObject const &json)
{
    using namespace styleJson;

    QJsonObject const obj = json["ConnectionStyle"].toObject();
    IfAbsent const ifAbsent = IfAbsent::KeepCurrent;

    STYLE_READ_COLOR(obj, ConstructionColor, ifAbsent);
    STYLE_READ_COLOR(obj, NormalColor, ifAbsent);
    STYLE_READ_COLOR(obj, SelectedColor, ifAbsent);
    STYLE_READ_COLOR(obj, SelectedHaloColor, ifAbsent);
    STYLE_READ_COLOR(obj, HoveredColor, ifAbsent);

    STYLE_READ_FLOAT(obj, LineWidth, ifAbsent);
    STYLE_READ_FLOAT(obj, ConstructionLineWidth, ifAbsent);
    STYLE_READ_FLOAT(obj, PointDiameter, ifAbsent);

    STYLE_READ_BOOL(obj, UseDataDefinedColors, ifAbsent);
}

QJsonObject ConnectionStyle::toJson() const
{
    QJsonObject obj;

    STYLE_WRITE_COLOR(obj, ConstructionColor);
    STYLE_WRITE_COLOR(obj, NormalColor);
    STYLE_WRITE_COLOR(obj, SelectedColor);
    STYLE_WRITE_COLOR(obj, SelectedHaloColor);
    STYLE_WRITE_COLOR(obj, HoveredColor);

    STYLE_WRITE_FLOAT(obj, LineWidth);
    STYLE_WRITE_FLOAT(obj, ConstructionLineWidth);
    STYLE_WRITE_FLOAT(obj, PointDiameter);

    STYLE_WRITE_BOOL(obj, UseDataDefinedColors);

    QJsonObject root;
    root["ConnectionStyle"] = obj;

    return root;
}

QColor ConnectionStyle::constructionColor() const
{
    return ConstructionColor;
}

QColor ConnectionStyle::normalColor() const
{
    return NormalColor;
}

QColor ConnectionStyle::normalColor(QString typeId) const
{
    std::size_t hash = qHash(typeId);

    std::size_t const hue_range = 0xFF;

    std::mt19937 gen(static_cast<unsigned int>(hash));
    std::uniform_int_distribution<int> distrib(0, hue_range);

    int hue = distrib(gen);
    int sat = 120 + hash % 129;

    return QColor::fromHsl(hue, sat, 160);
}

QColor ConnectionStyle::selectedColor() const
{
    return SelectedColor;
}

QColor ConnectionStyle::selectedHaloColor() const
{
    return SelectedHaloColor;
}

QColor ConnectionStyle::hoveredColor() const
{
    return HoveredColor;
}

float ConnectionStyle::lineWidth() const
{
    return LineWidth;
}

float ConnectionStyle::constructionLineWidth() const
{
    return ConstructionLineWidth;
}

float ConnectionStyle::pointDiameter() const
{
    return PointDiameter;
}

bool ConnectionStyle::useDataDefinedColors() const
{
    return UseDataDefinedColors;
}

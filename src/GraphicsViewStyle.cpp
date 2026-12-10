#include "GraphicsViewStyle.hpp"

#include "StyleCollection.hpp"
#include "StyleJson.hpp"

#include <QtCore/QFile>
#include <QtCore/QJsonObject>

using QtNodes::GraphicsViewStyle;

inline void initResources()
{
    Q_INIT_RESOURCE(resources);
}

GraphicsViewStyle::GraphicsViewStyle()
{
    // Explicit resources inialization for preventing the static initialization
    // order fiasco: https://isocpp.org/wiki/faq/ctors#static-init-order
    initResources();

    // This configuration is stored inside the compiled unit and is loaded statically
    loadJsonFile(":DefaultStyle.json");
}

GraphicsViewStyle::GraphicsViewStyle(QString jsonText)
{
    loadJsonText(jsonText);
}

void GraphicsViewStyle::setStyle(QString jsonText)
{
    GraphicsViewStyle style(jsonText);

    StyleCollection::setGraphicsViewStyle(style);
}

void GraphicsViewStyle::loadJson(QJsonObject const &json)
{
    using namespace styleJson;

    QJsonObject const obj = json["GraphicsViewStyle"].toObject();
    IfAbsent const ifAbsent = IfAbsent::Clear;

    STYLE_READ_COLOR(obj, BackgroundColor, ifAbsent);
    STYLE_READ_COLOR(obj, FineGridColor, ifAbsent);
    STYLE_READ_COLOR(obj, CoarseGridColor, ifAbsent);
}

QJsonObject GraphicsViewStyle::toJson() const
{
    QJsonObject obj;

    STYLE_WRITE_COLOR(obj, BackgroundColor);
    STYLE_WRITE_COLOR(obj, FineGridColor);
    STYLE_WRITE_COLOR(obj, CoarseGridColor);

    QJsonObject root;
    root["GraphicsViewStyle"] = obj;

    return root;
}

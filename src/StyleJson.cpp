#include "StyleJson.hpp"

#include <QtCore/QDebug>
#include <QtCore/QJsonArray>

namespace QtNodes {
namespace styleJson {

namespace {

/// Returns the value of `key`, or an undefined value if the key is absent or null.
QJsonValue valueOf(QJsonObject const &obj, QString const &key)
{
    QJsonValue const value = obj[key];
    if (value.isUndefined() || value.isNull()) {
#ifdef STYLE_DEBUG
        qWarning() << "Undefined value for parameter:" << key;
#endif
        return QJsonValue(QJsonValue::Undefined);
    }
    return value;
}

} // namespace

void readColor(QJsonObject const &obj, QString const &key, QColor &color, IfAbsent ifAbsent)
{
    QJsonValue const value = valueOf(obj, key);
    if (value.isUndefined()) {
        if (ifAbsent == IfAbsent::Clear)
            color = QColor();
        return;
    }

    QColor read;
    if (value.isArray()) {
        QJsonArray const a = value.toArray();
        if (a.size() < 3)
            return;
        read = QColor(a[0].toInt(), a[1].toInt(), a[2].toInt(), a.size() > 3 ? a[3].toInt() : 255);
    } else {
        read = QColor(value.toString());
    }

    if (read.isValid())
        color = read;
}

void readFloat(QJsonObject const &obj, QString const &key, float &value, IfAbsent ifAbsent)
{
    QJsonValue const v = valueOf(obj, key);
    if (!v.isUndefined())
        value = v.toDouble();
    else if (ifAbsent == IfAbsent::Clear)
        value = 0.0f;
}

void readBool(QJsonObject const &obj, QString const &key, bool &value, IfAbsent ifAbsent)
{
    QJsonValue const v = valueOf(obj, key);
    if (!v.isUndefined())
        value = v.toBool();
    else if (ifAbsent == IfAbsent::Clear)
        value = false;
}

void writeColor(QJsonObject &obj, QString const &key, QColor const &color)
{
    bool const opaque = !color.isValid() || color.alpha() == 255;
    obj[key] = color.name(opaque ? QColor::HexRgb : QColor::HexArgb);
}

} // namespace styleJson
} // namespace QtNodes

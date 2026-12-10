#pragma once

#include <QtCore/QJsonObject>
#include <QtGui/QColor>

namespace QtNodes {

/// Reads and writes the values of the style classes in JSON.
/// The style classes share this code. The header is private and not installed.
namespace styleJson {

/// What a read does when the key is absent from the JSON or is null.
enum class IfAbsent {
    /// The value stays as it is. ConnectionStyle and GroupStyle do this.
    KeepCurrent,
    /// The value becomes an invalid color, 0 or false. NodeStyle and GraphicsViewStyle do this.
    Clear,
};

/// Reads a color. The JSON holds a name that QColor knows, such as "#RRGGBB", "#AARRGGBB" or
/// "red", or an array [r, g, b] or [r, g, b, a]. A value that does not make a valid color,
/// such as [300, 0, 0] or an array with fewer than three numbers, keeps the color.
void readColor(QJsonObject const &obj, QString const &key, QColor &color, IfAbsent ifAbsent);

void readFloat(QJsonObject const &obj, QString const &key, float &value, IfAbsent ifAbsent);

void readBool(QJsonObject const &obj, QString const &key, bool &value, IfAbsent ifAbsent);

/// Writes "#RRGGBB" for an opaque color, as before alpha was kept, and "#AARRGGBB" otherwise.
void writeColor(QJsonObject &obj, QString const &key, QColor const &color);

} // namespace styleJson
} // namespace QtNodes

// The JSON key is the name of the member, so the key cannot be mistyped.
#define STYLE_READ_COLOR(obj, member, ifAbsent) \
    QtNodes::styleJson::readColor(obj, QStringLiteral(#member), member, ifAbsent)
#define STYLE_READ_FLOAT(obj, member, ifAbsent) \
    QtNodes::styleJson::readFloat(obj, QStringLiteral(#member), member, ifAbsent)
#define STYLE_READ_BOOL(obj, member, ifAbsent) \
    QtNodes::styleJson::readBool(obj, QStringLiteral(#member), member, ifAbsent)
#define STYLE_WRITE_COLOR(obj, member) \
    QtNodes::styleJson::writeColor(obj, QStringLiteral(#member), member)
#define STYLE_WRITE_FLOAT(obj, member) obj[QStringLiteral(#member)] = member
#define STYLE_WRITE_BOOL(obj, member) obj[QStringLiteral(#member)] = member

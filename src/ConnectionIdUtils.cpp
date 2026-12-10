#include "ConnectionIdUtils.hpp"

#include <limits>

namespace QtNodes {

QJsonObject toJson(ConnectionId const &connId)
{
    QJsonObject connJson;

    connJson["outNodeId"] = static_cast<qint64>(connId.outNodeId);
    connJson["outPortIndex"] = static_cast<qint64>(connId.outPortIndex);
    connJson["inNodeId"] = static_cast<qint64>(connId.inNodeId);
    connJson["inPortIndex"] = static_cast<qint64>(connId.inPortIndex);

    return connJson;
}

quint32 jsonValueToUInt32(QJsonValue const &value)
{
    constexpr quint32 invalid = std::numeric_limits<quint32>::max();

    if (!value.isDouble())
        return invalid;

    double const number = value.toDouble();
    if (number < 0.0 || number > static_cast<double>(invalid))
        return invalid;

    return static_cast<quint32>(number);
}

ConnectionId fromJson(QJsonObject const &connJson)
{
    // Support both "inNodeId" (correct) and "intNodeId" (legacy typo) for backward compatibility
    NodeId inNodeId = InvalidNodeId;
    if (connJson.contains("inNodeId")) {
        inNodeId = jsonValueToUInt32(connJson["inNodeId"]);
    } else if (connJson.contains("intNodeId")) {
        inNodeId = jsonValueToUInt32(connJson["intNodeId"]);
    }

    ConnectionId connId{jsonValueToUInt32(connJson["outNodeId"]),
                        jsonValueToUInt32(connJson["outPortIndex"]),
                        inNodeId,
                        jsonValueToUInt32(connJson["inPortIndex"])};

    return connId;
}

} // namespace QtNodes

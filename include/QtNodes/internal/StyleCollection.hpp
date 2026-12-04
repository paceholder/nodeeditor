#pragma once

#include "Export.hpp"

#include "ConnectionStyle.hpp"
#include "GraphicsViewStyle.hpp"
#include "GroupStyle.hpp"
#include "NodeStyle.hpp"

namespace QtNodes {

class NODE_EDITOR_PUBLIC StyleCollection
{
public:
    static NodeStyle const &nodeStyle();

    static ConnectionStyle const &connectionStyle();

    static GraphicsViewStyle const &flowViewStyle();

    static GroupStyle const &groupStyle();

public:
    static void setNodeStyle(NodeStyle);

    static void setConnectionStyle(ConnectionStyle);

    static void setGraphicsViewStyle(GraphicsViewStyle);

    static void setGroupStyle(GroupStyle);

private:
    StyleCollection() = default;

    StyleCollection(StyleCollection const &) = delete;

    StyleCollection &operator=(StyleCollection const &) = delete;

    static StyleCollection &instance();

private:
    NodeStyle _nodeStyle;

    ConnectionStyle _connectionStyle;

    GraphicsViewStyle _flowViewStyle;

    GroupStyle _groupStyle;
};
} // namespace QtNodes

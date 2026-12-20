#pragma once

#include "Export.hpp"

#include <QtGui/QPainter>

class QPainter;

namespace QtNodes {

class NodeGraphicsObject;
class NodeDataModel;

/// Class enables custom painting.
class NODE_EDITOR_PUBLIC AbstractNodePainter
{
public:
    virtual ~AbstractNodePainter() = default;

    /**
   * Reimplement this function in order to have a custom painting.
   *
   * Useful functions:
   * `NodeGraphicsObject::nodeScene()->nodeGeometry()`
   * `NodeGraphicsObject::graphModel()`
   */
    virtual void paint(QPainter *painter, NodeGraphicsObject &ngo) const = 0;

    /// Paints the node in a view at `DetailLevel::Minimal`, such as a minimap. The default is a
    /// plain rectangle in the node colors.
    virtual void paintMinimal(QPainter *painter, NodeGraphicsObject const &ngo) const;
};
} // namespace QtNodes

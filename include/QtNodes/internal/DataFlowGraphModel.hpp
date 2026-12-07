#pragma once

#include "AbstractGraphModel.hpp"
#include "ConnectionIdUtils.hpp"
#include "NodeDelegateModelRegistry.hpp"
#include "Serializable.hpp"
#include "StyleCollection.hpp"

#include "Export.hpp"

#include <QtCore/QJsonObject>
#include <QtCore/QString>

#include <memory>
#include <unordered_map>

namespace QtNodes {

class NODE_EDITOR_PUBLIC DataFlowGraphModel
    : public AbstractGraphModel
    , public Serializable
{
    Q_OBJECT

public:
    struct NodeGeometryData
    {
        QSize size;
        QPointF pos;
    };

public:
    DataFlowGraphModel(std::shared_ptr<NodeDelegateModelRegistry> registry);

    std::shared_ptr<NodeDelegateModelRegistry> dataModelRegistry() { return _registry; }

public:
    std::unordered_set<NodeId> allNodeIds() const override;

    std::unordered_set<ConnectionId> allConnectionIds(NodeId const nodeId) const override;

    std::unordered_set<ConnectionId> connections(NodeId nodeId,
                                                 PortType portType,
                                                 PortIndex portIndex) const override;

    bool connectionExists(ConnectionId const connectionId) const override;

    NodeId addNode(QString const nodeType) override;

    bool connectionPossible(ConnectionId const connectionId) const override;

    void addConnection(ConnectionId const connectionId) override;

    bool nodeExists(NodeId const nodeId) const override;

    QVariant nodeData(NodeId nodeId, NodeRole role) const override;

    NodeFlags nodeFlags(NodeId nodeId) const override;

    /**
   * Stores Position, Size, Label and LabelVisible. Passes ValidationState and
   * ProcessingStatus to the delegate. All other roles come from the NodeDelegateModel of
   * the node. This function ignores them and returns false. Change them in the delegate.
   */
    bool setNodeData(NodeId nodeId, NodeRole role, QVariant value) override;

    QVariant portData(NodeId nodeId,
                      PortType portType,
                      PortIndex portIndex,
                      PortRole role) const override;

    bool setPortData(NodeId nodeId,
                     PortType portType,
                     PortIndex portIndex,
                     QVariant const &value,
                     PortRole role = PortRole::Data) override;

    bool deleteConnection(ConnectionId const connectionId) override;

    bool deleteNode(NodeId const nodeId) override;

    QJsonObject saveNode(NodeId const) const override;

    void loadNode(QJsonObject const &nodeJson) override;

    // From Serializable
    QJsonObject save() const override;

    // From Serializable
    void load(QJsonObject const &json) override;

    /**
     * Fetches the NodeDelegateModel for the given `nodeId` and tries to cast the
     * stored pointer to the given type
     */
    template<typename NodeDelegateModelType>
    NodeDelegateModelType *delegateModel(NodeId const nodeId)
    {
        auto it = _models.find(nodeId);
        if (it == _models.end())
            return nullptr;

        auto model = dynamic_cast<NodeDelegateModelType *>(it->second.get());

        return model;
    }

    /// Loops do not make any sense in uni-direction data propagation
    bool loopsEnabled() const override { return false; }

Q_SIGNALS:
    void inPortDataWasSet(NodeId const, PortType const, PortIndex const);

private:
    NodeId newNodeId() override { return _nextNodeId++; }

    void sendConnectionCreation(ConnectionId const connectionId);

    void sendConnectionDeletion(ConnectionId const connectionId);

    /// Connects the signals of a new or restored delegate to this model.
    void connectDelegateModel(NodeId const nodeId, NodeDelegateModel *model);

private Q_SLOTS:
    /**
     * Fuction is called in three cases:
     *
     * - By underlying NodeDelegateModel when a node has new data to propagate.
     *   @see DataFlowGraphModel::addNode
     * - When a new connection is created.
     *   @see DataFlowGraphModel::addConnection
     * - When a node restored from JSON an needs to send data downstream.
     *   @see DataFlowGraphModel::loadNode
     */
    void onOutPortDataUpdated(NodeId const nodeId, PortIndex const portIndex);

    void onOutPortDataInvalidated(NodeId const nodeId, PortIndex const portIndex);

    /// Function is called after detaching a connection.
    void propagateEmptyDataTo(NodeId const nodeId, PortIndex const portIndex);

private:
    std::shared_ptr<NodeDelegateModelRegistry> _registry;

    NodeId _nextNodeId;

    std::unordered_map<NodeId, std::unique_ptr<NodeDelegateModel>> _models;

    std::unordered_set<ConnectionId> _connectivity;

    mutable std::unordered_map<NodeId, NodeGeometryData> _nodeGeometryData;

    std::unordered_map<NodeId, QString> _labels;
    std::unordered_map<NodeId, bool> _labelsVisible;
};

} // namespace QtNodes

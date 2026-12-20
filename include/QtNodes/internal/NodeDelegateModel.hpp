#pragma once

#include "Definitions.hpp"
#include "Export.hpp"
#include "NodeData.hpp"
#include "NodeStyle.hpp"
#include "Serializable.hpp"
#include <QtCore/QList>
#include <QtGui/QColor>
#include <QtWidgets/QWidget>

class QAction;

namespace QtNodes {

/**
 * Describes whether a node configuration is usable and defines a description message
 */
struct NodeValidationState
{
    enum class State : int {
        Valid = 0,   ///< All required inputs are present and correct.
        Warning = 1, ///< Some inputs are missing or questionable, processing may be unreliable.
        Error = 2,   ///< Inputs or settings are invalid, preventing successful computation.
    };
    bool isValid() { return _state == State::Valid; };
    QString const message() { return _stateMessage; }
    State state() { return _state; }

    State _state{State::Valid};
    QString _stateMessage;
};

/**
* Describes the node status, depending on its current situation
*/
enum class NodeProcessingStatus : int {
    NoStatus = 0,   ///< No processing status is shown in the Node UI.
    Updated = 1,    ///< Node is up to date; its outputs reflect the current inputs and parameters.
    Processing = 2, ///< Node is currently running a computation.
    Pending = 3,    ///< Node is out of date and waiting to be recomputed (e.g. manual/queued run).
    Empty = 4,      ///< Node has no valid input data; nothing to compute.
    Failed = 5,     ///< The last computation ended with an error.
    Partial = 6,    ///< Computation finished incompletely; only partial results are available.
};

class StyleCollection;

/**
 * The class wraps Node-specific data operations and propagates it to
 * the nesting DataFlowGraphModel which is a subclass of
 * AbstractGraphModel.
 * This class is the same what has been called NodeDataModel before v3.
 */
class NODE_EDITOR_PUBLIC NodeDelegateModel
    : public QObject
    , public Serializable
{
    Q_OBJECT

public:
    NodeDelegateModel();

    virtual ~NodeDelegateModel() = default;

    /// Name makes this model unique
    virtual QString name() const = 0;

    /// Caption is used in GUI
    virtual QString caption() const = 0;

    /// It is possible to hide caption in GUI
    virtual bool captionVisible() const { return true; }

    /// Port caption is used in GUI to label individual ports
    virtual QString portCaption(PortType, PortIndex) const { return QString(); }

    /// True: the text of the port is its caption. False: it is the name of its data type.
    /// The text is not hidden.
    virtual bool portCaptionVisible(PortType, PortIndex) const { return false; }

    /// A port that is not visible keeps its place in the node layout.
    /// It is not drawn and takes no connection.
    virtual bool portVisible(PortType, PortIndex) const { return true; }

    /// The label names this one node. It is drawn above the caption, which names the node type.
    /// This is the label a new node starts with.
    virtual QString label() const { return QString(); }

    /// It is possible to hide the label in GUI
    virtual bool labelVisible() const { return true; }

    /// Controls whether the user can edit the label with F2
    virtual bool labelEditable() const { return false; }

    /// Validation State will default to Valid, but you can manipulate it by overriding in an inherited class
    virtual NodeValidationState validationState() const { return _nodeValidationState; }

    /// Returns the curent processing status
    virtual NodeProcessingStatus processingStatus() const { return _processingStatus; }

    /// Progress is used in GUI
    virtual QString progressValue() const { return _progressValue; }

public:
    QJsonObject save() const override;

    void load(QJsonObject const &) override;

    void setNodeProcessingStatus(NodeProcessingStatus status);

    void setValidationState(const NodeValidationState &validationState);

public:
    virtual unsigned int nPorts(PortType portType) const = 0;

    virtual NodeDataType dataType(PortType portType, PortIndex portIndex) const = 0;

    virtual ConnectionPolicy portConnectionPolicy(PortType, PortIndex) const;

    NodeStyle const &nodeStyle() const;

    void setNodeStyle(NodeStyle const &style);

    /// Convenience helper to change the node background color.
    void setBackgroundColor(QColor const &color);

    QPixmap processingStatusIcon() const;

    void setStatusIcon(NodeProcessingStatus status, const QPixmap &pixmap);

    void setStatusIconStyle(ProcessingIconStyle const &style);

    void setProgressValue(QString new_progress) { _progressValue = new_progress; }

public:
    virtual void setInData(std::shared_ptr<NodeData> nodeData, PortIndex const portIndex) = 0;

    virtual std::shared_ptr<NodeData> outData(PortIndex const port) = 0;

    /**
     * Returns the widget shown in the node, or `nullptr`.
     *
     * The library calls this function many times per node. Return the same widget
     * on every call. Do not create a new one each time.
     *
     * It is recommended to perform lazy initialization for the embedded widget
     * and create it inside this function, not in the constructor of the current
     * model.
     *
     * Our Model Registry is able to shortly instantiate models in order to call
     * the non-static `Model::name()`. If the embedded widget is allocated in the
     * constructor but not actually embedded into some QGraphicsProxyWidget,
     * we'll gonna have a dangling pointer.
     */
    virtual QWidget *embeddedWidget() = 0;

    /**
     * Returns the actions of this node. The scene adds them to the node menu.
     *
     * The node owns the actions. Create each action once, with the node as its
     * parent, and return the same action on every call.
     */
    virtual QList<QAction *> contextActions() { return {}; }

    virtual bool resizable() const { return false; }

    bool frozen() const { return _frozen; }

    void setFrozenState(bool state) { _frozen = state; }

public Q_SLOTS:
    virtual void inputConnectionCreated(ConnectionId const &) {}
    virtual void inputConnectionDeleted(ConnectionId const &) {}
    virtual void outputConnectionCreated(ConnectionId const &) {}
    virtual void outputConnectionDeleted(ConnectionId const &) {}

Q_SIGNALS:
    /// Triggers the updates in the nodes downstream. `DataFlowGraphModel` calls
    /// `outData(index)` and sends the result to all connected inputs. A `nullptr`
    /// output clears the inputs downstream.
    void dataUpdated(PortIndex const index);

    /**
     * Tells the model that the output at `index` is no longer valid.
     * `DataFlowGraphModel` sends empty data (`nullptr`) to the inputs that are
     * connected to this output.
     */
    void dataInvalidated(PortIndex const index);

    /// For the application. The library does not listen to these signals.
    void computingStarted();
    void computingFinished();

    /**
     * Emit this signal after the embedded widget changed its size.
     * `DataFlowGraphModel` emits `nodeUpdated` for the node, like for
     * `requestNodeUpdate`, so that the scene recomputes the node size.
     */
    void embeddedWidgetSizeUpdated();

    /// Request an update of the node's UI.
    /**
     * Emit this signal whenever some internal state change requires
     * the node to be repainted. The containing graph model will
     * propagate the update to the scene.
     */
    void requestNodeUpdate();

    /// Call this function before deleting the data associated with ports.

    /**
     * @brief Call this function before deleting the data associated with ports.
     * The function notifies the Graph Model and makes it remove and recompute the
     * affected connection addresses.
     */
    void portsAboutToBeDeleted(PortType const portType, PortIndex const first, PortIndex const last);

    /// Call this function when data and port moditications are finished.
    void portsDeleted();

    /**
     * @brief Call this function before inserting the data associated with ports.
     * The function notifies the Graph Model and makes it recompute the affected
     * connection addresses.
     */
    void portsAboutToBeInserted(PortType const portType,
                                PortIndex const first,
                                PortIndex const last);

    /// Call this function when data and port moditications are finished.
    void portsInserted();

private:
    NodeStyle _nodeStyle;

    bool _frozen{false};

    NodeValidationState _nodeValidationState;

    NodeProcessingStatus _processingStatus{NodeProcessingStatus::NoStatus};

    QString _progressValue{QString()};
};

} // namespace QtNodes

Q_DECLARE_METATYPE(QtNodes::NodeValidationState)
Q_DECLARE_METATYPE(QtNodes::NodeProcessingStatus)

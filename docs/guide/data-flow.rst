Data Flow Model
===============

The data flow model automates data propagation between nodes. When a node's
output changes, connected nodes automatically receive the new data. This is
ideal for visual programming, calculators, image processing pipelines, and
similar applications.

.. image:: /_static/screenshots/calculator.png
   :alt: Calculator example showing data flow
   :align: center
   :width: 500px

Overview
--------

The data flow system has three main components:

1. **DataFlowGraphModel** -- Manages nodes and routes data
2. **NodeDelegateModel** -- Your node logic (one class per node type)
3. **NodeDelegateModelRegistry** -- Factory for creating node instances

Setting Up
----------

**1. Define your data type:**

.. code-block:: cpp

   #include <QtNodes/NodeData>

   class NumberData : public QtNodes::NodeData
   {
   public:
       NumberData(double value = 0.0) : _value(value) {}

       // Unique type identifier
       QtNodes::NodeDataType type() const override {
           return {"number", "Number"};
       }

       double value() const { return _value; }

   private:
       double _value;
   };

**2. Create a node delegate:**

.. code-block:: cpp

   #include <QtNodes/NodeDelegateModel>

   class AdditionNode : public QtNodes::NodeDelegateModel
   {
       Q_OBJECT
   public:
       // Identity
       QString caption() const override { return "Add"; }
       QString name() const override { return "Addition"; }

       // Ports
       unsigned int nPorts(PortType type) const override {
           return type == PortType::In ? 2 : 1;
       }

       NodeDataType dataType(PortType, PortIndex) const override {
           return NumberData{}.type();
       }

       // Data handling
       void setInData(std::shared_ptr<NodeData> data, PortIndex port) override;
       std::shared_ptr<NodeData> outData(PortIndex) override;

       // Widget (optional)
       QWidget* embeddedWidget() override { return nullptr; }

   private:
       std::shared_ptr<NumberData> _input1, _input2, _result;
   };

**3. Register nodes and create the model:**

.. code-block:: cpp

   auto registry = std::make_shared<NodeDelegateModelRegistry>();

   // Register with category for menu organization
   registry->registerModel<NumberSourceNode>("Sources");
   registry->registerModel<AdditionNode>("Operators");
   registry->registerModel<DisplayNode>("Outputs");

   DataFlowGraphModel model(registry);
   DataFlowGraphicsScene scene(model);

The scene menu lists the models in the order of their registration. A category appears
where its first model was registered. In this example the menu shows "Sources", "Operators"
and "Outputs", in this order. To change the order, change the order of the calls.

NodeDelegateModel Methods
-------------------------

**Required methods:**

.. list-table::
   :widths: 30 70
   :header-rows: 1

   * - Method
     - Purpose
   * - ``name()``
     - Unique identifier for serialization
   * - ``caption()``
     - Display name on node
   * - ``nPorts(PortType)``
     - Number of input/output ports
   * - ``dataType(PortType, PortIndex)``
     - Type of data at each port
   * - ``setInData(data, port)``
     - Receive data on input port
   * - ``outData(port)``
     - Provide data from output port
   * - ``embeddedWidget()``
     - Return widget or nullptr

**Optional methods:**

.. list-table::
   :widths: 30 70
   :header-rows: 1

   * - Method
     - Purpose
   * - ``captionVisible()``
     - Hide caption (default: true)
   * - ``label()``
     - Initial label of a node, drawn above the caption (default: empty). See `Node Labels`_
   * - ``labelVisible()``
     - Show or hide the label (default: true)
   * - ``labelEditable()``
     - Let the user edit the label with F2 (default: false)
   * - ``portCaption(type, index)``
     - Custom port labels
   * - ``portCaptionVisible(type, index)``
     - Show/hide port labels
   * - ``portVisible(type, index)``
     - Hide a port. It keeps its place, is not drawn and takes no connection (default: true)
   * - ``resizable()``
     - Allow node resizing (default: false)
   * - ``contextActions()``
     - Actions for the node menu (default: none). See `Node Actions`_
   * - ``save()`` / ``load()``
     - Custom serialization

Node Data Roles
---------------

``DataFlowGraphModel`` answers ``nodeData()`` for every ``NodeRole``, but ``setNodeData()``
changes only some of them. It stores the data that belongs to one node. It reads the rest
from the ``NodeDelegateModel`` of the node, so ``setNodeData()`` ignores those roles and
returns ``false``.

.. list-table::
   :widths: 30 25 45
   :header-rows: 1

   * - Role
     - Value comes from
     - ``setNodeData()``
   * - ``Position``, ``Size``
     - The model
     - Stores the value. ``Size`` is computed by the geometry. See :doc:`graph-models`
   * - ``Label``, ``LabelVisible``
     - The model, per node. The delegate gives the initial value
     - Stores the value and emits ``nodeUpdated``
   * - ``ValidationState``, ``ProcessingStatus``
     - The delegate
     - Passes the value to the delegate and emits ``nodeUpdated``
   * - ``Type``, ``Caption``, ``CaptionVisible``, ``Style``, ``InternalData``
     - The delegate
     - Ignored, returns ``false``
   * - ``InPortCount``, ``OutPortCount``, ``Widget``
     - The delegate
     - Ignored, returns ``false``
   * - ``LabelEditable``, ``ProgressValue``, ``Actions``
     - The delegate
     - Ignored, returns ``false``

To change an ignored role for one node, change its delegate. You get the delegate with
``DataFlowGraphModel::delegateModel<T>(nodeId)``. For example, ``setNodeStyle()`` sets the
style of that node. A model that needs to store every role per node can derive from
``AbstractGraphModel``. See :doc:`graph-models`.

Implementing Data Flow
----------------------

**Receiving data (setInData):**

.. code-block:: cpp

   void AdditionNode::setInData(std::shared_ptr<NodeData> data, PortIndex port)
   {
       auto numberData = std::dynamic_pointer_cast<NumberData>(data);

       if (port == 0)
           _input1 = numberData;
       else
           _input2 = numberData;

       // Compute result
       if (_input1 && _input2) {
           double sum = _input1->value() + _input2->value();
           _result = std::make_shared<NumberData>(sum);
       } else {
           _result.reset();  // Invalid if inputs missing
       }

       // Notify downstream nodes
       emit dataUpdated(0);
   }

**Providing data (outData):**

.. code-block:: cpp

   std::shared_ptr<NodeData> AdditionNode::outData(PortIndex)
   {
       return _result;
   }

**Signals to emit:**

- ``dataUpdated(portIndex)`` -- Output data changed. ``DataFlowGraphModel`` calls
  ``outData()`` and sends the value to all connected inputs. To clear the inputs
  downstream, return ``nullptr`` from ``outData()`` and emit ``dataUpdated``.
- ``dataInvalidated(portIndex)`` -- Output is no longer valid. ``DataFlowGraphModel`` sends
  empty data (``nullptr``) to all connected inputs. ``dataUpdated`` with a ``nullptr``
  output has the same effect.
- ``requestNodeUpdate()`` -- Something visible changed that has no signal of its own,
  for example after ``setNodeStyle()``, ``setNodeProcessingStatus()``,
  ``setValidationState()`` or ``setProgressValue()``. The model emits ``nodeUpdated``
  and the scene recomputes the size and repaints the node.
- ``embeddedWidgetSizeUpdated()`` -- The embedded widget changed its size. The model
  emits ``nodeUpdated``, like for ``requestNodeUpdate()``.
- ``portsAboutToBeInserted()`` / ``portsInserted()`` and ``portsAboutToBeDeleted()`` /
  ``portsDeleted()`` -- The port count changes. See :doc:`advanced`. The model fixes the
  connections, emits its port signals and then ``nodeUpdated``.

**Signals for the application:**

``computingStarted()`` and ``computingFinished()`` have no listener in the library. Emitting
them changes nothing in the model or on the scene. Your application can connect to them, for
example to show a busy state, as the ``calculator`` example does.

Data Flow Diagram
-----------------

.. mermaid::

   sequenceDiagram
     participant User
     participant A as Source delegate
     participant M as DataFlowGraphModel
     participant B as Operator delegate
     participant C as Display delegate
     User->>A: changes the value in the widget
     A->>M: Q_EMIT dataUpdated(0)
     activate M
     M->>A: outData(0)
     A-->>M: data
     M->>B: setInData(data, 0)
     activate B
     B->>M: Q_EMIT dataUpdated(0)
     activate M
     M->>B: outData(0)
     B-->>M: result
     M->>C: setInData(result, 0)
     M-->>M: Q_EMIT inPortDataWasSet(display)
     deactivate M
     deactivate B
     M-->>M: Q_EMIT inPortDataWasSet(operator)
     deactivate M

The calls are synchronous and nested. ``setInData()`` of the operator emits
``dataUpdated()``, and the model delivers it to the display before ``setInData()`` of
the operator returns. For each connected input, the model emits ``inPortDataWasSet``
after ``setInData()``. ``DataFlowGraphicsScene`` repaints the node on this signal.

A delegate may compute in a worker thread and emit ``dataUpdated()`` or
``dataInvalidated()`` from there. The model then receives the signal in its own thread, when
that thread's event loop runs. Propagation, ``setInData()`` of the next nodes and the scene
updates all happen in the model's thread. ``outData()`` is also called there, so the data it
returns must be safe to read from that thread.

.. _node-labels:

Hidden Ports
------------

A port can keep its place in the node layout but not be drawn and take no connection. The
default painter draws neither the port point nor its text, the caption or the data type name.
Override ``portVisible()``. The default is true.

.. image:: /_static/screenshots/hidden-ports.png
   :alt: Two nodes with three ports on each side. The middle ports are not drawn.
   :width: 400px

.. code-block:: cpp

   bool portVisible(PortType type, PortIndex index) const override
   {
       return !(type == PortType::In && index == 1);
   }

See ``examples/hidden_ports/``.

Node Labels
-----------

A node has two lines of text:

* The **caption** is the type of the node, for example "Addition". It comes from
  ``caption()`` and is the same for every node of that type.
* The **label** is a name for this one node, for example "Total price". It is drawn above
  the caption in bold.

Use the label when a graph has several nodes of the same type and the user must tell them
apart. The label is stored per node, so two nodes of one type can have different labels.

.. code-block:: cpp

   class MyDataModel : public NodeDelegateModel
   {
   public:
       QString caption() const override { return "My Data Model"; }

       // The label a new node starts with. The default is empty.
       QString label() const override { return "Untitled"; }

       // Lets the user change the label.
       bool labelEditable() const override { return true; }
   };

To edit the label, select a node and press ``F2``. A line edit opens over the caption.
``Enter`` or a click elsewhere saves it. The label can have 32 characters. The editor opens
only for a node whose ``labelEditable()`` is true, and it also turns the label on.
Code can read and write the label with ``NodeRole::Label`` and ``NodeRole::LabelVisible``.

The label is saved with the node as ``"label"`` and ``"labelVisible"``. The edit with F2
writes the model directly and cannot be undone.

``examples/styles`` shows an editable label.

A custom ``AbstractNodePainter`` draws the label itself. ``DefaultNodePainter`` and the
default geometries reserve space for it.

Embedded Widgets
----------------

Add interactive controls to your nodes:

.. code-block:: cpp

   class NumberSourceNode : public NodeDelegateModel
   {
   public:
       ~NumberSourceNode() override { delete _spinBox; }

       QWidget* embeddedWidget() override
       {
           if (!_spinBox) {
               _spinBox = new QDoubleSpinBox();
               connect(_spinBox, &QDoubleSpinBox::valueChanged,
                       this, &NumberSourceNode::onValueChanged);
           }
           return _spinBox;
       }

   private slots:
       void onValueChanged(double value)
       {
           _data = std::make_shared<NumberData>(value);
           emit dataUpdated(0);  // Push new value downstream
       }

   private:
       QPointer<QDoubleSpinBox> _spinBox;
       std::shared_ptr<NumberData> _data;
   };

.. image:: /_static/screenshots/embedded-widget.png
   :alt: Node with embedded spin box
   :width: 400px

Widget ownership
~~~~~~~~~~~~~~~~

Two objects can own the widget, and either can be destroyed first:

- The model creates the widget. When the node is shown, its ``QGraphicsProxyWidget`` takes
  it over and deletes it with the node.
- A widget that is never shown has no other owner. The registry builds a temporary model to
  read its ``name()``. If the constructor creates the widget, only the model can free it.

Follow these rules:

- Create the widget lazily in ``embeddedWidget()``, as above. The temporary model never calls
  it, so it never makes a widget.
- Return the same widget on every call. The library calls ``embeddedWidget()`` many times per
  node. ``return new QComboBox();`` leaks widgets, and the node size is computed from a widget
  that is not the one shown.
- Delete the widget in the model destructor. This frees a widget that was never shown.
- Keep the widget in a ``QPointer``. A ``QPointer`` does not delete anything. It follows the
  ``QObject`` and becomes null when the object is destroyed, whoever destroys it. If the proxy
  has already deleted the widget, the destructor ``delete`` does nothing. With a raw pointer
  it would delete the widget twice and crash.

.. _node-actions:

Node Actions
------------

A node type can add its own actions to the node menu. Return them from ``contextActions()``:

.. code-block:: cpp

   QList<QAction *> ResultNode::contextActions()
   {
       if (!_copyResult) {
           _copyResult = new QAction("Copy result", this);  // The node owns the action
           connect(_copyResult, &QAction::triggered, this, [this]() {
               if (_number)
                   QGuiApplication::clipboard()->setText(_number->numberAsText());
           });
       }
       _copyResult->setEnabled(_number != nullptr);
       return {_copyResult};
   }

.. image:: /_static/screenshots/node-actions.png
   :alt: Node menu with the action "Copy result" below Copy and Cut
   :width: 500px

The picture shows the result node of ``examples/calculator/``.

Create each action once and return the same one on every call. The library calls this function
each time the menu opens, so you can update the state of the action here.

The actions belong to the clicked node. The default actions, such as Copy and Cut, work on all
selected nodes.

The actions appear below the default ones. The scene can also build another menu from them. See
:ref:`context-menus`.

Validation State
----------------

Use ``NodeValidationState`` to indicate whether a node's configuration is valid.
When the state is Warning or Error, a colored icon appears at the node's corner:

- **Valid** (no icon) -- Node is properly configured
- **Warning** (orange icon) -- Some issues, but processing may work
- **Error** (red icon) -- Invalid configuration, cannot process

The ``_stateMessage`` is displayed as a **tooltip** when hovering over the node.

.. code-block:: cpp

   void MyNode::setInData(std::shared_ptr<NodeData> data, PortIndex)
   {
       if (!data) {
           // Show warning with tooltip message
           NodeValidationState state;
           state._state = NodeValidationState::State::Warning;
           state._stateMessage = "Missing input data";  // Shown on hover
           setValidationState(state);
           return;
       }

       if (!isValidInput(data)) {
           // Show error with tooltip message
           NodeValidationState state;
           state._state = NodeValidationState::State::Error;
           state._stateMessage = "Invalid input format";  // Shown on hover
           setValidationState(state);
           return;
       }

       // Input is valid - clear any previous state
       NodeValidationState state;
       state._state = NodeValidationState::State::Valid;
       setValidationState(state);

       // Process data...
   }

``DataFlowGraphicsScene`` updates the node after ``setInData()`` returns, so the example
needs no ``requestNodeUpdate()``. ``setValidationState()`` only stores the state. If you call
it from somewhere else, for example a timer, emit ``requestNodeUpdate()`` after it.

Processing Status
-----------------

Use ``NodeProcessingStatus`` to show computation state. A small status icon
appears at the node's corner indicating the current state:

.. image:: /_static/screenshots/processing-status.png
   :alt: Node showing processing status icon
   :align: center
   :width: 500px

.. list-table::
   :widths: 25 75
   :header-rows: 1

   * - Status
     - Meaning
   * - ``NoStatus``
     - Default, no icon shown
   * - ``Processing``
     - Computation in progress (spinner icon)
   * - ``Updated``
     - Successfully completed
   * - ``Pending``
     - Waiting for inputs
   * - ``Empty``
     - No data available
   * - ``Failed``
     - Computation failed
   * - ``Partial``
     - Partially completed (some outputs ready)

.. code-block:: cpp

   void MyNode::compute()
   {
       setNodeProcessingStatus(NodeProcessingStatus::Processing);
       emit requestNodeUpdate(); // repaint the node with the new icon

       // Start async computation...
       QFuture<Result> future = QtConcurrent::run([this]() {
           return heavyComputation();
       });

       // When done:
       watcher.setFuture(future);
       connect(&watcher, &QFutureWatcher::finished, [this]() {
           setNodeProcessingStatus(NodeProcessingStatus::Updated);
           emit requestNodeUpdate();
           emit dataUpdated(0);
       });
   }

``setNodeProcessingStatus()`` only stores the status. The node shows the new icon after
``requestNodeUpdate()``. The ``dataUpdated`` signal sends data to the connected nodes, and it
does not repaint this node.

.. _run-on-demand:

Running Nodes on Demand
-----------------------

Some applications have nodes that take long to compute, and want to run them only when the user
asks, for example with a "Run" button. Light nodes, such as math nodes, can still update at
once.

The node decides when it sends data. The model delivers data to the next nodes only when a node
emits ``dataUpdated``. A heavy node can store its inputs and compute only when it is run:

.. code-block:: cpp

   void HeavyNode::setInData(std::shared_ptr<NodeData> data, PortIndex const portIndex)
   {
       _inputs[portIndex] = data; // Store only. Do not compute yet.
       setNodeProcessingStatus(NodeProcessingStatus::Pending);
       Q_EMIT requestNodeUpdate();
   }

   void HeavyNode::run() // Called by a button in the node or by the application.
   {
       _result = compute(_inputs);
       setNodeProcessingStatus(NodeProcessingStatus::Updated);
       Q_EMIT requestNodeUpdate();
       Q_EMIT dataUpdated(0); // Now the next nodes get the result.
   }

A "Run" button for the whole graph is application logic. The application decides which nodes
to run and in which order. For a chain of heavy nodes, run them from the first to the last.

Holding Data in the Model
~~~~~~~~~~~~~~~~~~~~~~~~~

If you cannot change the node classes, the model can hold the data instead.
``DataFlowGraphModel::setPortData()`` is virtual, and every delivery to an input goes through
it: new data, a new connection, and the empty data after a connection is removed. A subclass can
hold the value and deliver it later:

.. code-block:: cpp

   /// Base class of the nodes that wait for execute().
   class HeavyNode : public NodeDelegateModel
   {};

   class ExecutionModel : public DataFlowGraphModel
   {
   public:
       using DataFlowGraphModel::DataFlowGraphModel;

       bool setPortData(NodeId nodeId, PortType portType, PortIndex portIndex,
                        QVariant const &value, PortRole role = PortRole::Data) override
       {
           auto *heavy = role == PortRole::Data && portType == PortType::In
                             ? delegateModel<HeavyNode>(nodeId)
                             : nullptr;

           if (heavy && !_executing) {
               _held[{nodeId, portIndex}] = value; // A newer value replaces the held one.
               heavy->setNodeProcessingStatus(NodeProcessingStatus::Pending);
               Q_EMIT heavy->requestNodeUpdate();
               return true;
           }

           if (heavy)
               _held.erase({nodeId, portIndex}); // This value is newer than the held one.

           return DataFlowGraphModel::setPortData(nodeId, portType, portIndex, value, role);
       }

       void execute()
       {
           _executing = true;
           while (!_held.empty()) {
               auto const it = _held.begin();
               auto const [nodeId, portIndex] = it->first;
               QVariant const value = it->second;
               _held.erase(it);
               DataFlowGraphModel::setPortData(nodeId, PortType::In, portIndex, value);
           }
           _executing = false;
       }

   private:
       std::map<std::pair<NodeId, PortIndex>, QVariant> _held;
       bool _executing = false;
   };

How it works:

* A heavy node gets no data until ``execute()``. It shows the ``Pending`` icon meanwhile.
* ``execute()`` delivers the held values. While it runs, all data moves at once, so a chain of
  heavy nodes runs in one call.
* Each input keeps only the newest value. Three changes of a source before ``execute()`` run
  the heavy node once.
* Held data for a node that was deleted is skipped: ``setPortData()`` returns false for it.
* To run a node again with the same inputs, push its outputs again:
  ``Q_EMIT delegate->dataUpdated(portIndex)`` for each output port, then ``execute()``.

Choose the rule that fits your application. A base class, as above, holds by node type. A
virtual function in your own base class, for example ``canComputeNow()``, can decide per node.
A flag in the model can switch the whole graph between automatic and manual mode.

Limits of this recipe:

* The held values are delivered in the order of the map, not in graph order. A heavy node that
  has held data and also gets newer data from a node before it may run twice in one
  ``execute()``. The final result is correct.
* Held data is not saved with the graph. After ``load()``, the heavy nodes wait for the first
  ``execute()``.
* The model is single-threaded. Call ``execute()`` from the model's thread.

All connections from one output get the same ``std::shared_ptr<NodeData>``. If a node changes
the data it receives, it changes it for the other nodes too. Treat input data as read-only.
Copy it before you change it.

The test ``test/src/TestRunOnDemand.cpp`` runs this recipe.

Type Compatibility
------------------

Connections are only allowed between compatible types. By default, types
must match exactly. Override ``connectionPossible()`` for custom logic:

.. code-block:: cpp

   bool MyModel::connectionPossible(ConnectionId conn) const
   {
       auto outType = portData(conn.outNodeId, PortType::Out,
                               conn.outPortIndex, PortRole::DataType);
       auto inType = portData(conn.inNodeId, PortType::In,
                              conn.inPortIndex, PortRole::DataType);

       // Allow Integer -> Number conversion
       if (outType == "integer" && inType == "number")
           return true;

       return outType == inType;
   }

``connectionPossible()`` only allows the connection. The receiving node converts the data in
``setInData()``: it checks the type of the incoming data and converts it to the type it works
with. QtNodes has no registry of type converters. The conversion stays in the node that needs
it, where it is visible and easy to debug. If many nodes need the same conversion, put it in a
shared function, or add a converter node to the graph.

Complete Example
----------------

See ``examples/calculator/`` for a complete data flow application with:

- Multiple node types (sources, operators, display)
- Embedded widgets
- File save/load
- Custom connection colors

.. seealso::

   - :doc:`graph-models` -- For custom graph implementations
   - :doc:`/examples/index` -- More examples

Advanced Topics
===============

This guide covers dynamic ports, node locking, loop detection, and other
advanced features.

Dynamic Ports
-------------

Add or remove ports at runtime. This is useful for nodes with variable
inputs like "Add N Numbers" or "Merge Arrays".

.. image:: /_static/screenshots/dynamic-ports.png
   :alt: Node with dynamically added ports
   :width: 500px

**The process:**

1. Call ``portsAboutToBeInserted()`` or ``portsAboutToBeDeleted()``
2. Modify your internal data
3. Call ``portsInserted()`` or ``portsDeleted()``

.. code-block:: cpp

   void MyModel::addPortToNode(NodeId nodeId)
   {
       // 1. Prepare: library caches affected connections
       portsAboutToBeInserted(nodeId, PortType::In, newPortIndex, newPortIndex);

       // 2. Update your data
       _portCounts[nodeId]++;

       // 3. Complete: library restores shifted connections
       portsInserted();

       // 4. The port count changed: let the scene recompute the node size
       emit nodeUpdated(nodeId);
   }

   void MyModel::removePortFromNode(NodeId nodeId, PortIndex portIndex)
   {
       // 1. Prepare: library removes affected connections
       portsAboutToBeDeleted(nodeId, PortType::In, portIndex, portIndex);

       // 2. Update your data
       _portCounts[nodeId]--;

       // 3. Complete
       portsDeleted();

       // 4. The port count changed: let the scene recompute the node size
       emit nodeUpdated(nodeId);
   }

**In NodeDelegateModel:**

.. code-block:: cpp

   void MyDelegate::addPort()
   {
       emit portsAboutToBeInserted(PortType::In, newIndex, newIndex);

       _inputCount++;

       emit portsInserted();
   }

``DataFlowGraphModel`` updates the node after ``portsInserted()`` and ``portsDeleted()``.
A delegate does not need to emit ``requestNodeUpdate()`` for the port change.

.. warning::

   Always use the two-phase approach. Modifying ports without the
   ``portsAboutTo...`` / ``ports...`` calls will corrupt connection state.

Locked Nodes
------------

Prevent nodes from being moved or selected:

.. code-block:: cpp

   NodeFlags MyModel::nodeFlags(NodeId nodeId) const override
   {
       NodeFlags flags = AbstractGraphModel::nodeFlags(nodeId);

       if (shouldBeLocked(nodeId)) {
           flags |= NodeFlag::Locked;
       }

       return flags;
   }

Update at runtime:

.. code-block:: cpp

   void MyModel::lockNode(NodeId nodeId)
   {
       _lockedNodes.insert(nodeId);
       emit nodeFlagsUpdated(nodeId);  // Tell scene to update
   }

.. image:: /_static/screenshots/locked-node.png
   :alt: Locked node (grayed out or with lock icon)
   :width: 400px

Resizable Nodes
---------------

Allow users to resize nodes (useful for embedded widgets). A resizable node shows a resize
handle. The handle resizes the embedded widget, and the node follows its widget:

.. code-block:: cpp

   NodeFlags MyModel::nodeFlags(NodeId nodeId) const override
   {
       return NodeFlag::Resizable;
   }

The scene computes the size of a node from its content: the widget, the caption, the label and
the ports. It stores the result with ``setNodeData(nodeId, NodeRole::Size, size)``. Your model
must store this value and return it. It is an output of the layout and not a setting. A value
that you set from code does not resize the node, and the next ``nodeUpdated`` replaces it. To
make a node bigger, resize its embedded widget. If the delegate resizes the widget itself, it
emits ``embeddedWidgetSizeUpdated()`` afterwards.

Store the size:

.. code-block:: cpp

   bool MyModel::setNodeData(NodeId nodeId, NodeRole role, QVariant value) override
   {
       if (role == NodeRole::Size) {
           _nodeSizes[nodeId] = value.toSize();
           return true;
       }
       // ...
   }

You do not need to emit ``nodeUpdated`` when ``Size`` is set. The scene sets ``Size`` itself,
while it handles ``nodeUpdated``. See :doc:`change-notifications` for the signals that a model
must emit.

Non-Detachable Connections
--------------------------

Prevent users from dragging connections away from certain nodes:

.. code-block:: cpp

   bool MyModel::detachPossible(ConnectionId conn) const override
   {
       // Don't allow detaching from "output" nodes
       if (isOutputNode(conn.outNodeId)) {
           return false;
       }
       return true;
   }

Loop Detection
--------------

The ``AbstractGraphModel`` provides ``loopsEnabled()`` to control cyclic connections:

.. code-block:: cpp

   // Default: loops allowed
   bool AbstractGraphModel::loopsEnabled() const { return true; }

   // DataFlowGraphModel: loops disabled
   bool DataFlowGraphModel::loopsEnabled() const override { return false; }

When loops are disabled, ``connectionPossible()`` automatically rejects
connections that would create cycles.

**Custom loop policy:**

.. code-block:: cpp

   class MyModel : public AbstractGraphModel
   {
   public:
       bool loopsEnabled() const override
       {
           return _allowLoops;  // User-configurable
       }

       void setLoopsAllowed(bool allowed)
       {
           _allowLoops = allowed;
       }

   private:
       bool _allowLoops = false;
   };

Connection Policies
-------------------

Control how many connections a port accepts:

.. code-block:: cpp

   QVariant MyModel::portData(NodeId nodeId, PortType portType,
                               PortIndex portIndex, PortRole role) const override
   {
       if (role == PortRole::ConnectionPolicyRole) {
           if (portType == PortType::In) {
               // Inputs accept only one connection
               return QVariant::fromValue(ConnectionPolicy::One);
           } else {
               // Outputs can connect to many inputs
               return QVariant::fromValue(ConnectionPolicy::Many);
           }
       }
       // ...
   }

Custom Connection Validation
----------------------------

Implement complex connection rules:

.. code-block:: cpp

   bool MyModel::connectionPossible(ConnectionId conn) const override
   {
       // Basic checks
       if (!nodeExists(conn.inNodeId) || !nodeExists(conn.outNodeId))
           return false;

       // No self-connections
       if (conn.inNodeId == conn.outNodeId)
           return false;

       // Type compatibility
       auto outType = getOutputType(conn.outNodeId, conn.outPortIndex);
       auto inType = getInputType(conn.inNodeId, conn.inPortIndex);

       if (!typesCompatible(outType, inType))
           return false;

       // Custom rule: max 3 connections to any input
       if (connections(conn.inNodeId, PortType::In, conn.inPortIndex).size() >= 3)
           return false;

       // Cycle detection (if loops disabled)
       if (!loopsEnabled() && wouldCreateCycle(conn))
           return false;

       return true;
   }

Programmatic Graph Manipulation
-------------------------------

Build graphs in code (useful for testing or loading custom formats):

.. code-block:: cpp

   void buildGraph(AbstractGraphModel& model)
   {
       // Create nodes
       NodeId source = model.addNode("Source");
       model.setNodeData(source, NodeRole::Position, QPointF(0, 0));

       NodeId process = model.addNode("Process");
       model.setNodeData(process, NodeRole::Position, QPointF(200, 0));

       NodeId output = model.addNode("Output");
       model.setNodeData(output, NodeRole::Position, QPointF(400, 0));

       // Create connections
       if (model.connectionPossible({source, 0, process, 0})) {
           model.addConnection({source, 0, process, 0});
       }

       if (model.connectionPossible({process, 0, output, 0})) {
           model.addConnection({process, 0, output, 0});
       }
   }

Plugins for Node Models
-----------------------

QtNodes has no plugin manager. An application can load node models from shared libraries with
``QPluginLoader``. See the :ref:`Plugins example <example-plugins>`.

The application defines the plugin interface. A plugin registers its models in the registry
that the application gives it:

.. code-block:: cpp

   QPluginLoader loader(filePath);
   if (auto *plugin = qobject_cast<PluginInterface *>(loader.instance())) {
       plugin->registerModels(*registry);
   }

The application decides which folder to scan, which plugins to trust and what to do when a load
fails. The plugin and the application must be built with the same compiler, Qt and QtNodes. A
plugin stays in memory until the application ends, even when its loader is destroyed. QtNodes
cannot remove a model from the registry, so unloading a plugin while its models are registered is
not safe.

Plugins that connect to each other must agree on their data types. In the example both plugins
share the header of ``NumberData``. The receiver checks ``type().id`` and uses a static cast,
because a ``dynamic_cast`` across shared libraries depends on how each one was built.

.. _node-groups:

Node Groups
-----------

A group is a box around some nodes. It moves its nodes together and gives them a name.

.. image:: /_static/screenshots/node-groups.png
   :alt: A group named Operators around the Addition and Multiplication nodes
   :align: center

Grouping is enabled by default. ``scene.setGroupingEnabled(false)`` removes all groups
and leaves their nodes in the scene.

Create a group from the selected nodes with ``Ctrl+G`` or with "Create group from selection"
in the context menu. In code:

.. code-block:: cpp

   std::vector<NodeGraphicsObject *> nodes{scene.nodeGraphicsObject(a),
                                           scene.nodeGraphicsObject(b)};
   scene.createGroup(nodes, QStringLiteral("Operators"));

What a user can do with a group:

- **Move it.** Drag the box. Its nodes move with it.
- **Lock and unlock it.** A new group is locked: its nodes cannot be moved one by one.
  Double-click the box to unlock or lock it. The padlock shows the state.
- **Add nodes.** Drop a node on an unlocked group, or use "Add to group..." in the context menu
  of the selected nodes. A node is in one group at most. A node that is put into another group
  leaves its old one.
- **Save it to a file.** "Save group..." in the context menu of the box writes a ``.group``
  file. ``BasicGraphicsScene::loadGroupFile()`` adds it to the scene again. The ``calculator``
  example has a menu entry for it.

A group disappears when its last node leaves. There is no gesture to take a single node out
of a group in 3.x.

``createGroup()`` returns a weak pointer. If you keep a shared pointer after the scene
removes the group, the group keeps its name and id. It has no nodes or graphics item.
``empty()`` returns true and ``groupGraphicsObject()`` throws ``std::logic_error``.
This also applies after a model reset or destruction of the scene.

**Groups belong to the scene, not to the model.** ``DataFlowGraphicsScene::save()`` writes them
in the ``"groups"`` array of the scene file. ``DataFlowGraphModel::save()`` does not. The model
does not know about groups.

**Limits in 3.x.** Moving a group by drag can be undone. Creating a group, a node joining a
group, and locking or unlocking a group cannot be undone. Copy and paste of a group loses its
name and lock state. Version 4 moves the group data into the model. See
:doc:`../migration/v3-to-v4` for the full list and the plan.

More about groups:

- :doc:`styling`, section GroupStyle: colors, border and corner radius of the box.
- :doc:`change-notifications`: how the scene restores groups when it loads a file.

.. seealso::

   - ``examples/dynamic_ports/`` -- Dynamic port example
   - ``examples/lock_nodes_and_connections/`` -- Locking example
   - ``examples/plugins/`` -- Node models loaded from a plugin

Visualization
=============

This guide covers the graphics system: scenes, views, painters, and geometry.

Scene and View
--------------

QtNodes uses Qt's Graphics View Framework:

- **BasicGraphicsScene** -- A ``QGraphicsScene`` that creates visual objects for your model
- **GraphicsView** -- A ``QGraphicsView`` with node-editing interactions built in

.. code-block:: cpp

   // Connect model to scene to view
   MyGraphModel model;
   BasicGraphicsScene scene(model);
   GraphicsView view(&scene);
   view.show();

**For data flow applications**, use the specialized scene:

.. code-block:: cpp

   DataFlowGraphModel model(registry);
   DataFlowGraphicsScene scene(model);  // Handles delegate creation
   GraphicsView view(&scene);

.. _one-model-one-scene:

One Model, One Scene, Many Views
--------------------------------

Use one scene per model. To show the graph in several places, create several views of that
scene:

.. code-block:: cpp

   DataFlowGraphModel model(registry);
   DataFlowGraphicsScene scene(model);

   GraphicsView overview(&scene);   // each view has its own zoom and pan
   GraphicsView detail(&scene);

.. image:: /_static/screenshots/two-views.png
   :alt: Two views of one scene: the whole graph and a zoomed-in part
   :align: center

Both views show the same nodes.

**Known Qt bug.** Qt caches a picture of each node for each view, but it shares one "this node
changed" mark between the views. The first view that repaints clears the mark, and the other view
can keep the old picture. So a selection or a new caption can show in one view only. Turning the
cache off is not a fix: it makes every view much slower.

The model holds the data. The scene is the controller: it creates the graphics items, handles
the editing and owns the undo stack. A view only shows the scene. Some things must exist once
per graph, and the scene holds them:

- **The undo history.** Each scene has its own ``QUndoStack``. Two scenes on one model give
  two histories that do not know about each other.
- **The items.** An embedded widget can live in one place only. In a second scene, Qt refuses
  to embed it again ("already embedded"), so the node shows no widget there.
- **The layout.** The scene computes the node sizes and writes them into the model. Two
  scenes with different geometry overwrite each other's sizes.
- **The selection** and the state of a drag.

**Limits.** In Qt's Graphics View Framework, a graphics item holds both its geometry and its
painting. A view only asks the items to paint themselves. So all views of one scene look the
same: the painters, the node geometry and the orientation belong to the scene. The styles are
global in 3.x (``StyleCollection``). A different look per view is planned for a later version,
see `issue #606 <https://github.com/paceholder/nodeeditor/issues/606>`_.

A second scene on the same model can have other painters, for example to compare two
connection styles (``examples/connection_shapes/``). Use this only for simple graphs: without
embedded widgets, and keeping in mind that each scene has its own undo history.

.. _detail-level:

Detail Levels and the Minimap
-----------------------------

Each view has a detail level. Use it for a small view of a large graph, such as a minimap:

.. code-block:: cpp

   GraphicsView minimap(&scene);
   minimap.setDetailLevel(DetailLevel::Minimal);

- ``DetailLevel::Full`` is the default. The view draws everything, as before.
- ``DetailLevel::Minimal`` draws plain shapes: a rectangle for each node and group, a thin line
  for each connection. No text, ports or embedded widgets.
- The level does not depend on the zoom. Other views of the scene do not change.

At ``Minimal`` the view draws the items itself. It calls ``paintMinimal()`` of the node and
connection painters, not ``paint()``. So it never touches Qt's item cache, and the bug above does
not affect the other views. The view keeps one picture of the graph instead. It draws the picture
again after a change in the scene, or when its own zoom, position or size changes.

The level changes only the drawing. A view at ``Minimal`` still lets the user select and move
nodes. For a read-only minimap, override the mouse and key handlers of the view. See
:ref:`example-minimap`.

Graphics Objects
----------------

The scene creates graphics objects automatically:

- **NodeGraphicsObject** -- Visual representation of each node
- **ConnectionGraphicsObject** -- Visual representation of each connection

Access them when needed:

.. code-block:: cpp

   NodeGraphicsObject* nodeObj = scene.nodeGraphicsObject(nodeId);
   ConnectionGraphicsObject* connObj = scene.connectionGraphicsObject(connId);

Custom Node Painter
-------------------

Replace the default node appearance by subclassing ``AbstractNodePainter``:

.. code-block:: cpp

   class MyNodePainter : public QtNodes::AbstractNodePainter
   {
   public:
       void paint(QPainter* painter, NodeGraphicsObject& ngo) const override
       {
           auto& geometry = ngo.nodeScene()->nodeGeometry();
           auto& model = ngo.graphModel();
           NodeId nodeId = ngo.nodeId();

           QRectF rect = geometry.boundingRect(nodeId);

           // Custom drawing
           painter->setBrush(QColor(70, 130, 180));
           painter->setPen(QPen(Qt::white, 2));
           painter->drawRoundedRect(rect, 10, 10);

           // Draw caption
           QString caption = model.nodeData(nodeId, NodeRole::Caption).toString();
           painter->drawText(rect, Qt::AlignCenter, caption);
       }
   };

   // Register with scene
   scene.setNodePainter(std::make_unique<MyNodePainter>());

A view at the minimal :ref:`detail level <detail-level>` calls ``paintMinimal()`` instead of
``paint()``. The default draws a rectangle in the node colors. Override it to give the node
another shape in a minimap.

.. image:: /_static/screenshots/custom-painter.png
   :alt: Nodes with custom painting
   :width: 400px

Custom Connection Painter
-------------------------

A connection painter decides how a connection looks. Subclass
``AbstractConnectionPainter`` and set it on the scene:

.. code-block:: cpp

   scene.setConnectionPainter(std::make_unique<MyConnectionPainter>());

It replaces the default painter completely. The painter has two functions:

- ``paint()`` draws the connection.
- ``getPainterStroke()`` returns the area of the connection. The scene uses it for hover,
  selection and clicks. The bounds of the connection item contain it too, so return an area
  that covers everything ``paint()`` draws: the line, its width, arrows. Do not call
  ``cgo.boundingRect()`` or ``cgo.shape()`` from it. They call ``getPainterStroke()``.

Build the path in one helper and use it in both functions. Then the drawing and the hit area
always agree.

A view at the minimal :ref:`detail level <detail-level>` calls a third function,
``paintMinimal()``. The default draws a thin Bezier curve. A painter with its own route should
override it, so that the minimap shows the same route.

**What the painter can read** from the ``ConnectionGraphicsObject``:

- ``cgo.endPoint(PortType::Out)`` and ``cgo.endPoint(PortType::In)``: the two ends, in item
  coordinates. Data flows from ``Out`` to ``In``.
- ``cgo.pointsC1C2()``: the control points of the default curve. Use them for a Bezier route
  like the default one.
- ``cgo.isSelected()`` and ``cgo.connectionState().hovered()``: the state to draw.
- ``cgo.connectionState().requiresPort()``: true while the user drags a new connection. Then
  one end follows the mouse, and its node id in ``cgo.connectionId()`` is ``InvalidNodeId``.
  ``requiredPort()`` says which end it is.
- ``cgo.graphModel()`` and ``cgo.connectionId()``: the model, to read port data. For example,
  the data type of the attached end:

  .. code-block:: cpp

     ConnectionId const id = cgo.connectionId();
     bool const outAttached = id.outNodeId != InvalidNodeId;
     auto const type = cgo.graphModel()
                           .portData(outAttached ? id.outNodeId : id.inNodeId,
                                     outAttached ? PortType::Out : PortType::In,
                                     outAttached ? id.outPortIndex : id.inPortIndex,
                                     PortRole::DataType)
                           .value<NodeDataType>();

**Rules are yours.** The library has no setting for arrows, dash patterns or per-type looks.
Your painter decides: which end gets an arrow, which data type is dashed, which color a
connection has. It can read the rules from the model, from a config file or from its own
members.

Example: a Bezier like the default one, with an arrow in the middle that points to the input:

.. code-block:: cpp

   class ArrowConnectionPainter : public QtNodes::AbstractConnectionPainter
   {
   public:
       void paint(QPainter *painter, ConnectionGraphicsObject const &cgo) const override
       {
           QPainterPath const path = route(cgo);

           QColor const color = cgo.isSelected() ? Qt::yellow : Qt::cyan;
           painter->setPen(QPen(color, 3));
           painter->setBrush(Qt::NoBrush);
           painter->drawPath(path);

           if (path.length() < 1.0)
               return;

           // The direction is the tangent of the drawn path. Qt measures the angle
           // counterclockwise, with the y axis pointing up.
           qreal const middle = path.percentAtLength(path.length() / 2.0);
           qreal const angle = qDegreesToRadians(path.angleAtPercent(middle));
           QPointF const direction(std::cos(angle), -std::sin(angle));
           QPointF const normal(-direction.y(), direction.x());
           QPointF const tip = path.pointAtPercent(middle) + 6.0 * direction;

           QPolygonF arrow;
           arrow << tip << tip - 12.0 * direction + 6.0 * normal
                 << tip - 12.0 * direction - 6.0 * normal;
           painter->setBrush(color);
           painter->drawPolygon(arrow);
       }

       QPainterPath getPainterStroke(ConnectionGraphicsObject const &cgo) const override
       {
           QPainterPathStroker stroker;
           stroker.setWidth(16.0); // covers the line and the arrow
           return stroker.createStroke(route(cgo));
       }

   private:
       static QPainterPath route(ConnectionGraphicsObject const &cgo)
       {
           auto const [c1, c2] = cgo.pointsC1C2();

           QPainterPath path(cgo.endPoint(PortType::Out));
           path.cubicTo(c1, c2, cgo.endPoint(PortType::In));
           return path;
       }
   };

Nodes are drawn above connections. The ends of a connection are under the nodes, so an arrow
right at the port is hidden. Draw it in the middle, or some distance before the port.

See ``examples/custom_painter/`` and ``examples/connection_shapes/``. The second one draws
right-angle routes too, in both orientations.

.. note::

   Plans for v4, not final: the shape of a connection (its route) and its drawing become two
   separate parts, like ``AbstractNodeGeometry`` and ``AbstractNodePainter`` for nodes. Built-in
   routes and custom graphics items for nodes and connections are also under discussion.

Custom Node Geometry
--------------------

Control node layout by subclassing ``AbstractNodeGeometry``:

.. code-block:: cpp

   class MyNodeGeometry : public QtNodes::AbstractNodeGeometry
   {
   public:
       QRectF boundingRect(NodeId nodeId) const override;
       QPointF portPosition(NodeId, PortType, PortIndex) const override;
       QPointF captionPosition(NodeId) const override;
       QPointF widgetPosition(NodeId) const override;
       // ... other layout methods
   };

   scene.setNodeGeometry(std::make_unique<MyNodeGeometry>());

The library provides two built-in geometries:

- ``DefaultHorizontalNodeGeometry`` -- Ports on left/right (default)
- ``DefaultVerticalNodeGeometry`` -- Ports on top/bottom

Vertical Layout
---------------

For top-to-bottom graphs:

.. code-block:: cpp

   scene.setOrientation(Qt::Vertical);

.. image:: /_static/screenshots/vertical-layout.png
   :alt: Vertical node layout
   :width: 500px

GraphicsView Features
---------------------

**Zoom control:**

.. code-block:: cpp

   // Set zoom limits (0 = unlimited)
   view.setScaleRange(0.25, 4.0);

   // Zoom programmatically
   view.scaleUp();
   view.scaleDown();
   view.setupScale(1.5);

   // Fit content
   view.zoomFitAll();       // Fit all nodes
   view.zoomFitSelected();  // Fit selected nodes

   // React to zoom changes
   connect(&view, &GraphicsView::scaleChanged, [](double scale) {
       qDebug() << "Zoom:" << scale * 100 << "%";
   });

**Built-in actions:**

.. code-block:: cpp

   view.clearSelectionAction();   // Clear selection
   view.deleteSelectionAction();  // Delete selected items

**Copy/paste:**

.. code-block:: cpp

   view.onCopySelectedObjects();
   view.onPasteObjects();
   view.onDuplicateSelectedObjects();  // Ctrl+D
   view.onGroupSelectedObjects();      // Ctrl+G, needs setGroupingEnabled(true)

Scene Signals
-------------

Connect to user interactions:

.. code-block:: cpp

   // Node interactions
   connect(&scene, &BasicGraphicsScene::nodeClicked, [](NodeId id) {
       qDebug() << "Clicked node" << id;
   });

   connect(&scene, &BasicGraphicsScene::nodeDoubleClicked, [](NodeId id) {
       // Open node properties dialog
   });

   connect(&scene, &BasicGraphicsScene::nodeMoved, [](NodeId id, QPointF pos) {
       qDebug() << "Node" << id << "moved to" << pos;
   });

   // Hover events (for tooltips, highlights)
   connect(&scene, &BasicGraphicsScene::nodeHovered,
           [](NodeId id, QPoint screenPos) {
       QToolTip::showText(screenPos, "Node info here");
   });

   connect(&scene, &BasicGraphicsScene::connectionHovered,
           [](ConnectionId id, QPoint screenPos) {
       // Show connection info
   });

   // Connection interactions
   connect(&scene, &BasicGraphicsScene::connectionSelected, [](ConnectionId id) {
       // Show the connection in a side panel
   });

   connect(&scene, &BasicGraphicsScene::connectionDoubleClicked, [](ConnectionId id) {
       // Open an editor for the connection
   });

   // A right click on a node. To change the menu, see "Context Menus" below.
   connect(&scene, &BasicGraphicsScene::nodeContextMenu,
           [](NodeId id, QPointF scenePos) {
       // React to the click
   });

.. _context-menus:

Context Menus
-------------

A right click on an embedded widget goes to the widget. The node menu is not shown over it, and
a widget without its own menu shows no menu. Right click the node body outside the widget to get
the node menu. If a widget fills the whole node body, use the caption or the border.

If a node type needs its own actions, return them from ``NodeDelegateModel::contextActions()``.
The scene adds them to the node menu. No scene subclass is needed. See :doc:`data-flow`.

In a custom graph model, return them for ``NodeRole::Actions``. Include ``<QAction>`` in that file,
because Qt 5 needs the complete type:

.. code-block:: cpp

   case NodeRole::Actions:
       return QVariant::fromValue(QList<QAction *>{_renameActions.at(nodeId)});

Override ``createNodeMenu()`` to change the whole menu of a node. Call the base class to keep the
default actions and the actions of the node:

.. code-block:: cpp

   QMenu *MyScene::createNodeMenu(NodeId const nodeId, QPointF const scenePos)
   {
       QMenu *menu = DataFlowGraphicsScene::createNodeMenu(nodeId, scenePos);

       menu->addSeparator();
       menu->addAction("Show details", [this, nodeId]() { showDetails(nodeId); });

       return menu;
   }

You can also build a new menu. The actions of the node are available for any node type:

.. code-block:: cpp

   auto *menu = new QMenu();
   menu->setAttribute(Qt::WA_DeleteOnClose);
   menu->addActions(_model.nodeData<QList<QAction *>>(nodeId, NodeRole::Actions));

Set ``Qt::WA_DeleteOnClose`` on a new menu, because the view does not delete it.

Return ``nullptr`` to show no menu. The signal ``nodeContextMenu`` is emitted before the menu
opens. If you show your own menu from that signal, return ``nullptr`` here. Otherwise the user
gets both menus.

Override ``createSceneMenu()`` for the menu of the empty canvas. The scene does not expose its
model as ``DataFlowGraphModel``, so keep your own reference to reach the registry:

.. code-block:: cpp

   class MyScene : public DataFlowGraphicsScene
   {
   public:
       MyScene(DataFlowGraphModel &model)
           : DataFlowGraphicsScene(model)
           , _model(model)
       {}

       QMenu *createSceneMenu(QPointF const scenePos) override
       {
           auto *menu = new QMenu();
           menu->setAttribute(Qt::WA_DeleteOnClose);

           auto registry = _model.dataModelRegistry();
           auto const &categoryOf = registry->registeredModelsCategoryAssociation();

           // One submenu per category. A category appears where its first model was registered.
           QHash<QString, QMenu *> submenus;

           for (auto const &modelName : registry->registeredModelsOrder()) {
               QString const &category = categoryOf.at(modelName);

               QMenu *&submenu = submenus[category];
               if (!submenu)
                   submenu = menu->addMenu(category);

               submenu->addAction(modelName, [this, modelName, scenePos]() {
                   // The command creates the node and makes it undoable.
                   undoStack().push(new CreateCommand(this, modelName, scenePos));
               });
           }

           return menu;
       }

   private:
       DataFlowGraphModel &_model;
   };

Headless Mode
-------------

Run without any visualization:

.. code-block:: cpp

   // Model works without scene
   DataFlowGraphModel model(registry);

   NodeId source = model.addNode("NumberSource");
   NodeId display = model.addNode("Display");
   model.addConnection({source, 0, display, 0});

   // Data flows, computations happen, no GUI needed

   // Or: scene without view
   BasicGraphicsScene scene(model);
   // Scene tracks model changes but nothing is rendered

.. seealso::

   - :doc:`styling` -- Customize colors and styles
   - :doc:`/examples/index` -- Visual examples

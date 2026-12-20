Examples
========

Working programs in the ``examples/`` folder. Build them with ``-DBUILD_EXAMPLES=ON`` (the
default). Each one is a separate program in ``build/bin/``, named like its folder, for example
``./bin/calculator``. The plugins example is ``./bin/load_plugins``.

.. list-table::
   :widths: 30 70
   :header-rows: 0

   * - **First steps**
     - :ref:`example-text`, :ref:`example-calculator`
   * - **Own graph models**
     - :ref:`example-simple-graph-model`, :ref:`example-vertical-layout`,
       :ref:`example-dynamic-ports`
   * - **Node features**
     - :ref:`example-node-validation`, :ref:`example-hidden-ports`,
       :ref:`example-resizable-images`, :ref:`example-lock`
   * - **Look**
     - :ref:`example-styles`, :ref:`example-connection-colors`, :ref:`example-custom-painter`,
       :ref:`example-connection-shapes`
   * - **Views**
     - :ref:`example-minimap`
   * - **Integration**
     - :ref:`example-plugins`

First Steps
-----------

.. _example-text:

Text
~~~~

``examples/text/`` -- the smallest data-flow program: a text source with a line edit and a
display with a label. Start here.

.. image:: /_static/screenshots/text.png
   :width: 400px

- ``DataFlowGraphModel`` with two ``NodeDelegateModel`` classes, registered by their static
  ``Name()``.
- The nodes hide their caption (``captionVisible()`` returns false).

Guide: :doc:`/guide/data-flow`

.. _example-calculator:

Calculator
~~~~~~~~~~

``examples/calculator/`` -- the full data-flow example. Number sources, the four operations,
a slow random number node and a result display. The scene starts empty: add nodes from the
context menu.

.. image:: /_static/screenshots/calculator.png
   :width: 500px

- Save and load the scene from the File menu (``DataFlowGraphicsScene::save()`` and
  ``load()``). The source nodes save their number.
- Division shows the validation state: an error for a zero divisor, a warning for a very small
  one.
- "Random Number" takes three seconds and shows ``NodeProcessingStatus`` with progress.
- Connections take their color from the data type (``UseDataDefinedColors``).
- The result node adds "Copy result" to its menu. Right click the node outside the number. See
  :ref:`node-actions`.

A second program, ``headless_calculator``, uses the same nodes without a window. It loads a
saved graph from JSON, sets an input and reads the result:

.. code-block:: cpp

   DataFlowGraphModel model(registry);
   model.load(QJsonDocument::fromJson(savedGraph).object());

   model.delegateModel<NumberSourceDataModel>(sourceId)->setNumber(33.3);
   double result = model.delegateModel<NumberDisplayDataModel>(resultId)->number();

Guide: :doc:`/guide/data-flow`, :doc:`/guide/serialization`

Own Graph Models
----------------

.. _example-simple-graph-model:

Simple Graph Model
~~~~~~~~~~~~~~~~~~

``examples/simple_graph_model/`` -- a graph model written from scratch, without the data-flow
classes. Two connected nodes, "Create Node" in the context menu.

.. image:: /_static/screenshots/flow.png
   :width: 400px

- ``SimpleGraphModel`` implements ``AbstractGraphModel``: the node and port roles, adding and
  deleting, ``saveNode()`` and ``loadNode()``.
- It is shown with ``BasicGraphicsScene``. Use this as the template for your own data
  structure.

Guide: :doc:`/guide/graph-models`

.. _example-vertical-layout:

Vertical Layout
~~~~~~~~~~~~~~~

``examples/vertical_layout/`` -- ports on the top and bottom edges. Radio buttons switch the
same scene between vertical and horizontal at run time
(``BasicGraphicsScene::setOrientation()``).

.. image:: /_static/screenshots/vertical-layout.png
   :width: 400px

Guide: :doc:`/guide/visualization`

.. _example-dynamic-ports:

Dynamic Ports
~~~~~~~~~~~~~

``examples/dynamic_ports/`` -- each port has [+] and [-] buttons that add or remove a port at
run time. Connections on the ports after it move with them.

.. image:: /_static/screenshots/dynamic-ports.png
   :width: 400px

- ``DynamicPortsModel`` (an ``AbstractGraphModel``) calls ``portsAboutToBeInserted()`` and
  ``portsInserted()``, or the delete pair, around the change.
- The buttons are the node widget (``NodeRole::Widget``).
- Save and load from the File menu keep the port counts.

Guide: :doc:`/guide/advanced`

Node Features
-------------

.. _example-node-validation:

Node Validation
~~~~~~~~~~~~~~~

``examples/node_validation/`` -- a "Text Validator" node between a text source and a display.
After a short delay it checks the length of the text: below 3 characters an error, below 6 a
warning, else valid.

.. image:: /_static/screenshots/validation.png
   :width: 400px

- ``NodeValidationState`` with a message, shown in the node.
- ``NodeProcessingStatus`` icons: empty, processing, partial, updated.

Guide: :doc:`/guide/data-flow`

.. _example-hidden-ports:

Hidden Ports
~~~~~~~~~~~~

``examples/hidden_ports/`` -- two nodes with three ports on each side. The middle port returns
false from ``portVisible()``: it keeps its place in the layout, is not drawn and takes no
connection.

.. image:: /_static/screenshots/hidden-ports.png
   :width: 400px

Guide: :doc:`/guide/data-flow`, section Hidden Ports

.. _example-resizable-images:

Resizable Images
~~~~~~~~~~~~~~~~

``examples/resizable_images/`` -- an image source (click it to open an image) and an image
display. Drag the corner of the display to resize it.

.. image:: /_static/screenshots/resizable.png
   :width: 400px

- The display returns true from ``resizable()``.
- An event filter on the embedded widget scales the image when the node is resized.

Guide: :doc:`/guide/advanced`

.. _example-lock:

Lock Nodes and Connections
~~~~~~~~~~~~~~~~~~~~~~~~~~

``examples/lock_nodes_and_connections/`` -- two check boxes lock all nodes and stop connections
from being detached.

.. image:: /_static/screenshots/locked-node.png
   :width: 400px

- The model overrides ``nodeFlags()`` (adds ``NodeFlag::Locked``) and emits
  ``nodeFlagsUpdated``.
- It overrides ``detachPossible()``.

Guide: :doc:`/guide/advanced`

Look
----

.. _example-styles:

Styles
~~~~~~

``examples/styles/`` -- the view, node and connection styles set from JSON, and a second node
type with its own green style. The node labels can be edited (F2).

.. image:: /_static/screenshots/style-example.png
   :width: 400px

- ``GraphicsViewStyle::setStyle()``, ``NodeStyle::setNodeStyle()``,
  ``ConnectionStyle::setConnectionStyle()``.
- The green node sets its style in its constructor with ``setNodeStyle()``.

Guide: :doc:`/guide/styling`

.. _example-connection-colors:

Connection Colors
~~~~~~~~~~~~~~~~~

``examples/connection_colors/`` -- one node type with ports of two data types. With
``UseDataDefinedColors``, each connection gets a color from the id of its data type.

.. image:: /_static/screenshots/connection-colors.png
   :width: 400px

Guide: :doc:`/guide/styling`

.. _example-custom-painter:

Custom Painter
~~~~~~~~~~~~~~

``examples/custom_painter/`` -- a node painter and a connection painter of its own: gradient
nodes with round ports, blue connections with an arrow in the middle.

.. image:: /_static/screenshots/custom-painter.png
   :width: 400px

- ``setNodePainter()`` and ``setConnectionPainter()`` on the scene.
- The node style turns the painted shadow off, because the custom painter draws none.

Guide: :doc:`/guide/visualization`

.. _example-connection-shapes:

Connection Shapes
~~~~~~~~~~~~~~~~~

``examples/connection_shapes/`` -- one connection painter with two routes: a Bezier curve and
right-angle segments, both with an arrow at the input. One connection goes backward, so the
right-angle route goes around.

.. image:: /_static/screenshots/connection-shapes.png
   :width: 500px

- Drawing and hit testing use the same path (``paint()`` and ``getPainterStroke()``).
- Two scenes show the same model, only to compare the painters. The usual setup is one scene
  and several views: see :ref:`one-model-one-scene`.

Guide: :doc:`/guide/visualization`

Views
-----

.. _example-minimap:

Minimap
~~~~~~~

``examples/minimap/`` -- a minimap (bird's-eye view) in the corner of the view. It shows the whole
graph, with a frame around the part that the main view shows. Drag the frame to pan the main view,
or press outside the frame to move the main view there.

.. image:: /_static/screenshots/minimap.png
   :width: 500px

- ``Minimap`` is a second ``GraphicsView`` of the same scene, at ``DetailLevel::Minimal``. Nodes
  are plain rectangles there, without captions, ports or embedded widgets.
- It overrides the mouse, wheel, key and context menu handlers. The user cannot edit the graph
  in the minimap. The mouse only moves the main view.
- It draws the frame in ``drawForeground()``. A pan of the main view only moves the frame.

Copy ``Minimap.hpp`` and ``Minimap.cpp`` to use it in your application.

Guide: :ref:`detail-level`

Integration
-----------

.. _example-plugins:

Plugins
~~~~~~~

``examples/plugins/`` -- node models loaded from shared libraries at run time with
``QPluginLoader``. One plugin gives a number source, the other a display.

.. image:: /_static/screenshots/plugins.png
   :width: 400px

- ``PluginInterface.hpp`` -- the plugin interface. The application defines it, not QtNodes.
- ``SourcePlugin.cpp``, ``DisplayPlugin.cpp`` -- one plugin each. The build copies them to
  ``plugins/`` next to the ``load_plugins`` program.
- ``NumberData.hpp`` -- the data type both plugins share.
- ``main.cpp`` -- scans the ``plugins`` folder, loads the plugins and builds the scene.

Guide: :doc:`/guide/advanced`

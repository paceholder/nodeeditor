Styling
=======

Customize the appearance of nodes, connections, and the canvas.

Style Architecture
------------------

Styles are managed by ``StyleCollection`` and stored as JSON internally:

- **GraphicsViewStyle** -- Canvas background and grid
- **NodeStyle** -- Node colors, borders, fonts
- **ConnectionStyle** -- Connection lines and colors
- **GroupStyle** -- Node group fill, border and corners

A color in a style JSON is ``[r, g, b]``, ``[r, g, b, a]`` or a name that ``QColor`` reads,
such as ``"white"``, ``"#RRGGBB"`` or ``"#AARRGGBB"``. ``toJson()`` writes ``"#RRGGBB"`` for an
opaque color and ``"#AARRGGBB"`` for a translucent one. A value that is not a valid color, such
as an array with fewer than three numbers, keeps the current color.

.. image:: /_static/screenshots/style-example.png
   :alt: Example of styled nodes
   :align: center
   :width: 600px

Setting Styles Globally
-----------------------

Apply styles to all new objects:

.. code-block:: cpp

   #include <QtNodes/StyleCollection>
   #include <QtNodes/NodeStyle>
   #include <QtNodes/ConnectionStyle>
   #include <QtNodes/GraphicsViewStyle>
   #include <QtNodes/GroupStyle>

   // From JSON string
   NodeStyle::setNodeStyle(R"({
       "NodeStyle": {
           "NormalBoundaryColor": [255, 255, 255],
           "SelectedBoundaryColor": [255, 200, 0],
           "GradientColor0": [40, 40, 40],
           "GradientColor1": [60, 60, 60],
           "GradientColor2": [50, 50, 50],
           "GradientColor3": [45, 45, 45],
           "ShadowColor": [20, 20, 20],
           "ShadowEnabled": true,
           "PaintedShadowEnabled": true,
           "FontColor": "white",
           "PenWidth": 2.0,
           "Opacity": 0.9
       }
   })");

GraphicsViewStyle
-----------------

Controls the canvas appearance:

.. code-block:: json

   {
     "GraphicsViewStyle": {
       "BackgroundColor": [53, 53, 53],
       "FineGridColor": [60, 60, 60],
       "CoarseGridColor": [25, 25, 25]
     }
   }

.. list-table::
   :widths: 30 70
   :header-rows: 1

   * - Property
     - Description
   * - ``BackgroundColor``
     - Main canvas background
   * - ``FineGridColor``
     - Small grid lines
   * - ``CoarseGridColor``
     - Major grid lines

NodeStyle
---------

Controls node appearance:

.. code-block:: json

   {
     "NodeStyle": {
       "NormalBoundaryColor": [255, 255, 255],
       "SelectedBoundaryColor": [255, 165, 0],
       "GradientColor0": "gray",
       "GradientColor1": [80, 80, 80],
       "GradientColor2": [64, 64, 64],
       "GradientColor3": [58, 58, 58],
       "ShadowColor": [20, 20, 20],
       "ShadowEnabled": true,
       "PaintedShadowEnabled": true,
       "FontColor": "white",
       "FontColorFaded": "gray",
       "ConnectionPointColor": [169, 169, 169],
       "FilledConnectionPointColor": "cyan",
       "ErrorColor": [211, 47, 47],
       "WarningColor": [255, 179, 0],
       "ToolTipIconColor": "white",
       "PenWidth": 1.0,
       "HoveredPenWidth": 1.5,
       "ConnectionPointDiameter": 8.0,
       "Opacity": 0.8
     }
   }

.. list-table::
   :widths: 30 70
   :header-rows: 1

   * - Property
     - Description
   * - ``NormalBoundaryColor``
     - Border when not selected
   * - ``SelectedBoundaryColor``
     - Border when selected
   * - ``GradientColor0-3``
     - Background gradient stops
   * - ``ShadowEnabled``
     - Shadow on or off
   * - ``PaintedShadowEnabled``
     - Draw the shadow in the default painter, not with a graphics effect; defaults to true. See `Node Shadows`_
   * - ``ConnectionPointColor``
     - Empty port circles
   * - ``FilledConnectionPointColor``
     - Connected port circles
   * - ``ErrorColor``
     - Validation error indicator
   * - ``WarningColor``
     - Validation warning indicator


.. _node-shadows:

Node Shadows
~~~~~~~~~~~~

Two style options control the node shadow:

* ``ShadowEnabled`` turns the shadow on or off.
* ``PaintedShadowEnabled`` draws the shadow in ``DefaultNodePainter`` (default)
  instead of using ``QGraphicsDropShadowEffect``.

The default shadow is a stack of translucent rounded rectangles under the node.
It looks close to the Qt effect with offset 4 and blur radius 20. It exists
because of a Qt bug: nodes are cached as pixmaps, and together with
``QGraphicsDropShadowEffect`` Qt crops a node that is larger than the view when
you zoom in (`QTBUG-77400 <https://bugreports.qt.io/browse/QTBUG-77400>`_, not
fixed). The default shadow uses no graphics effect, so large nodes are drawn
completely.

It is not a performance feature. On macOS (Apple M1, Qt 6.12) the repaint time was about the
same as with the Qt effect, and higher with many overlapping nodes. The result
can differ with other Qt versions and hardware. Measure your own graphs before
you choose.

.. code-block:: cpp

   NodeStyle style = StyleCollection::nodeStyle();
   style.PaintedShadowEnabled = false; // use QGraphicsDropShadowEffect
   style.ShadowEnabled = false;     // or: no shadow at all
   StyleCollection::setNodeStyle(style);

The node re-reads its style on every node update (``requestNodeUpdate()``, ``nodeUpdated``)
and applies the opacity and the shadow again. An opacity set by hand with ``setOpacity()``
on the node item is overwritten. Change the opacity through the style. A graphics effect
that your application installed on a node is left alone, and then the node gets no
``QGraphicsDropShadowEffect`` from the style.

In a graph model, return ``style.toJson().toVariantMap()`` for
``NodeRole::Style``. Limits of the default shadow:

* It is not pixel-identical to Qt's blur.
* A custom painter must draw its own shadow, or its nodes have none. To keep
  the Qt effect, set ``PaintedShadowEnabled`` to false, as ``examples/custom_painter``
  does.
* A style JSON without the ``PaintedShadowEnabled`` key keeps the Qt effect.
* A custom geometry must include the shadow in ``boundingRect()``: it reaches 11
  logical pixels above and left of the node body, and 19 below and right. Both
  default geometries have enough margin.

GroupStyle
----------

Controls the box of a node group (see :ref:`node-groups`). The defaults match the nodes: a solid border, the
same selected color and the same corner radius. A locked group has the same gray as an open
one, a little stronger, and shows the closed padlock.

.. code-block:: json

   {
     "GroupStyle": {
       "FillColor": [255, 255, 255, 16],
       "HoveredFillColor": [255, 255, 255, 28],
       "LockedFillColor": [255, 255, 255, 36],
       "LockedHoveredFillColor": [255, 255, 255, 48],
       "NormalBoundaryColor": [140, 140, 140],
       "SelectedBoundaryColor": [255, 165, 0],
       "FontColor": [220, 220, 220],
       "PenWidth": 1.0,
       "HoveredPenWidth": 1.5,
       "CornerRadius": 3.0
     }
   }

.. list-table::
   :widths: 35 65
   :header-rows: 1

   * - Property
     - Description
   * - ``FillColor``
     - Fill of an open group
   * - ``HoveredFillColor``
     - Fill of an open group under the mouse
   * - ``LockedFillColor``
     - Fill of a locked group
   * - ``LockedHoveredFillColor``
     - Fill of a locked group under the mouse
   * - ``NormalBoundaryColor``
     - Border when not selected
   * - ``SelectedBoundaryColor``
     - Border when selected
   * - ``FontColor``
     - Group name and padlock
   * - ``PenWidth``
     - Border width
   * - ``HoveredPenWidth``
     - Border width under the mouse
   * - ``CornerRadius``
     - Radius of the box corners. ``DefaultNodePainter`` draws nodes with a radius of 3

The group name is drawn at the top left of the box and the padlock at the top right. The
padlock shows the lock state. Double-click on a group locks or unlocks it.

A color is ``[r, g, b]``, ``[r, g, b, a]`` or a color name. The fills are translucent, so the
alpha value matters. A key that is missing from the JSON keeps its default.

A group copies the style when it is created. Set the style before you create groups, or
load a graph:

.. code-block:: cpp

   GroupStyle::setGroupStyle(R"({"GroupStyle": {"CornerRadius": 8}})");

To change one value, copy the current style, change it and set it again, as for the node
style:

.. code-block:: cpp

   GroupStyle style = StyleCollection::groupStyle();
   style.FillColor = QColor(80, 120, 200, 30);
   StyleCollection::setGroupStyle(style);

The style is global. A single group cannot have its own style.

ConnectionStyle
---------------

Controls connection line appearance:

.. code-block:: json

   {
     "ConnectionStyle": {
       "ConstructionColor": "gray",
       "NormalColor": "darkcyan",
       "SelectedColor": [100, 100, 100],
       "SelectedHaloColor": "orange",
       "HoveredColor": "lightcyan",
       "LineWidth": 3.0,
       "ConstructionLineWidth": 2.0,
       "PointDiameter": 10.0,
       "UseDataDefinedColors": false
     }
   }

.. list-table::
   :widths: 30 70
   :header-rows: 1

   * - Property
     - Description
   * - ``ConstructionColor``
     - Color while dragging new connection
   * - ``NormalColor``
     - Default connection color
   * - ``SelectedColor``
     - Selected connection
   * - ``HoveredColor``
     - Mouse hover color
   * - ``UseDataDefinedColors``
     - Color by data type (see below)

Data-Defined Connection Colors
------------------------------

Color connections based on data type:

.. code-block:: cpp

   ConnectionStyle::setConnectionStyle(R"({
       "ConnectionStyle": {
           "UseDataDefinedColors": true
       }
   })");

Then define colors in your ``NodeDataType``:

.. code-block:: cpp

   NodeDataType NumberData::type() const
   {
       return NodeDataType{
           "number",           // id
           "Number",           // name
           QColor(0, 128, 255) // color for connections
       };
   }

.. image:: /_static/screenshots/connection-colors.png
   :alt: Colored connections by data type
   :width: 400px

Per-Node Styling
----------------

Override styles for individual nodes via ``NodeRole::Style``:

.. code-block:: cpp

   QVariant MyModel::nodeData(NodeId nodeId, NodeRole role) const
   {
       if (role == NodeRole::Style) {
           NodeStyle style = StyleCollection::nodeStyle();

           // Custom color for this node
           if (isErrorNode(nodeId)) {
               style.GradientColor0 = QColor(100, 40, 40);
           }

           return style.toJson().toVariantMap();
       }
       // ...
   }

Or in a ``NodeDelegateModel``:

.. code-block:: cpp

   class MyNode : public NodeDelegateModel
   {
   public:
       MyNode()
       {
           // Set background color
           setBackgroundColor(QColor(60, 100, 60));
       }
   };

Set the style before the node is shown. To change it later, call
``setNodeStyle()`` and then emit ``requestNodeUpdate()``.

The ``styles`` example uses this route. It has a second node type with a green background.

Loading Styles from File
------------------------

Load styles from external JSON:

.. code-block:: cpp

   QFile file("my_style.json");
   if (file.open(QIODevice::ReadOnly)) {
       QByteArray data = file.readAll();
       QString json = QString::fromUtf8(data);

       NodeStyle::setNodeStyle(json);
       ConnectionStyle::setConnectionStyle(json);
       GraphicsViewStyle::setStyle(json);
       GroupStyle::setGroupStyle(json);
   }

Example Style File
------------------

Complete style file (``my_style.json``):

.. code-block:: json

   {
     "GraphicsViewStyle": {
       "BackgroundColor": [30, 30, 30],
       "FineGridColor": [40, 40, 40],
       "CoarseGridColor": [20, 20, 20]
     },
     "NodeStyle": {
       "NormalBoundaryColor": [100, 100, 100],
       "SelectedBoundaryColor": [255, 180, 0],
       "GradientColor0": [50, 50, 55],
       "GradientColor1": [45, 45, 50],
       "GradientColor2": [40, 40, 45],
       "GradientColor3": [35, 35, 40],
       "ShadowEnabled": true,
       "PaintedShadowEnabled": true,
       "FontColor": [220, 220, 220],
       "PenWidth": 1.5,
       "Opacity": 0.95
     },
     "ConnectionStyle": {
       "NormalColor": [80, 180, 220],
       "SelectedColor": [255, 180, 0],
       "LineWidth": 2.5,
       "UseDataDefinedColors": true
     },
     "GroupStyle": {
       "FillColor": [255, 255, 255, 12],
       "NormalBoundaryColor": [100, 100, 100],
       "SelectedBoundaryColor": [255, 180, 0],
       "FontColor": [200, 200, 200]
     }
   }

.. seealso::

   - ``examples/styles/`` -- Style customization example
   - ``examples/connection_colors/`` -- Data-defined colors example

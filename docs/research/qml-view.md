# QML view for QtNodes: research

These are my research notes on a QML view for QtNodes. They are not a promise. I have not
decided yet to build one.

Evidence tags:

- [verified]: read in code, or run.
- [read]: taken from a README, docs or a GitHub thread.
- [unverified]: estimate, or not checked.

I did an audit on 2026-11-29 and a viability study on 2026-12-01 (QtNodes 3.3.0, macOS,
Qt 6.12.0, Apple Clang). I checked the header references below again against `master` on
2026-12-07 (3.4.0 and later fixes).

## Goal

I wanted to know what a native QML view for QtNodes needs, and what blocks it in the current C++
API. The related v4 work is model-backed groups (#539) and node size ownership (#568). Open
user requests are issue #95 and PR #449. `README.rst` lists "A QML view" under "Help Needed".

## Status

No QML view exists in a release. I built a small experiment outside this repository. It has
two `QAbstractListModel` adapters over `AbstractGraphModel` and about 840 to 880 lines of QML and
C++ [verified]. The prototype code is not in the repo. It builds on Qt 6.12 with 0 warnings
[verified]. It reuses `SimpleGraphModel` from `examples/simple_graph_model/`.

Items on GitHub:

- PR #449 "Add qml" (closed 2026-12-01): a raster bridge, not a QML view. See below.
- Issue #95 "Implement QML frontend" (2017, open): empty body, one comment with a link to NodeLink.
  [verified]
- Issue #520 "Question about a QML frontend implementation" (2026-04-21, open): no answer. Its author
  then published a rewrite of QtNodes for QML, `Arthur-Aillet/NodeEditor-QML` (MIT). [read]
- PR #502 "Qml" (closed 2026-08-01): a native QML view with id-based undo commands, 45 commits,
  +4565 lines. It was closed for review-size and process reasons. Its head repository is gone.
  [verified]

## Findings

### PR #449

- It paints a hidden `GraphicsView` into a `QQuickPaintedItem` with `QWidget::render()`. Nodes
  are not QML items. [verified]
- `updatePaintNode()` calls `update()` again, so it repaints on every frame. [verified]
- Mouse events are forwarded by hand. They are created with `new QMouseEvent` and
  `new QContextMenuEvent` and never deleted. [verified]
- It adds `QmlWrapper.cpp` to the core `QtNodes` target and links `Qt::Quick` PUBLIC when Qt is 6
  or newer and Quick is found. There is no option to turn it off. [verified]
- It merges onto 3.3.0 with two trivial conflicts, builds, and `test_nodes` passes (97 test
  cases, 966 assertions). `libQtNodes` then links `QtQuick.framework`. [verified]
- Not run: its interaction bugs (zoom origin, left-button drag), embedded widget input. [unverified]

### The graph data path works in QML

`AbstractGraphModel` drove a QML view with no change. The experiment used `allNodeIds`,
`allConnectionIds`, `nodeData`, `setNodeData`, `connectionPossible`, `addConnection`,
`deleteConnection`, `connections` and the `node*` and `connection*` signals. [verified]
This is weak evidence of API stability, because these are the oldest calls.
NodeEditor-QML kept the same model contract. [verified]

### Experiment: what works and what does not

Works: node drag, bezier connections, creating a connection by drag, detach from an in port,
`deleteNode`. [verified]

Missing or broken [verified]:

- Press on a connected out port deletes its connection, even on a plain click.
- Selection, rubber band, delete key, copy and paste, undo and redo, zoom and pan.
- Port captions, data types, `NodeDelegateModel`, `DataFlowGraphModel`, propagation.
- Embedded widgets, `NodeRole::Size`, resizable nodes, styles, serialization, groups,
  `modelReset`, `nodeFlagsUpdated`.
- Ids of 2^31 or more: QML `int` properties and `Q_INVOKABLE` parameters are signed.
- Qt 5: unversioned `import QtQuick` needs Qt 6.
- `qmllint`: 92 warnings (context properties).

Performance of one `setNodeData(Position)` on a chain of n nodes [verified, run]:

| Nodes | One position update | 5 updates + `grabWindow` |
|---|---|---|
| 100 | 0.54 ms | 4 ms |
| 500 | 2.86 ms | 18 ms |
| 1000 | 6.18 ms | 38 ms |
| 2000 | 13.28 ms | 84 ms |

The cause is that every connection item listens to `dataChanged` and does a linear row lookup.
One update costs O(connections x nodes). An id-to-row hash is the planned fix. It was not
measured. [unverified]

### What other QML node editors do

I read these projects from clones. I built only NodeEditor-QML. I ran no external binary.
[verified by reading, except where marked]

| Project | Licence | Node content | Connections | Undo |
|---|---|---|---|---|
| QuickQanava | BSD-3 | QML delegate | `Shape` per edge, C++ hit test | none |
| Meshroom | MPL-2.0 | QML delegate | `Shape` per edge, hit test with `QPainterPath::contains` | `QUndoStack` in a controller |
| Qt Quick Effect Maker | GPL-3.0 or commercial | view model struct | `Shape` per arrow | none |
| NodeEditor-QML | MIT | `QQmlComponent` via `createEmbed` | `Canvas` per connection | none |
| NodeLink | Apache-2.0 | QML | `Canvas` per link, JS hit test | property observers |

The viable projects share these choices:

1. No widget type in the data layer. The view picks a QML component for node content.
2. The view owns node size. The model stores position only.
3. Undo and selection live in a controller next to the model, on ids or objects.
4. One item per connection, with hit testing in C++. Nobody batches all connections into one
   scene-graph node. A batched item is an optimisation, not a precondition.
5. They ship as a Qt 6 QML module (`qt_add_qml_module`). QuickQanava dropped Qt 5 after 2.4.0.
   [read]
6. The id type matters little. QML must not see a signed 32-bit `int` for an unsigned id.

NodeEditor-QML changed these things in our API: `ConnectionId` became a `Q_GADGET`;
`embeddedWidget()` was replaced by `createEmbed(NodeId, QQuickItem *)`; new signals
`nodePortsUpdated` and `connectionDropped` were added. [verified] It has no undo, no tests and
one author. [verified]

## Terms

- **QML**: Qt's declarative language for user interfaces. **QtQuick** draws them with the GPU.
- **`QAbstractListModel`**: Qt's base class for a list of items that a QML view shows. Two
  adapters of this kind expose nodes and connections to QML.
- **`Shape`, `Canvas`**: QtQuick items for drawing paths. A connection can be one `Shape` or one
  `Canvas`.
- **`QQuickPaintedItem`**: a QtQuick item that you paint with a `QPainter`, as a raster image.
  PR #449 used it.
- **Raster bridge**: showing a widget editor inside QML as an image. The nodes are not QML items.
- **Hit test**: finding which node or connection is under the mouse.
- **Scene graph**: QtQuick's retained tree of GPU nodes. **QSG geometry** is how C++ code adds
  its own drawing to it.
- **`grabWindow`**: renders the QML window to an image. The performance table uses it to include
  the drawing time.
- **O(connections x nodes)**: the cost grows with the product of both counts. Doubling the graph
  makes one update about 4 times slower.
- **Ownership, headless, id**: as in the Python note.

## What blocks it in the current C++ API

References checked against `master` on 2026-12-07. Ranked by how much each blocks a QML
view and how much work it needs.

| # | Obstacle | Where | 3.x without an API break? |
|---|---|---|---|
| 1 | `QWidget *embeddedWidget()` is pure virtual. The core header includes `QWidget`. `NodeRole::Widget` is read by the model and the geometry. | `NodeDelegateModel.hpp:9,143`; `Definitions.hpp:34`; `DataFlowGraphModel.cpp:315-316`; `DefaultHorizontalNodeGeometry.cpp:47,75,216` | Partly: add a non-pure hook. Removal is v4. |
| 2 | Undo commands take `BasicGraphicsScene *` and read the selection from graphics items. The scene owns the `QUndoStack`. | `UndoCommands.hpp:19-130`; `UndoCommands.cpp:52-66,102,257,288,306,432`; `BasicGraphicsScene.hpp:70` | Yes: new id-based commands and a controller beside the old ones. |
| 3 | The geometry writes node size into the model. The geometry API is widget-based. | `AbstractNodeGeometry.cpp:28-31`; `AbstractNodeGeometry.hpp:71,77` | No. Behaviour change (#568). |
| 4 | One CMake target links Widgets, Gui and OpenGL. OpenGL appears only as an include. | `CMakeLists.txt:59,170-172`; `GraphicsView.cpp:27` | OpenGL removal: yes, with a packaging note. A split: unverified. |
| 5 | Coarse signals. `nodeUpdated(NodeId)` has no roles. There is no port-change signal. Port changes are public methods. | `AbstractGraphModel.hpp:220-252,263,269` | Yes: new signals are additive. |
| 6 | Groups live in the scene. | `BasicGraphicsScene.hpp:116-171` | No. Model groups are #539 (v4). |
| 7 | Qt 5 support. CI builds Qt 5. A QML module is Qt 6 only. | `CMakeLists.txt:54-56` | Yes: Quick module Qt 6 only, core keeps Qt 5. |
| 8 | Styles are a static singleton with QPainter-oriented JSON. | `StyleCollection.hpp:12-39`; `NodeStyle.hpp` | Yes: an adapter can read them. |
| 9 | Ids are `unsigned int`. QML needs `uint`, `double` or a string. | `Definitions.hpp:93,98` | Yes: solved in the adapter. |
| 10 | One export macro for one library. | `Export.hpp:28-34` | Yes. |

Not run: whether removing the OpenGL link breaks a consumer that relies on it transitively
[unverified]. Whether a new virtual changes the ABI [unverified].

## Proposed approach

I compared three paths.

- Path A: a Qt 6 `QtNodesQuick` module on the 3.x core as is. Fast, but it freezes two views
  with two geometries and two selection systems. It still pulls Widgets through the core target.
- Path B: a v4 core without widgets (`QtNodesCore`), with `QtNodesWidgets` and `QtNodesQuick`
  on top. Long, and it breaks every user delegate model.
- Path C: link to existing QML projects and answer open issues. No code change.

I suggest path C now, then path B. The additive 3.x steps of path A act as the
bridge:

1. Add port-change and role-carrying update signals next to the old ones.
2. Add id-based undo commands and a controller with a selection set. Test it headless.
3. Make `embeddedWidget()` non-pure and add an optional per-view hook.
4. Check that the OpenGL link is unused, then remove it.
5. Spike a `QtNodesCore` target without Widgets. List every compile error with file and line.
   That list sizes v4.

For the view itself, the experiment suggests list models with an id-to-row hash and one item per
connection with C++ hit testing. A single C++ item that draws all connections is an idea only.
It was not tested.

PR #449, which is closed, would not fit the core target in its current form. The reasons are the raster
bridge, the PUBLIC Quick link, the endless repaint and the leaked events. A bridge for apps that
need the widget editor inside QML today could live outside the core target.

## Open decisions

Ranked.

| Rank | Decision | Note |
|---|---|---|
| 1 | Is a QML view a v4 goal at all? | Everything else depends on it. |
| 2 | Replace `QWidget *embeddedWidget()` with per-view factories? | Breaks every user delegate model. In 3.x: make it non-pure first? |
| 3 | Who owns node size (#568)? | |
| 4 | Undo and selection in a core controller or in each view? | A controller can start in 3.x as an additive class. |
| 5 | Library split (Core, Widgets, Quick) and target names. Remove the OpenGL link in 3.x? | |
| 6 | Graph in QML: list models plus per-connection items, or a QObject per element? | Both work elsewhere. |
| 7 | Qt 5 in v4? | A QML view would be Qt 6 only. |
| 8 | Should `nodeUpdated` carry roles, and should `AbstractGraphModel` get port signals? | New signals are additive. Changing old ones is a source break. |
| 9 | Id type for QML: `unsigned int` exposed as `uint` or `double`, `qint64`, or string. | |
| 10 | PR #449 is closed. Should an out-of-tree bridge for apps that need the widget editor inside QML live somewhere? | |
| 11 | Answer #520 and #95. Contact the NodeEditor-QML author. | |

These decisions overlap with the Python bindings research (widget factory, library split, id
type). See `python-bindings.md` in this directory.

## How you can help

- Fix the out-port press bug in an experiment and measure again at 2000 connections with an
  id-to-row hash.
- Try one C++ `QQuickItem` that draws all connections with QSG geometry. Compare with a `Shape`
  per connection at 500, 1000 and 2000 connections.
- Compare C++ hit testing with `containmentMask` and JS sampling.
- Prototype id-based undo commands and a selection set in a controller that does not use
  `BasicGraphicsScene`. Cover create, delete, connect, disconnect and move with headless Catch2
  tests.
- Prototype an additive port-change signal and a role-carrying update signal. Prove with a test
  that each fires once per change.
- Spike a `QtNodesCore` target without Widgets and post the list of compile errors.
- Check the OpenGL link: remove `#include <QtOpenGL>` and the `OpenGL` component in a branch, and
  run the build and `test_nodes` on Qt 5 and Qt 6.
- Test what was not run: Qt 5.15, Linux, Windows, a real GPU window, high DPI, touch, keyboard
  focus in text fields, ids of 2^31 or more in QML, WebAssembly.
- Build and run QuickQanava, Meshroom, NodeLink and QmlNodeEditor. The research only read them.
- Comment on the open decisions above in #95 or #520.

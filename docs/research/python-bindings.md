# Python bindings for QtNodes: research

These are my research notes on a Python binding for QtNodes. They are not a promise. I have not
decided yet to build one.

Evidence tags:

- [verified]: read in code, or run.
- [read]: taken from docs, a README, a web page or the GitHub API.
- [unverified]: estimate, or not checked.

I did the research on 2026-11-29 and 2026-12-01 (QtNodes 3.2.2 and 3.3.0). I checked the header
references below again against `master` on 2026-12-07 (3.4.0 and later fixes).

## Goal

I want Python users to get the current C++ library, not a port of it. Issue #109 asked for this
in 2017. `README.rst` lists "Python bindings with PySide6" under "Help Needed". I wanted to
know:

- Is there something to reuse?
- Which binding technology fits?
- What in the C++ API blocks a binding?
- What should the v4 core (#539, #568) do to stay bindable?

## Status

No binding exists in this repository. I built a prototype outside the repository. It is a
Shiboken6 module with 216 lines of typesystem XML and 144 lines of glue C++ [verified]. It wraps
32 classes and enums and 11 functions [verified]. It passes 16 pytest-qt tests offscreen in
0.4 s [verified]. The prototype code is not in the repo. It needs a small C++ patch for the node
registry, which is also not in the repo. I ran it on macOS only.

### What a wheel is, and why it matters here

Python users install packages with `pip install qtnodes`. For pure-Python packages, pip copies
the files. A binding contains compiled C++ code, so pip needs either a compiler and the Qt
headers on the user's machine, or a ready-built package. A wheel (a `.whl` file) is that
ready-built package. It is a zip archive with the compiled module inside. pip unpacks it and
nothing is compiled on the user's machine.

A wheel is built for one operating system and one CPU architecture. A release then needs one
wheel for each of these: Linux x86_64, Linux aarch64, macOS arm64 (or universal2) and Windows
x64.

A wheel is also tied to a Python version, unless it uses the stable ABI (`abi3`). A wheel tagged
`cp310-abi3` loads in Python 3.10 and newer. Shiboken can produce such wheels [verified for the
prototype build]. This gives one wheel per platform, not one per platform and Python version.

A binding wheel needs two more things:

- It must contain `libQtNodes`, because the module links to it. It must not contain Qt, PySide6
  or Shiboken. Those come from the user's PySide6 install. The tools `auditwheel` (Linux) and
  `delocate` (macOS) check this and copy libraries into the wheel.
- The Qt in the wheel must be the exact Qt that the user's PySide6 wheel ships. A PySide6 wheel
  has the Qt libraries but no headers. I built the prototype with headers from a separate Qt
  install of the same version, and linked it to the libraries of the wheel [verified, macOS]. I
  have not checked Linux and Windows.

The wheels would be built in CI (`cibuildwheel`, `scikit-build-core`) and uploaded to PyPI.
This is why platforms and the PySide6 version policy are open decisions below.

## Findings

### Existing Python projects

| Project | What it is | Tag |
|---|---|---|
| `klauer/qtpynodeeditor` | Pure-Python port of the QtNodes v2 API, not a wrapper. BSD-3. Uses qtpy. 6748 lines of Python. Last commit 2024-12-15 (v0.3.3). | [verified] |
| `SpatialGraphics/SpatialNode` | Pure-Python rewrite of the v3 API, PySide6, MIT. 10 stars. | [read] |
| `nodeeditor` (PyPI), `nodeeditor-qtpy`, `QNodeEditor` | Separate pure-Python editors, not QtNodes. | [read] |

- No Shiboken, SIP or pybind11 binding of QtNodes was found on GitHub or PyPI. [read]
- `qtpynodeeditor` has no C++ and no wrapper code to reuse. Only ideas, examples and test
  topics can be reused. [verified]
- Its base is QtNodes `master` between tags 2.1.2 and 2.1.3. Its JSON uses v2 style uuid ids and
  cannot be read by C++. [verified]
- In #109 its author wrote that wrapping the C++ library "would result in a not-so-Pythonic
  library and make packaging/releasing quite a pain". [verified]
- The PyPI names `qtnodes`, `QtNodes`, `pyqtnodes` and `pyside6-qtnodes` were free on
  2026-11-29. [verified]

### Technology

Recommended: Shiboken6 with PySide6, Qt 6 only. [read, partly verified by the prototype]

- The public API is mostly `QObject` classes, Qt signals and virtuals that Python overrides.
  Shiboken and SIP generate these with native Qt-for-Python types. [read]
- PySide6 is LGPL. PyQt6 is GPL or commercial. [read]
- Shiboken wheels can be abi3 (`cp310-abi3`): one wheel per platform. [verified for the
  prototype build; PySide6 wheels are abi3 [verified]]
- PySide2 (Qt 5) has no release after 5.15.2.1 (2022-01-14). [read]
- pybind11 and nanobind need hand-written casters and trampolines for Qt types, signals and
  virtuals. This was not tried. [unverified]

### Prototype results

Setup: Apple M1 Pro, 8 cores, 16 GB, macOS 26.6.2, Apple clang 21.0.0, CMake 4.5.1, Python
3.12.16, PySide6-Essentials, shiboken6 and shiboken6-generator 6.12.0, headers from Homebrew Qt
6.12.0. [verified]

- Python subclasses of `NodeDelegateModel` and `NodeData` work. 10 virtuals of
  `NodeDelegateModel` and all pure virtuals of `AbstractGraphModel` were overridden in Python.
  [verified]
- Registry, `DataFlowGraphModel`, scene and view work. Data propagates between Python nodes.
  Save and load use the C++ JSON format. Undo, redo, copy and paste work. [verified]
- `AbstractGraphModel` subclassed in Python works with `BasicGraphicsScene`. [verified]
- `std::shared_ptr<NodeData>` and `std::shared_ptr<NodeDelegateModelRegistry>` needed custom
  conversions in the binding. The `smart-pointer-type` rule does not accept a Python object.
  [verified]
- No leak in 300 build-and-destroy cycles. 12 000 updates through a chain grew RSS by under
  2 MB. Embedded widgets were deleted once. [verified]
- Signals with `NodeId` or `PortIndex` arguments fail until the typedef names are registered for
  the `unsigned int` converter. [verified]
- Wheels do not ship Qt headers. A build needs a second Qt install of the same version for
  headers. [verified]
- Not run: Linux, Windows, cibuildwheel, custom painters and geometry from Python, groups,
  threads. [unverified]

### Benchmark against `qtpynodeeditor` 0.3.3

Same machine, same PySide6 6.12.0, offscreen. Each number is a median of 5 fresh processes,
except the clone at N=5000 (1 run). [verified]

What the terms mean:

- **N**: the number of nodes in one chain. The first node is a source. Each of the other N-1
  nodes adds 1 to its input and is connected to the node before it.
- **Build**: the time to create that chain from Python. It adds N nodes and N-1 connections.
  The binding asks the model `connectionPossible()` before each `addConnection()`, like the
  editor does. The clone creates a connection with one call.
- **Load**: the time to read a JSON text into a new, empty model. For the binding it includes
  parsing the JSON, sorting the connections (see "Limits found by running") and `load()`. For
  the clone it includes parsing and `__setstate__()`.
- **Save**: the time to turn the graph into JSON text. For the binding it includes copying the
  C++ result into a Python `dict`, then `json.dumps()`.
- **RSS growth**: RSS is the resident set size, the RAM that the process holds. It is read with
  `psutil`. Growth is the RSS after the build minus the RSS before it, in MB (million bytes).
  It shows how much memory the chain costs.
- **Median of 5 fresh processes**: each case ran 5 times, each time in a new Python process. The
  table shows the middle value, so one slow run does not change it.
- **Offscreen**: Qt runs without a screen. No window is shown.
- **Scene and model**: "model" is a `DataFlowGraphModel` alone, with no graphics. "Scene" adds a
  `DataFlowGraphicsScene`, which creates a graphics item for every node and connection. The
  clone always creates graphics, so "binding, scene" is the fair comparison with it.

| N | Impl | Build ms | Load ms | Save ms | RSS growth MB |
|---|---|---|---|---|---|
| 100 | binding, model | 1.8 | 2.4 | 1.1 | 0.7 |
| 100 | binding, scene | 13.9 | 12.2 | 1.0 | 4.4 |
| 100 | qtpynodeeditor | 280.1 | 36.7 | 0.4 | 21.7 |
| 500 | binding, model | 9.3 | 10.9 | 4.5 | 3.2 |
| 500 | binding, scene | 60.9 | 58.8 | 4.4 | 7.5 |
| 500 | qtpynodeeditor | 693.0 | 433.8 | 2.1 | 33.5 |
| 1000 | binding, model | 21.9 | 21.6 | 8.8 | 6.2 |
| 1000 | binding, scene | 124.2 | 118.3 | 8.4 | 11.6 |
| 1000 | qtpynodeeditor | 2420.6 | 2130.7 | 4.3 | 49.0 |
| 5000 | binding, model | 357.8 | 159.6 | 42.9 | 30.4 |
| 5000 | binding, scene | 929.4 | 668.6 | 42.4 | 43.7 |
| 5000 | qtpynodeeditor | 209623.8 | 201361.1 | 22.1 | 115.6 |

- Build, binding with a scene against the clone: 20 times faster at N=100, 11 times at N=500,
  20 times at N=1000 and 226 times at N=5000.
- Propagation is one value change at the first node that travels to the last node (average of
  5 changes). I measured it only at N=100 and 500, because longer chains overflow the stack (see
  below). With a scene it is 2.7 times faster than the clone, and 31 to 38 times faster headless.
- Save is the one case where the clone wins, by about 2 times. The binding copies a
  `QJsonObject` into a Python `dict`.
- Import takes 73 ms against 134 ms. First painted window takes 334 ms against 395 ms.
- The binding's JSON is about 20 % smaller (numeric ids instead of uuid strings).
- The clone at N=5000 has 1 run. The second run stalled and was stopped.

### Limits found by running

- Data propagation nests calls. Take a chain `A -> B -> C -> D`. When `A` emits `dataUpdated`,
  the call stack looks like this [verified, read in `DataFlowGraphModel.cpp:65`, `:683-695` and
  `:491-513`]:

  ```
  A emits dataUpdated(0)                    a Qt signal, connected directly
   lambda (DataFlowGraphModel.cpp:65)
    onOutPortDataUpdated(A)
     setPortData(B, In, ...)
      B->setInData(data)
       B emits dataUpdated(0)               B's setInData emits it, inside the call
        lambda
         onOutPortDataUpdated(B)
          setPortData(C, In, ...)
           C->setInData(data)
            C emits dataUpdated(0)
             ... the same steps for D
  ```

  Every hop waits for the next one. Nothing returns before the last node is done, so the stack
  grows by the frames of one hop per node. A hop has the Qt signal call, the lambda,
  `onOutPortDataUpdated()`, `setPortData()` and `setInData()`. Two things cause this: a node
  emits `dataUpdated` from inside `setInData()`, and the signal is connected directly on one
  thread, so nothing is queued.
- With Python nodes, a chain of 500 works and a chain of 700 crashes with SIGSEGV on the default
  8 MB stack. The same happens in `qtpynodeeditor`. With a 64 MB stack the binding handled 1000
  and crashed at 5000. [verified] A Python node runs in the interpreter, so each hop uses more
  stack than in C++. I did not measure how much more.
- With C++ nodes only (the test nodes of `test/include/TestDataFlowNodes.hpp`), a chain of
  12 000 works and a chain of 14 000 crashes with SIGSEGV. Release build, macOS 26.6.2 on arm64,
  Apple clang, 8 MB main-thread stack, offscreen. I did not look for the exact limit and did not
  run other platforms. [verified]
- It is a stack overflow. With a 64 MB stack, C++ chains of 14 000 and 50 000 work, and a chain
  of 100 000 crashes. [verified]
- So the limit is a property of the C++ core, not of the binding. A real graph rarely has a chain
  of 12 000 nodes. Python nodes make it much easier to hit.
- `DataFlowGraphModel::save()` writes nodes and connections in `unordered_set` hash order. Load
  adds connections in file order and each one propagates. N=5000 crashed in both binding modes.
  Sorting connections by `outNodeId` before load fixed it (0.16 s). [verified]
- PySide's `QGraphicsItem.parentItem()` gives Python ownership of the result. Walking
  `scene.items()` and calling it on an embedded widget proxy deleted a `NodeGraphicsObject`
  twice and crashed. [verified]
- A Python exception in an override is re-raised in the Python caller for wrapped methods. It
  goes to `sys.excepthook` when it came through a signal. The graph stays usable. [verified]

## Terms

- **Shiboken6**: the tool that reads C++ headers and generates the Python module. **PySide6** is
  the official Python package for Qt, and it also contains Shiboken.
- **Typesystem XML**: the file that tells Shiboken which C++ classes and functions to wrap and
  how to convert types.
- **Glue**: the C++ code that I write by hand for what Shiboken cannot generate, such as the
  `shared_ptr` conversions.
- **Headless**: running without any graphics or window.
- **pytest-qt**: a pytest plugin for tests of Qt code.
- **Propagation**: sending new data from a node to the nodes connected to it, as
  `DataFlowGraphModel` does.
- **SIGSEGV**: the crash of a process after an invalid memory access. Here it is a stack
  overflow from nested calls that go too deep.
- **Ownership**: which side deletes an object, C++ or Python. A wrong rule gives a leak or a
  double delete.
- **moc**: Qt's meta-object compiler. It generates the code for signals, slots and
  `Q_NAMESPACE`.
- **Stubs (`.pyi`)**: files with type hints, so editors and `mypy` know the API of the module.
- **manylinux**: a standard old Linux base for wheels, so that they run on most distributions.

## What blocks it in the current C++ API

References checked against `master` on 2026-12-07. "3.x" means an additive C++ change.
"v4" means a breaking change.

| Place | Problem | Fix |
|---|---|---|
| `NodeDelegateModelRegistry.hpp:43-67` | `registerModel` exists only as templates. Python cannot call them. | 3.x: non-template `registerModel(name, creator, category)` and `registeredModelNames()` |
| `DataFlowGraphModel.hpp:97` | `delegateModel<T>()` is a template. Python cannot get its node object back. | 3.x: non-template `delegateModel(NodeId)` |
| `NodeDelegateModelRegistry.hpp:24-25,98` | `unique_ptr` and `std::function` in the API. Shiboken drops these functions. | binding glue |
| `NodeDelegateModel.hpp:130-131` | `setInData` and `outData` use `std::shared_ptr<NodeData>`. | binding conversion |
| `NodeDelegateModel.hpp:143` | `embeddedWidget()` returns `QWidget *`. Needs an ownership rule. | binding rule now; v4 per-view factory |
| `Definitions.hpp:16-19` | `Q_NAMESPACE` needs moc output, so the module must link `QtNodes`. | build |
| `Definitions.hpp:111-128` | `ConnectionId` is an aggregate with no hash and no 4-argument constructor for Python. | binding rule |
| `DataFlowGraphicsScene.hpp:30-31` | `save()` and `load()` open a file dialog. | 3.x: path overloads |
| `UndoCommands.hpp:37,110-112` | `DeleteCommand` takes only the scene. `MoveNodeCommand` has an id-set constructor. | 3.x: id-based `DeleteCommand` and node selection by id |
| `BasicGraphicsScene.hpp:68` | `setNodeGeometry` takes `unique_ptr`. | milestone 2: ownership-transfer rule |
| `BasicGraphicsScene.hpp:116-171` | Groups use graphics object pointers. | wait for model groups (#539) |
| `DataFlowGraphModel.cpp:597-612` | `save()` iterates `unordered_set` containers. | 3.x: sorted order (needs a decision) |
| `DataFlowGraphModel.cpp:683-695` | Propagation nests one call chain per hop. The depth limit is about 500 to 700 hops with Python nodes and between 12 000 and 14 000 with C++ nodes. | v4: iterative propagation, if Python users need long chains |
| `DataFlowGraphModel.cpp:41` | `connections()` scans per call. Propagation is O(N * E). The cost is [unverified]. | 3.x: internal index |
| `include/QtNodes/NodeGeometry` | Forwards to `internal/NodeGeometry.hpp`, which does not exist. No forwarding headers for `AbstractNodeGeometry`, `DefaultHorizontalNodeGeometry`, `DefaultVerticalNodeGeometry`, `DefaultConnectionPainter`. | 3.x |
| `NodeStyle.hpp:3`, `DataFlowGraphModel.hpp:11,15`, `ConnectionIdUtils.hpp:5`, `UndoCommands.hpp:6`, `AbstractNodeGeometry.hpp:6-8`, `AbstractNodePainter.hpp:3`, `AbstractConnectionPainter.hpp:3`, `GroupGraphicsObject.hpp:8`, `DefaultNodePainter.hpp:5`, `NodeGraphicsObject.hpp:6-8` | Qt includes without the module prefix (`<QIcon>`). The generator failed until each Qt module directory was added. | 3.x: `<QtGui/QIcon>` style |
| `NodeDelegateModelRegistry.hpp:71-96` | Type converters are under `#if 0`. A feature gap, not a binding item. | decision |

Painters and graphics objects (`AbstractNodePainter`, `AbstractConnectionPainter`) take
graphics objects. Python painters need an id-based API in v4. Graphics internals are not wrapped.

## Proposed approach

1. Wrap the C++ library as it is. Fix only what blocks a binding. Fix it in the binding first,
   in C++ second, and only additively.
2. Use Shiboken6 with PySide6, Qt 6 only, abi3 wheels, one per platform.
3. Add a `python/` directory with the typesystem, glue and a CMake build that uses
   `Shiboken6Tools`. Add the 16 tests. Name the module `qtnodes`.
4. Land the small 3.x C++ changes, each as its own PR with tests:
   - non-template registry call and `delegateModel(NodeId)`;
   - module-prefixed Qt includes;
   - the broken `NodeGeometry` header and missing forwarding headers;
   - path overloads for `save()` and `load()`;
   - id-based delete and select;
   - sorted save order;
   - an internal connection index.
5. Optionally ship a 70-line pure-Python layer (`inputs`, `outputs`, `compute()`, `widget()`).
   It cut a small editor from 64 lines to 26 lines in the prototype. [verified]
6. Leave to v4: iterative propagation (if long chains matter), a per-view widget factory, painters and geometry with
   ids, groups in the model (#539), a Core and Widgets split.

Milestone 1 [estimate]: about 9.5 days of work. It covers the registry patch, includes,
`python/`, the tests, a macOS and Linux wheel job, the Python layer, one example and a first doc
page. Milestone 2 [estimate]: two to three weeks. It covers Windows, stubs, path save and load,
custom geometry and PyPI.

Risks:

- The Qt in the module and in `libQtNodes` must be the exact Qt of the PySide6 wheel. The
  prototype relinked to the wheel's Qt on macOS [verified]. Linux and Windows [unverified].
- Each PySide6 minor may need a new wheel. [unverified]
- v4 will break the binding while it is new (#539, #568, the widget factory, the split).
- A bug in a Python node can be a segfault, not a traceback.
- CI cost: 4 or 5 wheel builds per release. shiboken6-generator needs about 300 MB. [estimate]

## Open decisions

Ranked.

| Rank | Decision | Note |
|---|---|---|
| 1 | Are Python bindings a goal for 3.x now, or only after v4? | The prototype suggests 3.x is enough for a useful binding. |
| 2 | Accept the additive 3.x changes, registry and `delegateModel` first. | |
| 3 | Where the binding lives (`python/` here or a separate repo), the PyPI and import name, and contact with the `qtpynodeeditor` author. | |
| 4 | Shiboken6 and PySide6 only (no PyQt6, PySide2, Qt 5). | |
| 5 | Platforms and PySide6 version policy. | |
| 6 | Ship the pure-Python layer or only the raw API. | |
| 7 | Save in sorted order. | Changes file order, not meaning. |
| 8 | Iterative propagation in 3.x or only in v4. | Changes the order of `setInData()` calls. Only needed if chains of thousands of nodes matter. |
| 9 | Widget factory, Core and Widgets split, ownership rules and id type in v4. | Shared with the QML view research. |
| 10 | Add type converters. | |

## How you can help

- Build the prototype on Linux (manylinux_2_34) or Windows (MSVC). Report where Shiboken, the Qt
  header setup or the wheel linking fails. This is the largest open risk.
- Check how other Shiboken projects outside Qt ship wheels and get Qt headers on Linux and
  Windows. I have not done this.
- Ask the PySide6 project which PySide6 versions a module built on 6.N may load with.
- Send small PRs for the additive items, each with a Catch2 test: the `NodeGeometry` header, the
  Qt include prefixes, path overloads for `save()` and `load()`.
- If you know pybind11 or nanobind well, try the same three classes and compare the glue size.
- Comment on the open decisions above in a GitHub issue.

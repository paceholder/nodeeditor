# AGENTS.md

This file provides guidance to coding agents when working with code in this repository.

## Writing style

Write short, simple technical English. One idea per sentence. No filler or marketing words.
This applies to answers, code comments, commit messages and docs.

## Project overview

QtNodes is a Qt-based C++ library for building node graph editors. It separates graph data
(`AbstractGraphModel`) from visualization (`BasicGraphicsScene`/`GraphicsView`). It supports
generic graph editing and a data-flow paradigm with automatic propagation. The minimum supported Qt
version is the oldest one CI tests: Qt 5.15.2. Any Qt 6 is supported; CI tests Qt 6.9.2. Older
Qt 5 versions may build with a CMake warning. Keep `CMakeLists.txt`, `README.rst`, `installation.rst` and this
file in sync with the CI matrix.

## Build and test

```bash
cmake -S . -Bbuild -DCMAKE_BUILD_TYPE=Release -DUSE_QT6=ON   # Qt6 (default); -DUSE_QT6=OFF for Qt5
cmake --build build
cmake --build build --target test_nodes                      # tests only
./build/bin/test_nodes                                       # all tests
./build/bin/test_nodes "[core]"                              # by Catch2 tag, e.g. [core] [graphics]
cd build && ctest --output-on-failure                        # via ctest (Linux headless: xvfb-run -a ctest ...)
```

CMake options: `BUILD_TESTING`, `BUILD_EXAMPLES`, `BUILD_DOCS`, `BUILD_SHARED_LIBS`, `USE_QT6`.

Tests use Catch2 3.x in one executable, `test_nodes`. An installed 3.x is used, else v3.7.1 is
downloaded. An installed 2.x is ignored. Helpers are in
`test/include/`: `TestGraphModel`, `UITestHelper`, `TestDataFlowNodes`, `ApplicationSetup`.

CI (`.github/workflows/cmake_build.yml`): Linux/gcc/Qt5, macOS/clang/Qt6, Windows/MSVC/Qt5 and
Qt6. Apple Clang builds with `-Werror`.

## Architecture

Model-View. The model is the single source of truth. The scene and view only observe model
signals.

- **Model state changes go through the model.** Change the graph with model calls or undo
  commands (`UndoCommands.hpp`). The graphics layer follows the model signals.
- `AbstractGraphModel`: pure virtual graph. Node and connection CRUD, data queries by
  `NodeRole`/`PortRole`. It can run headless, without a scene.
- `DataFlowGraphModel`: concrete model for the data-flow paradigm. It owns one
  `NodeDelegateModel` per node and propagates data through connections. Loops are disabled.
- `NodeDelegateModel`: node logic for `DataFlowGraphModel`. It defines ports, data types and
  embedded widgets, receives data in `setInData()` and signals `dataUpdated(PortIndex)`.
  Subclasses are registered in `NodeDelegateModelRegistry`.
- Graphics: `BasicGraphicsScene` (owns the `QUndoStack`), `DataFlowGraphicsScene` (JSON
  save/load, context menu), `GraphicsView` (zoom, pan, copy/paste, shortcuts).
- Customization by inheritance: `AbstractNodeGeometry`, `AbstractNodePainter`,
  `AbstractConnectionPainter`.
- Styling: JSON styles via `NodeStyle`, `ConnectionStyle`, `GraphicsViewStyle`, managed by the
  `StyleCollection` singleton.
- Serialization: the `Serializable` interface, `save()`/`load()` with `QJsonObject`.
  Read ids from JSON with `jsonValueToUInt32()`, never `toInt()`. `toInt()` returns 0 for
  ids of 2^31 or more.

Core types: `NodeId` and `PortIndex` are `unsigned int` (`InvalidNodeId` is the maximum
value). `PortType` is `In`, `Out` or `None`. `ConnectionId` is
`{outNodeId, outPortIndex, inNodeId, inPortIndex}`.

Directories: `include/QtNodes/internal/` (public headers), `src/`, `test/src/` and
`test/include/`, `examples/`.

## Code style

Enforced by `.clang-format`.

- 4 spaces, no tabs, 100 columns.
- Brace on a new line after class, struct and function. Same line after control statements.
- Pointer alignment right (`int *p`). No namespace indentation.
- `#pragma once` in all headers. Everything is in `namespace QtNodes`.
- Members are prefixed with `_` (`_value`).
- Includes go in three groups, separated by a blank line: local headers (`"..."`), then Qt
  (module-prefixed, `<QtCore/QString>`), then the C++ standard library (`<memory>`).
- `QT_NO_KEYWORDS` is defined. Use `Q_EMIT`, `Q_SIGNALS`, `Q_SLOTS`, `Q_FOREACH`.

## C++ standard

The sources use C++17, and Qt 6 requires it. The standard is declared only in the
`QT_NODES_DEVELOPER_DEFAULTS` block of `CMakeLists.txt`. Do not set it for consumers. Projects
that include QtNodes choose their own standard.

## Tests and docs

- Test titles state the rule they prove in words.
- A bug fix comes with a regression test that fails without the fix.
- Update `docs/` and `README.rst` when a change alters what they describe.
- Do not silently change recorded behavior or settle an open design decision. Ask.

## Commits and releases

- One logical change per commit.
- No `Co-Authored-By` lines or other attribution trailers in commit messages.
- Do not push, tag or delete remote branches unless asked.
- Versions follow semver. A tag on a later commit must have a higher version than the tags
  before it. Never move or delete a published tag.
- Branches: `master` (latest dev state) is the only long-lived branch. Every release is a tag
  (`x.y.z`). Older versions are tags too (`1.0`, `2.*`).

### Version

- The only source of the version is `project(QtNodesLibrary VERSION x.y.z)` in `CMakeLists.txt`.
  The version header, the package version file, the library version and the docs read it from
  there. Do not write the version by hand anywhere else.
- `CITATION.cff` (`version` and `date-released`) and the git tag are copies that cannot be
  generated. `cmake/CheckVersion.cmake` compares `CITATION.cff` with `project()`, and CTest runs
  it. Add any new copy to that script.
- Change the version only to prepare a release, in any commit. Then run
  `cmake -P cmake/Tag.cmake`. It creates the annotated tag from `project()` and refuses a version
  that is not higher than every local and remote tag. Tag and push only when asked.

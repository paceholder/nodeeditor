QtNodes
#######

.. image:: https://github.com/paceholder/nodeeditor/actions/workflows/cmake_build.yml/badge.svg
   :target: https://github.com/paceholder/nodeeditor/actions/workflows/cmake_build.yml

Introduction
============

**QtNodes** is conceived as a general-purpose Qt-based library aimed at
developing Node Editors for various applications. The library could be used for
simple graph visualization and editing or extended further for using the
`Dataflow paradigm <https://en.wikipedia.org/wiki/Dataflow_programming>`_ .

The library is written using the Model-View approach. The whole graph structure
is defined by a class derived from ``AbstractGraphModel``.  It is possible to
create or add Nodes and Connections. The underlying data structures could be of
any arbitrary type or representation.

An instance of ``AbstractGraphModel`` could or could not be attached to
specialized ``QGraphicsScene`` and ``QGraphicsView`` objects. I.e. the so-called
"headless" `modus operandi` is possible.

Documentation
=============

`Read the Docs for QtNodes <https://qtnodes.readthedocs.io/>`_

Warning
  Many classes were changed in the version ``3.0``. If you had a large project
  based on ``2.x.x``, make sure you read the documentation first and see the
  examples before checking out the new code.

Versions
--------

The branch ``master`` contains the latest dev state. There are no release branches.
Every release is a git tag with the version number, for example ``3.2.2``. To use a release,
check out its tag. Older versions are tags too: ``1.0`` and ``2.*`` (the last ``2.x.x``
release is ``2.2.4``). Release notes for the ``3.1`` to ``3.4`` lines are on the GitHub
Releases page: https://github.com/paceholder/nodeeditor/releases.


.. contents:: Navigation
    :depth: 2


Data Flow Paradigm
==================

The extended model class ``DataFlowGraphModel`` allows to register "processing
algorithms" represented by nodes and is equipped with a set of Qt's signals and
slots for propagating the data though the nodes.

The node's algorithm is triggered upon arriving of any new input data. The
computed result is propagated to the output connections. Each new connection
fetches available data and propagates is further. Each change in the source node
is immediately propagated through all the connections updating the whole graph.


Supported Environments
======================

Platforms
---------

* Linux (x64, gcc, Qt 5.15.2) |ImageLink|
* macOS (Apple Clang, Qt 6.9.2) |ImageLink|
* Windows (MSVC, Qt 5.15.2 and Qt 6.9.2) |ImageLink|

.. |ImageLink| image:: https://github.com/paceholder/nodeeditor/actions/workflows/cmake_build.yml/badge.svg
   :target: https://github.com/paceholder/nodeeditor/actions/workflows/cmake_build.yml


Dependencies
------------

* Qt: minimum 5.15.2, or any Qt 6. CI tests Qt 5.15.2 and Qt 6.9.2. Older Qt 5 versions may
  build, but are not tested in automatic continuous integration pipelines; CMake prints a
  warning.
* CMake 3.13
* Catch2 3.x (tests only; an installed 3.x is used, otherwise it is downloaded)


Current State (v3)
==================

* Model-based graph
* Headless mode
  You can create, populate, modify the derivative of ``AbstractGraphModel``
  without adding it to the actual Flow Scene.  The library is now designed to be
  general-purpose graph visualization and modification tool, without
  specialization on only data propagation.
* Automatic data propagation built on top of the graph-model code
  The library could be used for both pure graph visualization purposes and for
  originally implemented data propagation.
* Dynamic ports
* Datatype-aware connections
* Embedded Qt widgets
* One-output to many-input connections
* JSON-based interface styles
* Saving scenes to JSON files
* Custom Node Geometry
* Custom connection painters with optional bounds for fast scene queries
* Vertical and Horizontal graph layouts
* Undo/Redo, Duplication (CTRL+D)


Building
========

C++ standard
------------

The sources use C++17 and Qt 6 requires it, so build with C++17 or newer. QtNodes does not
impose a standard on projects that include it. Your project sets it, for example with
``set(CMAKE_CXX_STANDARD 17)``, so that all of its targets stay consistent.

Set this option to false if you want to build with Qt5 version instead of Qt6:

::

   USE_QT6

   mkdir build && cd build && cmake .. -DUSE_QT6=on
   or
   mkdir build && cd build && cmake .. -DUSE_QT6=off

For building a static lib use:

::

    cmake .. -DBUILD_SHARED_LIBS=off

See the "Shared and static library" section of the installation docs
(``docs/getting-started/installation.rst``) for what the library defines and what to avoid.

Linux
-----

::

  git clone git@github.com:paceholder/nodeeditor.git
  cd nodeeditor
  mkdir build
  cd build
  cmake ..
  make -j && make install


Qt Creator
----------

1. Open `CMakeLists.txt` as project.
2. `Build -> Run CMake`
3. `Build -> Build All`
4. Click the button `Run`

.. note::
   The project includes unit tests built with Catch2 3.x. An installed Catch2 3.x is used.
   Otherwise CMake downloads Catch2 3.7.1 (this needs network access). To skip the tests,
   set `-DBUILD_TESTING=OFF` in CMake configuration.


With Cmake using `vcpkg`
^^^^^^^^^^^^^^^^^^^^^^^^

1. Install `vcpkg`
2. Add the following flag in configuration step of `CMake`

::

   -DCMAKE_TOOLCHAIN_FILE=<vcpkg_dir>/scripts/buildsystems/scripts/buildsystems/vcpkg.cmake


Testing
=======

QtNodes includes a comprehensive unit test suite built with Catch2.

**Running Tests**

From the build directory:

::

    # Build tests
    make test_nodes
    
    # Run all tests
    ./bin/test_nodes
    
    # Run specific categories
    ./bin/test_nodes "[core]"        # Core functionality tests
    ./bin/test_nodes "[graphics]"    # Graphics system tests

**Test Coverage**

* Core model operations (node CRUD, connections)
* Signal emission verification (AbstractGraphModel signals)
* Serialization (JSON save/load) 
* Undo system integration
* Graphics scene management
* Connection utilities

For detailed testing documentation, see the `Testing Guide <https://qtnodes.readthedocs.io/en/latest/testing.html>`_.


Help Needed
===========

#. Python bindings with PySide6. See the `research notes <https://github.com/paceholder/nodeeditor/blob/master/docs/research/python-bindings.md>`_.
#. A QML view. See the `research notes <https://github.com/paceholder/nodeeditor/blob/master/docs/research/qml-view.md>`_.

Any suggestions are welcome!


Contribution
============

#. Be polite, respectful and collaborative.
#. For submitting a bug:

   #. Describe your environment (Qt version, compiler, OS etc)
   #. Describe steps to reproduce the issue

#. For submitting a pull request:

   #. Create a proposal task first. We can come up with a better design together.
   #. Create a pull-request. If applicable, create a simple example for your
      problem, describe the changes in details, provide use cases.

#. For submitting a development request:

   #. Describe your issue in details
   #. Provide some use cases.

#. Do not change the version number in a pull request. The maintainer sets it at release,
   see `Releasing`_.

#. I maintain this project in my free time, when I am not busy with my work or
   my family. **If I do not react or do not answer for too long, please ping
   me**.


Citing
======

Use the ``Cite this repository`` button on the GitHub page. It reads ``CITATION.cff``.
Please cite the version you used.

::

    Dmitry Pinaev et al, Qt Nodes, (2013-2026), GitHub repository, https://github.com/paceholder/nodeeditor

BibTeX::

    @misc{Pinaev2026,
      author = {Dmitry Pinaev et al},
      title = {QtNodes. Node Editor},
      year = {2026},
      publisher = {GitHub},
      journal = {GitHub repository},
      howpublished = {\url{https://github.com/paceholder/nodeeditor}}
    }

Releasing
=========

The version is written once, in ``project(QtNodesLibrary VERSION x.y.z)`` in
``CMakeLists.txt``. The version header, the CMake package version, the library version and
the docs read it from there. ``CITATION.cff`` and the git tag hold copies. To release:

#. Set the new version in ``project()`` and in ``CITATION.cff`` (``version`` and
   ``date-released``), in any commit.
#. Run ``cmake -P cmake/Tag.cmake`` on that commit. It creates the annotated tag from the
   version in ``project()``. It stops if the version is not higher than every tag, local and
   on the remote, or if ``CITATION.cff`` differs. Use ``-DREMOTE=<name>`` if your remote is
   not ``origin``.
#. Push the commit and the tag::

     git push origin master x.y.z

``cmake -P cmake/CheckVersion.cmake`` checks that ``CITATION.cff`` and ``project()`` agree. The
tests run it.

Support
=======

If you like the project you could donate me on PayPal |ImagePaypal|_

.. |ImagePaypal| image:: https://img.shields.io/badge/Donate-PayPal-green.svg
.. _ImagePaypal: https://www.paypal.com/paypalme/DmitryPinaev


If you send more than $100, I'll forward $100 to some fund supporting sick
children and report to you back.


Thanks
======

The version 3 was released with a generous help of
`Davide Faconti <https://github.com/facontidavide>`_


Showcase
========

Youtube videos
--------------

.. image:: https://img.youtube.com/vi/pxMXjSvlOFw/0.jpg
   :target: https://www.youtube.com/watch?v=pxMXjSvlOFw

|

.. image:: https://img.youtube.com/vi/i_pB-Y0hCYQ/0.jpg
   :target: https://www.youtube.com/watch?v=i_pB-Y0hCYQ

CANdevStudio
------------

`CANdevStudio <https://github.com/GENIVI/CANdevStudio>`_ is a cost-effective,
cross-platform replacement for CAN simulation software. CANdevStudio enables to
simulate CAN signals such as ignition status, doors status or reverse gear by
every automotive developer. Thanks to modularity it is easy to implement new,
custom features.


.. image:: assets/showcase-candevstudio.png


Chigraph
--------

`Chigraph <https://github.com/chigraph/chigraph>`_ is a visual programming
language for beginners that is unique in that it is an intuitive flow graph:

.. image:: assets/chigraph.png


It features easy bindings to C/C++, package management, and a cool interface.


Spkgen particle editor
----------------------

`Spkgen <https://github.com/fredakilla/spkgen>`_ is an editor for the SPARK
particles engine that uses a node-based interface to create particles effects for
games

.. image:: assets/spkgen.png

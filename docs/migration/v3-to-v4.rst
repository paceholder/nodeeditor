Planned changes for v4: node groups
===================================

Node groups were added in 3.1.4. They work, but their design has limits.
Version 4 will rebuild groups so that the model owns the group data, like
it does for nodes and connections. This page lists the known problems of
groups in 3.x and says why they are not fixed there. How to use groups today is in
:ref:`node-groups`.

.. note::

   The v4 design is not final. Progress is tracked in
   `issue #539 <https://github.com/paceholder/nodeeditor/issues/539>`_.

What is wrong with groups in 3.x
--------------------------------

The scene owns the groups. The model does not know about them. A group is a
``NodeGroup`` that holds raw pointers to node graphics items, and the scene
changes node positions and group state directly. This is against the rule of
the library: the model is the source of truth, and the scene follows it.

The model has no group data, so:

- A group is not saved by ``DataFlowGraphModel::save()``. It is saved by the
  scene.
- Creating a group, ungrouping, adding a node to it, removing a node from it,
  and locking or unlocking a group cannot be undone. Moving a group by drag
  can be undone.
- Undo of a node deletion brings the node back outside its group. A group
  that was deleted and restored loses its name and its id.
- Copy and paste of a group loses its name and lock state.

Other problems:

- ``BasicGraphicsScene::loadItems()`` with a paste position computes the
  offset of a group wrongly, because the group item is always at (0,0). The
  built-in paste does not use this path, so only code that calls
  ``loadItems()`` itself is affected.

Why these are not fixed in 3.x
------------------------------

Each of these problems comes from the same cause: the group state is in the
scene. A correct fix moves it to the model. That changes the public API
(``NodeGroup``, ``childNodes()`` and the group functions of the scene), so it
needs a new major version.

A local fix in 3.x would rewrite code that v4 removes. It would also add more
code to a design we want to leave. So 3.x gets only the fixes that matter to
users today:

- Node moves go through the model again (#516).
- A locked node, or a node of a locked group, can no longer start connections
  (#536).
- Crashes in the group lifetime are fixed (#540): a model reset with a group,
  the double delete of the group item, and a node in more than one group.
- A node that is dragged over a group joins it only if it touches the group
  at the release. A group that is deleted during the drag is not used (#537).
- A visible group does not repaint all the time (#537).
- Two separate drags of the same node are two undo steps (#538).
- ``BasicGraphicsScene::loadItems()`` with a paste position moves plain nodes
  through the model, so the model and the item agree.
- ``GroupGraphicsObject`` is exported. On a Windows shared build, code that
  called its methods did not link.

Use of groups in 3.x
--------------------

Groups are usable. Until v4:

- Do not rely on undo for group changes, except moving a group by drag.
- Do not call ``BasicGraphicsScene::loadItems()`` with a paste position for data that has
  groups. The offset of a group is wrong.
- Keep the group lock on, if you do not want the drag-into-group behavior.

What changes in v4
------------------

- The model holds the group data: a ``GroupId`` per node, and name and lock
  per group. A small helper class, which a model keeps as a member, does the
  bookkeeping, so each model does not need its own.
- ``NodeGroup`` and the pointers between graphics items are removed.
  ``GroupGraphicsObject`` becomes a view that draws a rectangle around the
  nodes of the group.
- Group changes (create, ungroup, join, leave, lock) are undo commands.
- Groups do not nest and cannot be folded.
- Saved scenes keep the ``"groups"`` array, so files of 3.x load in v4.

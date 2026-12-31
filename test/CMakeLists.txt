if (USE_QT6)
  find_package(Qt6 COMPONENTS Test)
else()
  find_package(Qt5 COMPONENTS Test)
endif()

add_executable(test_nodes
  src/TestAbstractGraphModel.cpp
  src/TestAbstractGraphModelSignals.cpp
  src/TestDataFlowGraphModel.cpp
  src/TestNodeDelegateModelRegistry.cpp
  src/TestConnectionId.cpp
  src/TestSerialization.cpp
  src/TestUndoCommands.cpp
  src/TestBasicGraphicsScene.cpp
  src/TestNodeGroup.cpp
  src/TestNodeLabelLayout.cpp
  src/TestNodeNickname.cpp
  src/TestEmbeddedWidgetOwnership.cpp
  src/TestUIInteraction.cpp
  src/TestNodeDrag.cpp
  src/TestLockedNodePress.cpp
  src/TestDataFlow.cpp
  src/TestNodeValidation.cpp
  src/TestCustomPainters.cpp
  src/TestScrollOverWidget.cpp
  src/TestCopyPaste.cpp
  src/TestSerializedItemCommands.cpp
  src/TestVersion.cpp
  src/TestZoomFeatures.cpp
  src/TestLoopDetection.cpp
  src/TestEmbeddedWidgetKeys.cpp
  src/TestSizeWrite.cpp
  src/TestOrientationWidgets.cpp
  src/TestViewDragMode.cpp
  src/TestNodeSizeUpdates.cpp
  src/TestSceneSetup.cpp
  src/TestLockAndPaste.cpp
  src/TestGroupRepaint.cpp
  src/TestGroupShortcut.cpp
  src/TestStyle.cpp
  src/TestGroupDrag.cpp
  src/TestNotifications.cpp
  src/TestDataInvalidated.cpp
  src/TestDelegateSignalThread.cpp
  src/TestRunOnDemand.cpp
  src/TestNodeHover.cpp
  src/TestContextMenuOverWidget.cpp
  src/TestNodeMenu.cpp
  src/TestVerticalWidgetPosition.cpp
  include/ApplicationSetup.hpp
  include/TestGraphModel.hpp
  include/UITestHelper.hpp
  include/TestDataFlowNodes.hpp
  include/TestDelegateModels.hpp
  include/LockableModel.hpp
)

target_include_directories(test_nodes
  PRIVATE
    include
)

target_link_libraries(test_nodes
  PRIVATE
    QtNodes::QtNodes
    Catch2::Catch2WithMain
    Qt${QT_VERSION_MAJOR}::Test
)

add_test(
  NAME test_nodes
  COMMAND
    $<TARGET_FILE:test_nodes>
    $<$<BOOL:${NE_FORCE_TEST_COLOR}>:--use-colour=yes>
)

add_test(
  NAME version_is_the_same_everywhere
  COMMAND ${CMAKE_COMMAND} -P ${PROJECT_SOURCE_DIR}/cmake/CheckVersion.cmake
)

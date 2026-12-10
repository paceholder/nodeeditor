# The model is shared with the simple_graph_model example.
set(MODEL_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../simple_graph_model)

add_executable(connection_shapes
  main.cpp
  ShapesConnectionPainter.cpp
  ShapesConnectionPainter.hpp
  ${MODEL_DIR}/SimpleGraphModel.cpp
  ${MODEL_DIR}/SimpleGraphModel.hpp
)

target_include_directories(connection_shapes PRIVATE ${MODEL_DIR})

target_link_libraries(connection_shapes QtNodes)

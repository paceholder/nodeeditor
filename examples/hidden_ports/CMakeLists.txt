file(GLOB_RECURSE CPPS  ./*.cpp )
file(GLOB_RECURSE HPPS  ./*.hpp )

add_executable(hidden_ports ${CPPS} ${HPPS})

target_link_libraries(hidden_ports QtNodes)

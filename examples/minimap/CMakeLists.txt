file(GLOB_RECURSE CPPS  ./*.cpp )
file(GLOB_RECURSE HPPS  ./*.hpp )

add_executable(minimap ${CPPS} ${HPPS})

target_link_libraries(minimap QtNodes)

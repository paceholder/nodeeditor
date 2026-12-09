add_executable(load_plugins main.cpp PluginInterface.hpp)

target_link_libraries(load_plugins QtNodes)

# Each plugin is a module, not linked to the application. It is loaded at run time.
add_library(source_plugin MODULE SourcePlugin.cpp NumberData.hpp PluginInterface.hpp)
add_library(display_plugin MODULE DisplayPlugin.cpp NumberData.hpp PluginInterface.hpp)

# The application loads the plugins from the folder "plugins" next to its executable.
foreach(plugin source_plugin display_plugin)
  target_link_libraries(${plugin} QtNodes)
  add_dependencies(load_plugins ${plugin})
  add_custom_command(TARGET load_plugins POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:load_plugins>/plugins
    COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:${plugin}> $<TARGET_FILE_DIR:load_plugins>/plugins
  )
endforeach()

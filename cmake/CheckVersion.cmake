# Checks that the release version is the same in every place that names it.
#
#   cmake -P cmake/CheckVersion.cmake
#
# The version in project() of CMakeLists.txt is the source of truth.

get_filename_component(root "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(version_regex "[0-9]+\\.[0-9]+\\.[0-9]+")

# Sets <name>_version to the first group of the pattern in the file.
function(read_version name file pattern)
  file(READ "${root}/${file}" text)
  if(NOT text MATCHES "${pattern}")
    message(FATAL_ERROR "No version found in ${file}")
  endif()
  set(${name}_version "${CMAKE_MATCH_1}" PARENT_SCOPE)
endfunction()

read_version(project CMakeLists.txt
  "project\\(QtNodesLibrary[ \t\r\n]+VERSION[ \t\r\n]+(${version_regex})")
read_version(citation CITATION.cff "\nversion: (${version_regex})")

if(NOT citation_version STREQUAL project_version)
  message(FATAL_ERROR
    "CITATION.cff has version ${citation_version}, project() has ${project_version}")
endif()

message(STATUS "Version ${project_version} is the same everywhere")

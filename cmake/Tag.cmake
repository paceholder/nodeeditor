# Creates the annotated git tag for the version in project() of CMakeLists.txt.
# It tags the current commit. It does not push.
#
#   cmake -P cmake/Tag.cmake
#   cmake -DREMOTE=github -P cmake/Tag.cmake   # remote to compare with, default: origin
#
# It stops if CITATION.cff differs from project(), if tracked files have changes, or if the
# version is not higher than every version tag, local and on the remote.

include("${CMAKE_CURRENT_LIST_DIR}/CheckVersion.cmake")

if(NOT DEFINED REMOTE)
  set(REMOTE origin)
endif()

function(run_git)
  execute_process(COMMAND git ${ARGN}
    WORKING_DIRECTORY "${root}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE error
    OUTPUT_STRIP_TRAILING_WHITESPACE)
  if(NOT result EQUAL 0)
    string(REPLACE ";" " " command "${ARGN}")
    message(FATAL_ERROR "git ${command} failed: ${error}")
  endif()
  set(git_output "${output}" PARENT_SCOPE)
endfunction()

run_git(status --porcelain --untracked-files=no)
if(NOT git_output STREQUAL "")
  message(FATAL_ERROR "Tracked files have uncommitted changes. Commit them first.")
endif()

run_git(tag --list)
set(tags "${git_output}")
run_git(ls-remote --tags --refs "${REMOTE}")
string(REGEX MATCHALL "refs/tags/[^\n]+" remote_refs "${git_output}")
foreach(ref IN LISTS remote_refs)
  string(REPLACE "refs/tags/" "" ref "${ref}")
  list(APPEND tags "${ref}")
endforeach()
string(REPLACE "\n" ";" tags "${tags}")

set(latest "")
foreach(tag IN LISTS tags)
  if(NOT tag MATCHES "^${version_regex}$")
    continue()
  endif()
  if(tag STREQUAL project_version)
    message(FATAL_ERROR "The tag ${project_version} already exists, locally or on '${REMOTE}'.")
  endif()
  if(latest STREQUAL "" OR tag VERSION_GREATER latest)
    set(latest "${tag}")
  endif()
endforeach()

if(NOT latest STREQUAL "" AND NOT project_version VERSION_GREATER latest)
  message(FATAL_ERROR "The version ${project_version} is not higher than the tag ${latest}.")
endif()

run_git(tag -a "${project_version}" -m "QtNodes ${project_version}")
message(STATUS "Created the tag ${project_version}. Push it with: git push ${REMOTE} ${project_version}")

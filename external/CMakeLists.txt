if(BUILD_TESTING)
  # Use an installed Catch2 3.x. Never use an installed 2.x.
  find_package(Catch2 3 QUIET)

  if(Catch2_FOUND)
    message(STATUS "Catch2: using the installed ${Catch2_VERSION} from ${Catch2_DIR}")
    # Imported targets are visible only in this directory. Make them visible to test/.
    set_target_properties(Catch2::Catch2 Catch2::Catch2WithMain PROPERTIES IMPORTED_GLOBAL TRUE)
  else()
    # Download Catch2 v3.7.1, the last v3 release that builds with CMake older than 3.16.
    # The tag v3.7.1 is commit fa43b77429ba76c462b1898d6cd2f2d7a9416b14.
    message(STATUS "Catch2 3.x not found, downloading v3.7.1")
    include(FetchContent)
    # FetchContent_MakeAvailable needs CMake 3.14, but the minimum is 3.13.
    if(POLICY CMP0169)
      cmake_policy(SET CMP0169 OLD)
    endif()
    # Catch2 is not Qt code. Turn the global Qt autogen off for it (this directory only).
    set(CMAKE_AUTOMOC OFF)
    set(CMAKE_AUTORCC OFF)
    FetchContent_Declare(Catch2
      GIT_REPOSITORY https://github.com/catchorg/Catch2.git
      GIT_TAG        fa43b77429ba76c462b1898d6cd2f2d7a9416b14
    )
    FetchContent_GetProperties(Catch2)
    if(NOT catch2_POPULATED)
      FetchContent_Populate(Catch2)
      add_subdirectory(${catch2_SOURCE_DIR} ${catch2_BINARY_DIR} EXCLUDE_FROM_ALL)
    endif()
  endif()
endif()

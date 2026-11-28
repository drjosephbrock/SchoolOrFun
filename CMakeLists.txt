cmake_minimum_required(VERSION 3.24)
project(SchoolOrFun LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# ---- SDL3 (window, input, touch, audio) — fetched at configure time -------
include(FetchContent)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
  SDL3
  URL https://github.com/libsdl-org/SDL/archive/refs/tags/release-3.4.20.tar.gz
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(SDL3)

# ---- Game core: everything except main(), shared by the game and the tests --
file(GLOB ENGINE_SRC CONFIGURE_DEPENDS src/engine/*.cpp)
file(GLOB GAME_SRC   CONFIGURE_DEPENDS src/game/*.cpp)

add_library(school_core STATIC ${ENGINE_SRC} ${GAME_SRC} third_party/stb/stb_impl.cpp)
target_include_directories(school_core PUBLIC src third_party)
target_link_libraries(school_core PUBLIC SDL3::SDL3-static)
if(WIN32)
  target_link_libraries(school_core PUBLIC opengl32)
endif()
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  target_compile_options(school_core PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers)
endif()

add_executable(SchoolOrFun WIN32 src/main.cpp)
target_link_libraries(SchoolOrFun PRIVATE school_core)
if(MINGW)
  target_link_options(SchoolOrFun PRIVATE -static)
endif()

# Copy assets next to the executable so the game finds them when run from build/.
add_custom_command(TARGET SchoolOrFun POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:SchoolOrFun>/assets)

# ---- Tests -----------------------------------------------------------------
enable_testing()
add_executable(school_tests tests/tests.cpp)
target_link_libraries(school_tests PRIVATE school_core)
if(MINGW)
  target_link_options(school_tests PRIVATE -static)
endif()
add_test(NAME school_tests COMMAND school_tests ${CMAKE_SOURCE_DIR}/assets)

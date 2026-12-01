cmake_minimum_required(VERSION 3.24)
project(cpp2lua_bindings_battle LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Lua version to benchmark against: 5.5.1 (latest) or 5.4.9 (latest 5.4).
set(LUA_VERSION "5.5.1" CACHE STRING "Lua release to build (from lua.org)")
set_property(CACHE LUA_VERSION PROPERTY STRINGS 5.5.1 5.4.9)

include(FetchContent)
set(FETCHCONTENT_QUIET ON)

# ---------------------------------------------------------------- Lua
FetchContent_Declare(lua
  URL https://www.lua.org/ftp/lua-${LUA_VERSION}.tar.gz
  DOWNLOAD_EXTRACT_TIMESTAMP ON)
FetchContent_MakeAvailable(lua)
file(GLOB LUA_SOURCES ${lua_SOURCE_DIR}/src/*.c)
list(FILTER LUA_SOURCES EXCLUDE REGEX ".*/(lua|luac|onelua)\\.c$")
add_library(liblua STATIC ${LUA_SOURCES})
target_include_directories(liblua PUBLIC ${lua_SOURCE_DIR}/src)
if(APPLE)
  target_compile_definitions(liblua PRIVATE LUA_USE_MACOSX)
elseif(UNIX)
  target_compile_definitions(liblua PRIVATE LUA_USE_LINUX)
endif()
# Bindings need lua.hpp; Lua releases ship it in src/.

# ---------------------------------------------------------------- harness
set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_GTEST_TESTS OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(googlebenchmark
  GIT_REPOSITORY https://github.com/google/benchmark.git
  GIT_TAG v1.10.0 GIT_SHALLOW ON)
FetchContent_MakeAvailable(googlebenchmark)

# ---------------------------------------------------------------- bindings
# Only download the sources: SOURCE_SUBDIR points nowhere, so none of their
# own CMake (tests, examples, install rules) is configured.
# An optional 4th argument is a patch from patches/ applied after checkout.
macro(fetch_sources name repo ref)
  set(_patch "")
  if(${ARGC} GREATER 3)
    set(_patch PATCH_COMMAND git apply --whitespace=nowarn ${CMAKE_SOURCE_DIR}/patches/${ARGV3})
  endif()
  FetchContent_Declare(${name} GIT_REPOSITORY ${repo} GIT_TAG ${ref}
    SOURCE_SUBDIR do-not-configure ${_patch} UPDATE_DISCONNECTED ON)
  FetchContent_MakeAvailable(${name})
endmacro()

fetch_sources(sol2        https://github.com/ThePhD/sol2.git                         v3.5.0)
fetch_sources(luabridge3  https://github.com/kunitoki/LuaBridge3.git                 3.0-rc16)
fetch_sources(luabridge2  https://github.com/vinniefalco/LuaBridge.git               2.10)
fetch_sources(kaguya      https://github.com/satoren/kaguya.git                      cf0451a36132)
fetch_sources(luaintf     https://github.com/SteveKChiu/lua-intf.git                 1e32fe01d3bb)
fetch_sources(selene      https://github.com/jeremyong/Selene.git                    5cde61c6c021)
fetch_sources(luabind     https://github.com/Wohlhabend-Networks/luabind-deboostified.git bd79e393a95e
  luabind-deboostified-lua54-resume.patch)
# bagobor's fork: C++17, Lua 5.1-5.5 + LuaJIT. Reports errors through callbacks
# by default (LUABIND_NO_EXCEPTIONS); LUABIND_USE_EXCEPTIONS switches back.
fetch_sources(luabind_bagobor https://github.com/bagobor/luabind-deboostified.git 48ace9491856)
fetch_sources(luawrapper  https://github.com/tomaka/luawrapper.git                   73a345f5079e
  luawrapper-msvc-nested-exception.patch)

# luawrapper needs Boost headers only. Prefer Boost's CMake config, else look
# for the headers directly (BOOST_ROOT may point at an unpacked release).
find_package(Boost 1.70 CONFIG QUIET)
if(Boost_FOUND)
  set(BOOST_HEADERS ${Boost_INCLUDE_DIRS})
else()
  find_path(BOOST_HEADERS boost/variant.hpp HINTS $ENV{BOOST_ROOT} ${BOOST_ROOT})
endif()

set(BENCH_DIR ${CMAKE_SOURCE_DIR}/bechmark)
set(CASE_DIR ${BENCH_DIR}/tests/symmetrical_c2lua2c)

# main() and the shared fixture, linked into every benchmark executable.
add_library(bench_harness STATIC ${BENCH_DIR}/main.cpp ${CASE_DIR}/benchmark_core.cpp)
target_include_directories(bench_harness PUBLIC ${BENCH_DIR}/tests)
target_link_libraries(bench_harness PUBLIC liblua benchmark::benchmark)

# One executable per binding. Several bindings reuse the same names (LuaBridge 2
# and 3 both define luabridge::LuaRef, ...); linking them into one program
# would be an ODR violation and the linker could silently mix their code.
# Bindings that do not build against Lua 5.5 yet default to OFF there.
set(NEEDS_LUA54 sol2 kaguya luaintf)
function(add_binding name source)
  cmake_parse_arguments(B "" "" "INCLUDES;DEFINES;SOURCES;LIBS" ${ARGN})
  set(default ON)
  if(LUA_VERSION VERSION_GREATER_EQUAL 5.5 AND name IN_LIST NEEDS_LUA54)
    set(default OFF)
  endif()
  string(TOUPPER "WITH_${name}" opt)
  option(${opt} "Benchmark ${name}" ${default})
  if(${opt})
    add_executable(bench_${name} ${CASE_DIR}/${source} ${B_SOURCES})
    target_include_directories(bench_${name} PRIVATE ${B_INCLUDES})
    target_compile_definitions(bench_${name} PRIVATE ${B_DEFINES})
    target_link_libraries(bench_${name} PRIVATE bench_harness ${B_LIBS})
    if(MSVC)
      # Heavy template libraries exceed the default COFF section limit.
      target_compile_options(bench_${name} PRIVATE /bigobj /utf-8 /Zc:__cplusplus)
    endif()
    set_target_properties(bench_${name} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
  else()
    message(STATUS "${name}: skipped (${opt}=OFF)")
  endif()
endfunction()

add_binding(plain_c plain_c.cpp)
add_binding(sol2 sol2.cpp
  INCLUDES ${sol2_SOURCE_DIR}/include)
add_binding(luabridge3 luabridge3.cpp
  INCLUDES ${luabridge3_SOURCE_DIR}/Source)
add_binding(luabridge2 luabridge2.cpp
  INCLUDES ${luabridge2_SOURCE_DIR}/Source)
add_binding(kaguya kaguya.cpp
  INCLUDES ${kaguya_SOURCE_DIR}/include)
add_binding(luaintf LuaIntf.cpp
  INCLUDES ${luaintf_SOURCE_DIR})
add_binding(selene selene.cpp
  INCLUDES ${selene_SOURCE_DIR}/include)
file(GLOB LUABIND_SOURCES ${luabind_SOURCE_DIR}/src/*.cpp)
add_binding(luabind luabind_deboostified.cpp
  INCLUDES ${luabind_SOURCE_DIR}
  SOURCES ${LUABIND_SOURCES})
file(GLOB LUABIND_BAGOBOR_SOURCES ${luabind_bagobor_SOURCE_DIR}/src/*.cpp)
list(FILTER LUABIND_BAGOBOR_SOURCES EXCLUDE REGEX ".*/headertest\\.cpp$")
add_binding(luabind_bagobor luabind_deboostified.cpp
  INCLUDES ${luabind_bagobor_SOURCE_DIR}
  DEFINES LUABIND_BENCH_NAME="luabind-bagobor"
  SOURCES ${LUABIND_BAGOBOR_SOURCES})
add_binding(luabind_bagobor_exc luabind_deboostified.cpp
  INCLUDES ${luabind_bagobor_SOURCE_DIR}
  DEFINES LUABIND_BENCH_NAME="luabind-bagobor-exc" LUABIND_USE_EXCEPTIONS
  SOURCES ${LUABIND_BAGOBOR_SOURCES})
if(BOOST_HEADERS)
  add_binding(luawrapper luawrapper.cpp
    INCLUDES ${luawrapper_SOURCE_DIR}/include ${BOOST_HEADERS})
else()
  message(STATUS "luawrapper: skipped (needs Boost headers)")
endif()

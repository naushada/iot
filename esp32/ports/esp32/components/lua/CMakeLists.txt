# Lua 5.4 from the upstream tarball, fetched into src/ by Dockerfile.idf (not
# checked in). Only the library: no lua.c or luac.c interpreters.
file(GLOB LUA_SOURCES ${CMAKE_CURRENT_LIST_DIR}/src/*.c)
list(FILTER LUA_SOURCES EXCLUDE REGEX "/(lua|luac)\\.c$")
idf_component_register(SRCS ${LUA_SOURCES} INCLUDE_DIRS src)
# luaconf.h is patched to LUA_32BITS when the sources are fetched.
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-all -Wno-error)

file(GLOB smartgame_SRC *.cpp *.h *.hpp)

if(APPLE OR EMSCRIPTEN)
  # otherwise ranlib will fail with the "has no symbols" error (APPLE);
  # SgProcess uses fork/exec to spawn external GTP subprocesses, which
  # Emscripten doesn't support and mohex's normal play path never calls.
  list(FILTER smartgame_SRC EXCLUDE REGEX ".*SgProcess\..*")
endif()

add_library(fuego_smartgame STATIC ${smartgame_SRC})
include_directories(${Boost_INCLUDE_DIRS})
include_directories(
        ${top_srcdir}/src
        ${top_srcdir}/src/gtpengine/)


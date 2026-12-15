cmake_minimum_required(VERSION 3.31)

project(myaownes LANGUAGES C)

set(SDL_STATIC ON)
set(SDL_SHARED OFF)
set(SDL_TEST_LIBRARY OFF)
set(SDL_TESTS OFF)
add_subdirectory(external/SDL EXCLUDE_FROM_ALL)

set(CMAKE_C_STANDARD 23)
add_compile_options(-Wall -Wextra)

add_library(${PROJECT_NAME}-static
  src/core/apu.c
  src/core/cpu.c
  src/core/dev.c
  src/core/map.c
  src/core/ppu.c
  src/core/tas.c
)
target_include_directories(${PROJECT_NAME}-static PUBLIC include)
target_link_libraries(${PROJECT_NAME}-static PUBLIC SDL3-static)

add_executable(${PROJECT_NAME}
  src/app/app.c
  src/app/events.c
  src/app/main.c
  src/app/views.c
  src/app/net.c
  src/app/net_emscripten.c
  src/app/net_posix.c
)
target_link_libraries(${PROJECT_NAME} ${PROJECT_NAME}-static)

add_executable(${PROJECT_NAME}-tests EXCLUDE_FROM_ALL src/tests.c)
target_link_libraries(${PROJECT_NAME}-tests ${PROJECT_NAME}-static)
add_custom_target(${PROJECT_NAME}-tests-run
  COMMAND ${PROJECT_NAME}-tests > tests/log.txt
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)

add_executable(${PROJECT_NAME}-pgo EXCLUDE_FROM_ALL src/pgo.c)
target_link_libraries(${PROJECT_NAME}-pgo ${PROJECT_NAME}-static)
add_custom_target(${PROJECT_NAME}-pgo-run
  COMMAND ${PROJECT_NAME}-pgo
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)

add_executable(${PROJECT_NAME}-mdfourier EXCLUDE_FROM_ALL src/mdfourier.c)
target_link_libraries(${PROJECT_NAME}-mdfourier ${PROJECT_NAME}-static)

if (LINUX)
  install(TARGETS ${PROJECT_NAME} DESTINATION bin)
  install(FILES LICENSE.txt README.md DESTINATION .)
  install(FILES platforms/linux/${PROJECT_NAME}.desktop DESTINATION share/applications)
  install(FILES platforms/linux/${PROJECT_NAME}.png DESTINATION share/icons/hicolor/256x256/apps)
elseif (EMSCRIPTEN)
  em_add_link_deps(${PROJECT_NAME} --pre-js platforms/web/index.js)
  em_add_link_deps(${PROJECT_NAME} --shell-file platforms/web/index.html)
  target_link_options(${PROJECT_NAME}-static PUBLIC -sALLOW_MEMORY_GROWTH=1 -sSINGLE_FILE=1)
  set_target_properties(${PROJECT_NAME} PROPERTIES RUNTIME_OUTPUT_NAME index SUFFIX .html)
  install(TARGETS ${PROJECT_NAME} DESTINATION .)
  install(FILES LICENSE.txt README.md platforms/web/embed.js DESTINATION .)
elseif (WIN32)
  target_sources(${PROJECT_NAME} PRIVATE platforms/win/icon.rc)
  install(TARGETS ${PROJECT_NAME} DESTINATION .)
  install(FILES LICENSE.txt README.md DESTINATION .)
elseif (APPLE)
  install(TARGETS ${PROJECT_NAME} DESTINATION .)
  install(FILES LICENSE.txt README.md platforms/macos/app.icns DESTINATION ${PROJECT_NAME}.app/Contents/Resources)
endif()

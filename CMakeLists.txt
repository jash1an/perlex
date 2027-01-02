cmake_minimum_required(VERSION 3.28)
project(perlex LANGUAGES CXX)

if(NOT DEFINED PERLIN_API_DIR)
    set(PERLIN_API_DIR "$ENV{HOME}/perlin-api" CACHE PATH "Path to perlin-api checkout")
endif()

include("${PERLIN_API_DIR}/cmake/PerlinApi.cmake")

option(PERLEX_TOUCH "Build the Touch/mobile variant (perlex-touch.perlinmod)" OFF)

if(PERLEX_TOUCH)
    set(PERLEX_MOD_NAME "perlex-touch")
    set(PERLEX_MANIFEST "src/perlex_touch.json")
else()
    set(PERLEX_MOD_NAME "perlex")
    set(PERLEX_MANIFEST "src/perlex.json")
endif()

perlin_api_add_plugin(perlex
    SOURCES
        src/plugin.cpp
        src/core/modules_registry.cpp
        src/core/theme.cpp
        src/core/fonts.cpp
        src/core/config_and_ops.cpp
        src/ui/gfx_helpers.cpp
        src/ui/menu.cpp
        src/modules/hud_render.cpp
    MANIFEST ${PERLEX_MANIFEST}
    OUTPUT_NAME ${PERLEX_MOD_NAME}
)
target_include_directories(perlex PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src" "${CMAKE_CURRENT_SOURCE_DIR}/third_party")
target_compile_options(perlex PRIVATE -O3 -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections -Qunused-arguments)
target_link_options(perlex PRIVATE -Wl,--gc-sections)
if(PERLEX_TOUCH)
    target_compile_definitions(perlex PRIVATE PERLEX_TOUCH=1)
endif()

find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_custom_target(package_mod
    DEPENDS perlex
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/${PERLEX_MANIFEST}" "$<TARGET_FILE_DIR:perlex>/${PERLEX_MOD_NAME}.json"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:perlex>/assets"
    COMMAND ${Python3_EXECUTABLE} -c "import zipfile, pathlib; out=pathlib.Path('$<TARGET_FILE_DIR:perlex>/${PERLEX_MOD_NAME}.perlinmod'); z=zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED); root=pathlib.Path('$<TARGET_FILE_DIR:perlex>'); [z.write(p, p.relative_to(root)) for p in [root/'${PERLEX_MOD_NAME}.wasm', root/'${PERLEX_MOD_NAME}.json', *sorted((root/'assets').rglob('*'))] if p.is_file()]; z.close(); print('Packaged:', out)"
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:perlex>"
    COMMENT "Packaging ${PERLEX_MOD_NAME}.perlinmod"
    VERBATIM
)

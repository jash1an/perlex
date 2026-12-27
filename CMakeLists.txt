cmake_minimum_required(VERSION 3.28)
project(perlex LANGUAGES CXX)

if(NOT DEFINED PERLIN_API_DIR)
    set(PERLIN_API_DIR "$ENV{HOME}/perlin-api" CACHE PATH "Path to perlin-api checkout")
endif()

include("${PERLIN_API_DIR}/cmake/PerlinApi.cmake")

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
    MANIFEST src/perlex.json
    OUTPUT_NAME perlex
)
target_include_directories(perlex PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src" "${CMAKE_CURRENT_SOURCE_DIR}/third_party")
target_compile_options(perlex PRIVATE -O3 -fno-exceptions -fno-rtti -Qunused-arguments)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_custom_target(package_mod
    DEPENDS perlex
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/src/perlex.json" "$<TARGET_FILE_DIR:perlex>/perlex.json"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:perlex>/assets"
    COMMAND ${Python3_EXECUTABLE} -c "import zipfile, pathlib; out=pathlib.Path('$<TARGET_FILE_DIR:perlex>/perlex.perlinmod'); z=zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED); root=pathlib.Path('$<TARGET_FILE_DIR:perlex>'); [z.write(p, p.relative_to(root)) for p in [root/'perlex.wasm', root/'perlex.json', *sorted((root/'assets').rglob('*'))] if p.is_file()]; z.close(); print('Packaged:', out)"
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:perlex>"
    COMMENT "Packaging perlex.perlinmod"
    VERBATIM
)

cmake_minimum_required(VERSION 3.20)
project(kakehashi-c C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(CURL REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(CJSON REQUIRED IMPORTED_TARGET libcjson)

find_path(MUPDF_INCLUDE mupdf/fitz.h REQUIRED)
find_library(MUPDF_LIB mupdf REQUIRED)

add_executable(kakehashi
    src/main.c
    src/model/document.c
    src/model/extract.c
    src/model/structure.c
    src/model/store.c
    src/model/translate.c
    src/view/pdf_view.c
    src/controller/pipeline.c
    src/view/cli_view.c
    src/model/api.c
    src/model/marker.c
)
target_include_directories(kakehashi PRIVATE include ${MUPDF_INCLUDE})
target_link_libraries(kakehashi PRIVATE
    ${MUPDF_LIB} CURL::libcurl PkgConfig::CJSON)
target_compile_options(kakehashi PRIVATE -Wall -Wextra)
add_executable(test_api tests/test_api.c src/model/api.c)
target_include_directories(test_api PRIVATE include)
target_link_libraries(test_api PRIVATE CURL::libcurl PkgConfig::CJSON)
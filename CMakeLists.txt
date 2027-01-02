cmake_minimum_required(VERSION 3.20)
project(seu-noticard CXX C)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_executable(
    seu-noticard
    src/main.cpp
    src/util/text.cpp
    src/net/http.cpp
    src/web/server.cpp
    src/parse/html.cpp
    src/util/html_scan.cpp
    src/parse/list.cpp
    src/util/date.cpp
    src/web/assets.cpp
    third_party/sqlite3.c
    src/store/db.cpp
    tests/test_main.cpp
    src/app/tag.cpp
    src/parse/fields.cpp
    src/proto/json.cpp
    src/app/config.cpp
    src/app/crawl.cpp
    src/view/viewmodel.cpp
    src/view/json_view.cpp
)

target_include_directories(seu-noticard PRIVATE src third_party)

if(MSVC)
    target_compile_options(seu-noticard PRIVATE /utf-8 /W4)
    set_source_files_properties(third_party/sqlite3.c PROPERTIES COMPILE_OPTIONS "/W0")
endif()

target_compile_definitions(
    seu-noticard PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    UNICODE
    _UNICODE
    SQLITE_THREADSAFE=1
)

target_link_libraries(seu-noticard PRIVATE ws2_32 shell32 winhttp)

set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT seu-noticard)

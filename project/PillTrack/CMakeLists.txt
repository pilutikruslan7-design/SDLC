# CMakeLists.txt — сборка PillTrack (C++17, WinAPI, MinGW-w64 или MSVC).
cmake_minimum_required(VERSION 3.16)
project(PillTrack VERSION 0.6.0 LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CORE_SOURCES
    src/DateTime.cpp
    src/Models.cpp
    src/Schedule.cpp
    src/PillRepository.cpp
    src/FileStorage.cpp)

add_library(pillcore STATIC ${CORE_SOURCES})
target_include_directories(pillcore PUBLIC include)
target_compile_definitions(pillcore PUBLIC UNICODE _UNICODE)
target_link_libraries(pillcore PUBLIC ole32 shell32 uuid)

add_executable(PillTrack WIN32
    src/main.cpp
    src/Theme.cpp
    src/Dialogs.cpp
    src/MainWindow.cpp
    src/Platform.cpp
    res/app.rc)
target_link_libraries(PillTrack PRIVATE pillcore comctl32 gdi32)

if(MINGW)
    target_link_options(PillTrack PRIVATE -municode -static)
endif()

add_executable(pill_tests tests/test_core.cpp)
target_link_libraries(pill_tests PRIVATE pillcore)
if(MINGW)
    target_link_options(pill_tests PRIVATE -static)
endif()

enable_testing()
add_test(NAME core COMMAND pill_tests)

cmake_minimum_required(VERSION 3.21)
project(NoteMaker LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets PrintSupport)

add_executable(NoteMaker MACOSX_BUNDLE
    src/main.cpp
    src/MainWindow.cpp
    src/Menus.cpp
    src/Library.cpp
    src/Sidebar.cpp
    src/FileActions.cpp
    src/EditorPage.cpp
    src/History.cpp
    src/Versioning.cpp
    src/Formatting.cpp
    src/Tools.cpp
    src/Theme.cpp
    src/NoteStore.cpp
)
target_link_libraries(NoteMaker PRIVATE Qt6::Widgets Qt6::PrintSupport)

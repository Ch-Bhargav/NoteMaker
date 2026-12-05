cmake_minimum_required(VERSION 3.21)
project(NoteMaker LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(NoteMaker MACOSX_BUNDLE src/main.cpp src/NoteStore.cpp)
target_link_libraries(NoteMaker PRIVATE Qt6::Widgets)
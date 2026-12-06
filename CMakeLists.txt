# cmake_minimum_required(VERSION 3.21)
# project(NoteMaker LANGUAGES CXX)

# set(CMAKE_CXX_STANDARD 17)
# set(CMAKE_CXX_STANDARD_REQUIRED ON)
# set(CMAKE_AUTOMOC ON)

# find_package(Qt6 REQUIRED COMPONENTS Widgets PrintSupport)

# add_executable(NoteMaker MACOSX_BUNDLE
#     src/main.cpp
#     src/MainWindow.cpp
#     src/Menus.cpp
#     src/Library.cpp
#     src/Sidebar.cpp
#     src/FileActions.cpp
#     src/EditorPage.cpp
#     src/History.cpp
#     src/Formatting.cpp
#     src/Tools.cpp
#     src/Theme.cpp
#     src/NoteStore.cpp
# )
# target_link_libraries(NoteMaker PRIVATE Qt6::Widgets Qt6::PrintSupport)



cmake_minimum_required(VERSION 3.21)

project(NoteMaker
    VERSION 1.0.0
    DESCRIPTION "A note and code editor for desktop platforms"
    LANGUAGES CXX
)

# ----------------------------------------
# C++ Configuration
# ----------------------------------------

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)

# ----------------------------------------
# Qt Dependencies
# ----------------------------------------

find_package(Qt6 6.2 REQUIRED COMPONENTS
    Widgets
    PrintSupport
)

# ----------------------------------------
# Source Files
# ----------------------------------------

set(NOTEMAKER_SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/Menus.cpp
    src/Library.cpp
    src/Sidebar.cpp
    src/FileActions.cpp
    src/EditorPage.cpp
    src/History.cpp
    src/Formatting.cpp
    src/Tools.cpp
    src/Theme.cpp
    src/NoteStore.cpp
)

# ----------------------------------------
# Application Target
# ----------------------------------------

if(APPLE)

    add_executable(NoteMaker MACOSX_BUNDLE
        ${NOTEMAKER_SOURCES}
    )

    set_target_properties(NoteMaker PROPERTIES
        MACOSX_BUNDLE_GUI_IDENTIFIER
            "com.rudrana.notemaker"

        MACOSX_BUNDLE_BUNDLE_NAME
            "NoteMaker"

        MACOSX_BUNDLE_SHORT_VERSION_STRING
            "${PROJECT_VERSION}"

        MACOSX_BUNDLE_BUNDLE_VERSION
            "${PROJECT_VERSION}"

        MACOSX_BUNDLE_EXECUTABLE_NAME
            "NoteMaker"
    )

elseif(WIN32)

    add_executable(NoteMaker WIN32
        ${NOTEMAKER_SOURCES}
    )

else()

    add_executable(NoteMaker
        ${NOTEMAKER_SOURCES}
    )

endif()

# ----------------------------------------
# Include Directories
# ----------------------------------------

target_include_directories(NoteMaker PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# ----------------------------------------
# Qt Linking
# ----------------------------------------

target_link_libraries(NoteMaker PRIVATE
    Qt6::Widgets
    Qt6::PrintSupport
)

# ----------------------------------------
# Application Metadata
# ----------------------------------------

set_target_properties(NoteMaker PROPERTIES
    VERSION ${PROJECT_VERSION}
    OUTPUT_NAME "NoteMaker"
)

# ----------------------------------------
# Installation
# ----------------------------------------

include(GNUInstallDirs)

if(APPLE)

    install(TARGETS NoteMaker
        BUNDLE DESTINATION .
    )

else()

    install(TARGETS NoteMaker
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )

endif()

# ----------------------------------------
# CPack Configuration
# ----------------------------------------

set(CPACK_PACKAGE_NAME "NoteMaker")

set(CPACK_PACKAGE_VENDOR "Rudrana")

set(CPACK_PACKAGE_DESCRIPTION_SUMMARY
    "A note and code editor for desktop platforms"
)

set(CPACK_PACKAGE_VERSION
    "${PROJECT_VERSION}"
)

set(CPACK_PACKAGE_INSTALL_DIRECTORY
    "NoteMaker"
)

set(CPACK_PACKAGE_FILE_NAME
    "NoteMaker-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}"
)

# ----------------------------------------
# macOS Packaging
# ----------------------------------------

if(APPLE)

    set(CPACK_GENERATOR "DragNDrop")

    set(CPACK_DMG_VOLUME_NAME "NoteMaker")

# ----------------------------------------
# Windows Packaging
# ----------------------------------------

elseif(WIN32)

    set(CPACK_GENERATOR "ZIP")

# ----------------------------------------
# Linux Packaging
# ----------------------------------------

elseif(UNIX)

    set(CPACK_GENERATOR "DEB")

    set(CPACK_DEBIAN_PACKAGE_MAINTAINER
        "Rudrana"
    )

    set(CPACK_DEBIAN_PACKAGE_SECTION
        "editors"
    )

    set(CPACK_DEBIAN_PACKAGE_PRIORITY
        "optional"
    )

    set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE
        "amd64"
    )

    set(CPACK_DEBIAN_PACKAGE_DEPENDS
        "libc6, libstdc++6"
    )

endif()

include(CPack)

# ----------------------------------------
# Build Information
# ----------------------------------------

message(STATUS "-----------------------------------")
message(STATUS "NoteMaker Configuration")
message(STATUS "Version: ${PROJECT_VERSION}")
message(STATUS "Platform: ${CMAKE_SYSTEM_NAME}")
message(STATUS "Architecture: ${CMAKE_SYSTEM_PROCESSOR}")
message(STATUS "C++ Standard: C++17")
message(STATUS "Qt Version: ${Qt6_VERSION}")
message(STATUS "-----------------------------------")

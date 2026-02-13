cmake_minimum_required(VERSION 3.16)
project(TaviDatabaseViewer VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Find packages
find_package(Qt6 REQUIRED COMPONENTS Core Widgets)
find_package(VTK REQUIRED COMPONENTS
    CommonCore
    CommonDataModel
    CommonExecutionModel
    CommonTransforms
    FiltersSources
    InteractionStyle
    InteractionWidgets
    InteractionImage
    IOImage
    ImagingCore
    ImagingColor
    ImagingGeneral
    RenderingCore
    RenderingOpenGL2
    RenderingVolumeOpenGL2
    RenderingFreeType
    GUISupportQt
)

# Source files
set(SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/CTViewer.cpp
    src/PatientBrowser.cpp
    src/SliceViewer.cpp
    src/VolumeViewer.cpp
)

set(HEADERS
    src/MainWindow.h
    src/CTViewer.h
    src/PatientBrowser.h
    src/SliceViewer.h
    src/VolumeViewer.h
)

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Widgets
    ${VTK_LIBRARIES}
)

vtk_module_autoinit(
    TARGETS ${PROJECT_NAME}
    MODULES ${VTK_LIBRARIES}
)

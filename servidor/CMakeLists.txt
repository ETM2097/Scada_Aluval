cmake_minimum_required(VERSION 3.16)

# Servidor de la planta: lleva la planta simulada y la comparte con las pantallas por TCP
# (Qt Network). La carpeta "comun" tiene que estar al lado de esta.
project(ServidorAGV VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick Network)
qt_standard_project_setup(REQUIRES 6.10)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/../comun comun)
set(QML_IMPORT_PATH ${CMAKE_CURRENT_BINARY_DIR}/comun CACHE STRING "" FORCE)

add_library(servidorplanta STATIC plantserver.h plantserver.cpp)
target_include_directories(servidorplanta PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(servidorplanta PUBLIC agvcomun Qt6::Network)

qt_add_executable(servidorAGV main.cpp)
qt_add_qml_module(servidorAGV
    URI ServidorAGV
    IMPORT_PATH ${CMAKE_CURRENT_BINARY_DIR}/comun
    QML_FILES Main.qml
)
target_link_libraries(servidorAGV PRIVATE Qt6::Quick servidorplanta agvcomun agvcomunplugin)

enable_testing()
add_subdirectory(tests)

cmake_minimum_required(VERSION 3.16)

project(Pantallas_AGV_zona_grua VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick)

qt_standard_project_setup(REQUIRES 6.10)

# Content of downloaded design from Figma to Qt or similar
if (EXISTS "${CMAKE_CURRENT_LIST_DIR}/importedcontent/CMakeLists.txt")
    add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/importedcontent)
endif()

# Modelo de AGV, simulador y componentes QML comunes a las dos pantallas
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/../comun comun)
# Para que Qt Creator encuentre el modulo AgvComun al editar
set(QML_IMPORT_PATH ${CMAKE_CURRENT_BINARY_DIR}/comun CACHE STRING "" FORCE)

# images.qrc tiene que compilarse con rcc. Si se pone en RESOURCES dentro de
# qt_add_qml_module se incrusta el propio .qrc como texto y las imagenes no existen.
# Se usa la variante "big" porque los PNG suman mas de 20 MB.
qt_add_big_resources(IMAGES_RCC images.qrc)

qt_add_executable(appPantallas_AGV_zona_grua
    main.cpp
    ${IMAGES_RCC}
)

qt_add_qml_module(appPantallas_AGV_zona_grua
    URI Pantallas_AGV_zona_grua
    IMPORT_PATH ${CMAKE_CURRENT_BINARY_DIR}/comun
    QML_FILES
        Main.qml
        QML_FILES OHMainView.qml
        QML_FILES OHWorkView.qml
        QML_FILES OHMetricsView.qml
        QML_FILES OHOrdersView.qml
        QML_FILES
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
set_target_properties(appPantallas_AGV_zona_grua PROPERTIES
#    MACOSX_BUNDLE_GUI_IDENTIFIER com.example.appPantallas_AGV_zona_grua
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(appPantallas_AGV_zona_grua
    PRIVATE Qt6::Quick agvcomun agvcomunplugin
)

install(TARGETS appPantallas_AGV_zona_grua
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

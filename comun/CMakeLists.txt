cmake_minimum_required(VERSION 3.16)

# Codigo comun a las pantallas de la grua y de lacado: modelo de AGV, simulador,
# alarmas y componentes QML. Cada proyecto lo incluye con add_subdirectory().
project(AgvComun VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick Network)
qt_standard_project_setup(REQUIRES 6.10)

qt_add_library(agvcomun STATIC)

set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(agvcomun
    URI AgvComun
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/AgvComun
    SOURCES
        src/agvtypes.h src/agvtypes.cpp
        src/agvstatemachine.h src/agvstatemachine.cpp
        src/agvbackend.h
        src/simulatedstock.h src/simulatedstock.cpp
        src/simulatedplant.h src/simulatedplant.cpp
        src/agvmodel.h src/agvmodel.cpp
        src/alarm.h
        src/alarmregister.h src/alarmregister.cpp
        src/alarmmodel.h src/alarmmodel.cpp
        src/callpoint.h src/callpoint.cpp
        src/recordmodel.h src/recordmodel.cpp
        src/production.h src/production.cpp
        src/fleet.h src/fleet.cpp
        src/backendfactory.h src/backendfactory.cpp
        src/networkprotocol.h src/networkprotocol.cpp
        src/networkbackend.h src/networkbackend.cpp
        src/session.h src/session.cpp
    QML_FILES
        qml/Theme.qml
        qml/Icon.qml
        qml/HmiText.qml
        qml/Panel.qml
        qml/HeaderBar.qml
        qml/NavButton.qml
        qml/LoginView.qml
        qml/LoginPopup.qml
        qml/PlantOverview.qml
        qml/StateBadge.qml
        qml/BatteryIndicator.qml
        qml/AgvCard.qml
        qml/AgvMetricsCard.qml
        qml/AgvControlPopup.qml
        qml/AlarmList.qml
        qml/AlarmListPopup.qml
        qml/AlarmPopup.qml
        qml/CallButton.qml
        qml/MessageBar.qml
        qml/HmiButton.qml
        qml/HmiScrollBar.qml
        qml/Keypad.qml
        qml/LoadPopup.qml
        qml/OrderLineItem.qml
        qml/OrderCard.qml
        qml/BasketRow.qml
        qml/BasketsView.qml
        qml/BarChart.qml
        qml/ChartCard.qml
        qml/SimulationView.qml
)

target_include_directories(agvcomun PUBLIC src)
target_link_libraries(agvcomun PUBLIC Qt6::Quick Qt6::Network)

# Las pruebas solo se compilan al abrir esta carpeta como proyecto
if (CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    enable_testing()
    add_subdirectory(tests)
endif()

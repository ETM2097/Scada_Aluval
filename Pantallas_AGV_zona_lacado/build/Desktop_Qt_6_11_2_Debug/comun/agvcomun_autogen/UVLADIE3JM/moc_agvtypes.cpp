/****************************************************************************
** Meta object code from reading C++ file 'agvtypes.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.11.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../../../comun/src/agvtypes.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'agvtypes.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 69
#error "This file was generated using the moc from 6.11.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

#ifndef Q_CONSTINIT
#define Q_CONSTINIT
#endif

QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
QT_WARNING_DISABLE_GCC("-Wuseless-cast")
namespace {
struct qt_meta_tag_ZN3AgvE_t {};
} // unnamed namespace

template <> constexpr inline auto Agv::qt_create_metaobjectdata<qt_meta_tag_ZN3AgvE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "Agv",
        "QML.Element",
        "State",
        "Idle",
        "Moving",
        "Loading",
        "Ready",
        "Unloading",
        "GoingToCharge",
        "Charging",
        "Blocked",
        "Fault",
        "Offline",
        "Zone",
        "None",
        "OvenLoad",
        "OvenUnload",
        "StorageLoad",
        "LacquerQueue",
        "LacquerUnload",
        "EmptyBaskets",
        "ChargingDock",
        "Parking",
        "Station",
        "Oven",
        "Storage",
        "Lacquer",
        "CallPhase",
        "Free",
        "Pending",
        "OnWay",
        "AwaitingLoad",
        "Working",
        "ReadyToSend",
        "LoadKind",
        "FullBasket",
        "EmptyBasket",
        "BasketPlace",
        "OnAgv",
        "OrderState",
        "Waiting",
        "InProgress",
        "Done"
    };

    QtMocHelpers::UintData qt_methods {
    };
    QtMocHelpers::UintData qt_properties {
    };
    QtMocHelpers::UintData qt_enums {
        // enum 'State'
        QtMocHelpers::EnumData<State>(2, 2, QMC::EnumIsScoped).add({
            {    3, State::Idle },
            {    4, State::Moving },
            {    5, State::Loading },
            {    6, State::Ready },
            {    7, State::Unloading },
            {    8, State::GoingToCharge },
            {    9, State::Charging },
            {   10, State::Blocked },
            {   11, State::Fault },
            {   12, State::Offline },
        }),
        // enum 'Zone'
        QtMocHelpers::EnumData<Zone>(13, 13, QMC::EnumIsScoped).add({
            {   14, Zone::None },
            {   15, Zone::OvenLoad },
            {   16, Zone::OvenUnload },
            {   17, Zone::StorageLoad },
            {   18, Zone::LacquerQueue },
            {   19, Zone::LacquerUnload },
            {   20, Zone::EmptyBaskets },
            {   21, Zone::ChargingDock },
            {   22, Zone::Parking },
        }),
        // enum 'Station'
        QtMocHelpers::EnumData<Station>(23, 23, QMC::EnumIsScoped).add({
            {   24, Station::Oven },
            {   25, Station::Storage },
            {   26, Station::Lacquer },
        }),
        // enum 'CallPhase'
        QtMocHelpers::EnumData<CallPhase>(27, 27, QMC::EnumIsScoped).add({
            {   28, CallPhase::Free },
            {   29, CallPhase::Pending },
            {   30, CallPhase::OnWay },
            {   31, CallPhase::AwaitingLoad },
            {   32, CallPhase::Working },
            {   33, CallPhase::ReadyToSend },
        }),
        // enum 'LoadKind'
        QtMocHelpers::EnumData<LoadKind>(34, 34, QMC::EnumIsScoped).add({
            {   14, LoadKind::None },
            {   35, LoadKind::FullBasket },
            {   36, LoadKind::EmptyBasket },
        }),
        // enum 'BasketPlace'
        QtMocHelpers::EnumData<BasketPlace>(37, 37, QMC::EnumIsScoped).add({
            {   24, BasketPlace::Oven },
            {   25, BasketPlace::Storage },
            {   38, BasketPlace::OnAgv },
        }),
        // enum 'OrderState'
        QtMocHelpers::EnumData<OrderState>(39, 39, QMC::EnumIsScoped).add({
            {   40, OrderState::Waiting },
            {   41, OrderState::InProgress },
            {   42, OrderState::Done },
        }),
    };
    QtMocHelpers::UintData qt_constructors {};
    QtMocHelpers::ClassInfos qt_classinfo({
            {    1,    0 },
    });
    return QtMocHelpers::metaObjectData<void, qt_meta_tag_ZN3AgvE_t>(QMC::PropertyAccessInStaticMetaCall, qt_stringData,
            qt_methods, qt_properties, qt_enums, qt_constructors, qt_classinfo);
}

static constexpr auto qt_staticMetaObjectContent_ZN3AgvE =
    Agv::qt_create_metaobjectdata<qt_meta_tag_ZN3AgvE_t>();
static constexpr auto qt_staticMetaObjectStaticContent_ZN3AgvE =
    qt_staticMetaObjectContent_ZN3AgvE.staticData;
static constexpr auto qt_staticMetaObjectRelocatingContent_ZN3AgvE =
    qt_staticMetaObjectContent_ZN3AgvE.relocatingData;

Q_CONSTINIT const QMetaObject Agv::staticMetaObject = { {
    nullptr,
    qt_staticMetaObjectStaticContent_ZN3AgvE.stringdata,
    qt_staticMetaObjectStaticContent_ZN3AgvE.data,
    nullptr,
    nullptr,
    qt_staticMetaObjectRelocatingContent_ZN3AgvE.metaTypes,
    nullptr
} };

QT_WARNING_POP

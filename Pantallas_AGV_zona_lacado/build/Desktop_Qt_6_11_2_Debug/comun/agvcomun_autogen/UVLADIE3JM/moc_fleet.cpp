/****************************************************************************
** Meta object code from reading C++ file 'fleet.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.11.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../../../comun/src/fleet.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'fleet.h' doesn't include <QObject>."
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
struct qt_meta_tag_ZN5FleetE_t {};
} // unnamed namespace

template <> constexpr inline auto Fleet::qt_create_metaobjectdata<qt_meta_tag_ZN5FleetE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "Fleet",
        "QML.Element",
        "auto",
        "QML.Singleton",
        "true",
        "simulationChanged",
        "",
        "nowChanged",
        "message",
        "text",
        "sendToCharge",
        "agvId",
        "resume",
        "acknowledge",
        "alarmKey",
        "routeIsClear",
        "agvs",
        "AgvModel*",
        "alarms",
        "AlarmModel*",
        "oven",
        "CallPoint*",
        "storage",
        "lacquer",
        "production",
        "Production*",
        "now",
        "simulation",
        "SimulatedPlant*"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'simulationChanged'
        QtMocHelpers::SignalData<void()>(5, 6, QMC::AccessPublic, QMetaType::Void),
        // Signal 'nowChanged'
        QtMocHelpers::SignalData<void()>(7, 6, QMC::AccessPublic, QMetaType::Void),
        // Signal 'message'
        QtMocHelpers::SignalData<void(const QString &)>(8, 6, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 9 },
        }}),
        // Method 'sendToCharge'
        QtMocHelpers::MethodData<void(int)>(10, 6, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 11 },
        }}),
        // Method 'resume'
        QtMocHelpers::MethodData<void(int)>(12, 6, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 11 },
        }}),
        // Method 'acknowledge'
        QtMocHelpers::MethodData<void(const QString &)>(13, 6, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 14 },
        }}),
        // Method 'routeIsClear'
        QtMocHelpers::MethodData<bool(int) const>(15, 6, QMC::AccessPublic, QMetaType::Bool, {{
            { QMetaType::Int, 11 },
        }}),
    };
    QtMocHelpers::UintData qt_properties {
        // property 'agvs'
        QtMocHelpers::PropertyData<AgvModel*>(16, 0x80000000 | 17, QMC::DefaultPropertyFlags | QMC::EnumOrFlag | QMC::Constant),
        // property 'alarms'
        QtMocHelpers::PropertyData<AlarmModel*>(18, 0x80000000 | 19, QMC::DefaultPropertyFlags | QMC::EnumOrFlag | QMC::Constant),
        // property 'oven'
        QtMocHelpers::PropertyData<CallPoint*>(20, 0x80000000 | 21, QMC::DefaultPropertyFlags | QMC::EnumOrFlag | QMC::Constant),
        // property 'storage'
        QtMocHelpers::PropertyData<CallPoint*>(22, 0x80000000 | 21, QMC::DefaultPropertyFlags | QMC::EnumOrFlag | QMC::Constant),
        // property 'lacquer'
        QtMocHelpers::PropertyData<CallPoint*>(23, 0x80000000 | 21, QMC::DefaultPropertyFlags | QMC::EnumOrFlag | QMC::Constant),
        // property 'production'
        QtMocHelpers::PropertyData<Production*>(24, 0x80000000 | 25, QMC::DefaultPropertyFlags | QMC::EnumOrFlag | QMC::Constant),
        // property 'now'
        QtMocHelpers::PropertyData<QDateTime>(26, QMetaType::QDateTime, QMC::DefaultPropertyFlags, 1),
        // property 'simulation'
        QtMocHelpers::PropertyData<SimulatedPlant*>(27, 0x80000000 | 28, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 0),
    };
    QtMocHelpers::UintData qt_enums {
    };
    QtMocHelpers::UintData qt_constructors {};
    QtMocHelpers::ClassInfos qt_classinfo({
            {    1,    2 },
            {    3,    4 },
    });
    return QtMocHelpers::metaObjectData<Fleet, void>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums, qt_constructors, qt_classinfo);
}
Q_CONSTINIT const QMetaObject Fleet::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN5FleetE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN5FleetE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN5FleetE_t>.metaTypes,
    nullptr
} };

void Fleet::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<Fleet *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->simulationChanged(); break;
        case 1: _t->nowChanged(); break;
        case 2: _t->message((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 3: _t->sendToCharge((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        case 4: _t->resume((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        case 5: _t->acknowledge((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 6: { bool _r = _t->routeIsClear((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (Fleet::*)()>(_a, &Fleet::simulationChanged, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (Fleet::*)()>(_a, &Fleet::nowChanged, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (Fleet::*)(const QString & )>(_a, &Fleet::message, 2))
            return;
    }
    if (_c == QMetaObject::RegisterPropertyMetaType) {
        switch (_id) {
        default: *reinterpret_cast<int*>(_a[0]) = -1; break;
        case 0:
            *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< AgvModel* >(); break;
        case 1:
            *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< AlarmModel* >(); break;
        case 4:
        case 3:
        case 2:
            *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< CallPoint* >(); break;
        case 5:
            *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< Production* >(); break;
        case 7:
            *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< SimulatedPlant* >(); break;
        }
    }
    if (_c == QMetaObject::ReadProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast<AgvModel**>(_v) = _t->agvs(); break;
        case 1: *reinterpret_cast<AlarmModel**>(_v) = _t->alarms(); break;
        case 2: *reinterpret_cast<CallPoint**>(_v) = _t->oven(); break;
        case 3: *reinterpret_cast<CallPoint**>(_v) = _t->storage(); break;
        case 4: *reinterpret_cast<CallPoint**>(_v) = _t->lacquer(); break;
        case 5: *reinterpret_cast<Production**>(_v) = _t->production(); break;
        case 6: *reinterpret_cast<QDateTime*>(_v) = _t->now(); break;
        case 7: *reinterpret_cast<SimulatedPlant**>(_v) = _t->simulation(); break;
        default: break;
        }
    }
}

const QMetaObject *Fleet::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *Fleet::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN5FleetE_t>.strings))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int Fleet::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 7)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 7;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 7)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 7;
    }
    if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::BindableProperty
            || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 8;
    }
    return _id;
}

// SIGNAL 0
void Fleet::simulationChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void Fleet::nowChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void Fleet::message(const QString & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 2, nullptr, _t1);
}
QT_WARNING_POP

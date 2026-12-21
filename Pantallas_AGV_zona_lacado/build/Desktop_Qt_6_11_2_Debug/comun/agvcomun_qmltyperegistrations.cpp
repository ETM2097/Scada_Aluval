/****************************************************************************
** Generated QML type registration code
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <QtQml/qqml.h>
#include <QtQml/qqmlmoduleregistration.h>

#if __has_include(<agvmodel.h>)
#  include <agvmodel.h>
#endif
#if __has_include(<agvtypes.h>)
#  include <agvtypes.h>
#endif
#if __has_include(<alarm.h>)
#  include <alarm.h>
#endif
#if __has_include(<alarmmodel.h>)
#  include <alarmmodel.h>
#endif
#if __has_include(<callpoint.h>)
#  include <callpoint.h>
#endif
#if __has_include(<fleet.h>)
#  include <fleet.h>
#endif
#if __has_include(<production.h>)
#  include <production.h>
#endif
#if __has_include(<recordmodel.h>)
#  include <recordmodel.h>
#endif
#if __has_include(<session.h>)
#  include <session.h>
#endif
#if __has_include(<simulatedplant.h>)
#  include <simulatedplant.h>
#endif


#if !defined(QT_STATIC)
#define Q_QMLTYPE_EXPORT Q_DECL_EXPORT
#else
#define Q_QMLTYPE_EXPORT
#endif
Q_QMLTYPE_EXPORT void qml_register_types_AgvComun()
{
    qmlRegisterModule("AgvComun", 254, 0);
    QT_WARNING_PUSH QT_WARNING_DISABLE_DEPRECATED
    {
        Q_CONSTINIT static auto metaType = QQmlPrivate::metaTypeForNamespace(
            [](const QtPrivate::QMetaTypeInterface *) {return &Agv::staticMetaObject;},
            "Agv");
        QMetaType(&metaType).id();
    }
    qmlRegisterNamespaceAndRevisions(&Agv::staticMetaObject, "AgvComun", 254, nullptr, &Agv::staticMetaObject, nullptr);
    qmlRegisterEnum<Agv::State>("Agv::State");
    qmlRegisterEnum<Agv::Zone>("Agv::Zone");
    qmlRegisterEnum<Agv::Station>("Agv::Station");
    qmlRegisterEnum<Agv::CallPhase>("Agv::CallPhase");
    qmlRegisterEnum<Agv::LoadKind>("Agv::LoadKind");
    qmlRegisterEnum<Agv::BasketPlace>("Agv::BasketPlace");
    qmlRegisterEnum<Agv::OrderState>("Agv::OrderState");
    QMetaType::fromType<AgvBackend *>().id();
    qmlRegisterTypesAndRevisions<AgvModel>("AgvComun", 254);
    qmlRegisterTypesAndRevisions<Alarm>("AgvComun", 254);
    qmlRegisterTypesAndRevisions<AlarmModel>("AgvComun", 254);
    qmlRegisterTypesAndRevisions<CallPoint>("AgvComun", 254);
    qmlRegisterTypesAndRevisions<Fleet>("AgvComun", 254);
    qmlRegisterTypesAndRevisions<Production>("AgvComun", 254);
    QMetaType::fromType<QAbstractItemModel *>().id();
    qmlRegisterEnum<QAbstractItemModel::LayoutChangeHint>("QAbstractItemModel::LayoutChangeHint");
    qmlRegisterEnum<QAbstractItemModel::CheckIndexOption>("QAbstractItemModel::CheckIndexOption");
    QMetaType::fromType<QAbstractListModel *>().id();
    qmlRegisterTypesAndRevisions<RecordModel>("AgvComun", 254);
    qmlRegisterTypesAndRevisions<Session>("AgvComun", 254);
    qmlRegisterEnum<Session::Role>("Session::Role");
    qmlRegisterTypesAndRevisions<SimulatedPlant>("AgvComun", 254);
    QT_WARNING_POP
    qmlRegisterModule("AgvComun", 254, 254);
}

static const QQmlModuleRegistration agvComunRegistration("AgvComun", qml_register_types_AgvComun);

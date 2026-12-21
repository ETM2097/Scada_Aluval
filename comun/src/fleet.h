#pragma once

#include "agvbackend.h"
#include "agvmodel.h"
#include "alarmmodel.h"
#include "alarmregister.h"
#include "callpoint.h"
#include "production.h"
#include "simulatedplant.h"

#include <QObject>
#include <QTimer>

// Punto de entrada de las pantallas: en QML, "Fleet". Recibe los datos del backend,
// los reparte entre los modelos y anade las alarmas propias de este terminal.
class Fleet : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(AgvModel *agvs READ agvs CONSTANT)
    Q_PROPERTY(AlarmModel *alarms READ alarms CONSTANT)
    Q_PROPERTY(CallPoint *oven READ oven CONSTANT)
    Q_PROPERTY(CallPoint *storage READ storage CONSTANT)
    Q_PROPERTY(CallPoint *lacquer READ lacquer CONSTANT)
    Q_PROPERTY(Production *production READ production CONSTANT)
    Q_PROPERTY(QDateTime now READ now NOTIFY nowChanged) // Hora de la planta
    // La planta simulada, si esta dentro de este programa. Conectada al servidor, null
    Q_PROPERTY(SimulatedPlant *simulation READ simulation NOTIFY simulationChanged)

public:
    explicit Fleet(QObject *parent = nullptr);

    // Conecta la fuente de datos y la arranca. Se llama una vez, desde main()
    void setBackend(AgvBackend *backend);

    AgvModel *agvs() { return &m_agvs; }
    AlarmModel *alarms() { return &m_alarms; }
    CallPoint *oven() { return &m_oven; }
    CallPoint *storage() { return &m_storage; }
    CallPoint *lacquer() { return &m_lacquer; }
    Production *production() { return &m_production; }
    QDateTime now() const { return m_backend ? m_backend->now() : QDateTime::currentDateTime(); }
    SimulatedPlant *simulation() const { return qobject_cast<SimulatedPlant *>(m_backend); }

    Q_INVOKABLE void sendToCharge(int agvId);
    Q_INVOKABLE void resume(int agvId);
    Q_INVOKABLE void acknowledge(const QString &alarmKey); // Vale para todos los terminales
    // false si el sensor del AGV sigue viendo el obstaculo
    Q_INVOKABLE bool routeIsClear(int agvId) const;

signals:
    void simulationChanged();
    void nowChanged();
    void message(const QString &text); // Aviso breve para el operario

private:
    void updateConnection();
    void setOwnAlarm(bool present, Alarm alarm);
    void showAlarms();

    AgvBackend *m_backend = nullptr;
    AgvModel m_agvs;
    AlarmModel m_alarms;             // Las que se ven: las dos listas siguientes
    QList<Alarm> m_plantAlarms;      // Comunes a todos los terminales
    AlarmRegister m_ownAlarms;       // Solo de este: su conexion y sus ordenes
    CallPoint m_oven;
    CallPoint m_storage;
    CallPoint m_lacquer;
    Production m_production;
    QTimer m_watchdog;
};

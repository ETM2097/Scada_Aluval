#pragma once

#include "agvtypes.h"

#include <QObject>

// Boton de llamada de un puesto. texto, detalle y si tiene que parpadear
class CallPoint : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Se obtiene de Fleet")
    Q_PROPERTY(QString text READ text NOTIFY changed)
    Q_PROPERTY(QString detail READ detail NOTIFY changed)
    Q_PROPERTY(bool inProgress READ inProgress NOTIFY changed)
    Q_PROPERTY(bool ready READ ready NOTIFY changed)
    Q_PROPERTY(bool awaitingLoad READ awaitingLoad NOTIFY changed)
    Q_PROPERTY(bool awaitingStore READ awaitingStore NOTIFY changed)

public:
    // callText: "LLAMAR AGV A HORNO". sendText: lo que hace al pulsarlo con un AGV listo
    CallPoint(Agv::Station station, const QString &callText, const QString &sendText,
              QObject *parent = nullptr);

    Agv::Station station() const { return m_station; }
    QString text() const;
    QString detail() const;
    bool inProgress() const; // La llamada sigue su curso con normalidad
    bool ready() const;      // Hay un AGV esperando a que lo carguen o lo manden
    // Hay un AGV en la zona: falta elegir la cesta e introducir los bultos
    bool awaitingLoad() const { return m_status.phase == Agv::CallPhase::AwaitingLoad; }
    // Un AGV ha traido una cesta del horno: falta decir en que ubicacion se ha dejado
    bool awaitingStore() const { return m_status.phase == Agv::CallPhase::AwaitingStore; }

    void update(const CallStatus &status);
    void setConnected(bool connected); // Sin conexion no se sabe como va la llamada

    Q_INVOKABLE void press() { emit pressed(m_station); }
    Q_INVOKABLE void finishLoad(int basketId, int profiles)
    {
        emit loadFinished(m_station, basketId, profiles);
    }
    Q_INVOKABLE void confirmStore(const QString &slot) { emit storeConfirmed(m_status.agvId, slot); }

signals:
    void changed();
    void pressed(Agv::Station station);
    void loadFinished(Agv::Station station, int basketId, int profiles);
    void storeConfirmed(int agvId, const QString &slot);

private:
    Agv::Station m_station;
    QString m_callText;
    QString m_sendText;
    CallStatus m_status;
    bool m_connected = true;
};

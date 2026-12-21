#pragma once

#include "agvtypes.h"
#include "alarm.h"

#include <QObject>

// Frontera entre las pantallas y la planta. Las pantallas solo conocen esta clase: detras
// esta la el servidor de la planta (NetworkBackend, por defecto) o la planta
// simulada (SimulatedPlant). Para una planta real bastaria con otra clase que la implemente.
class AgvBackend : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    virtual void start() = 0;

    // Hora de la planta: con ella se fechan las alarmas y los traslados
    virtual QDateTime now() const { return QDateTime::currentDateTime(); }

    virtual bool isConnected() const { return true; }

    // Boton de un puesto: llama a un AGV o, si ya hay uno listo, lo manda a la
    // zona siguiente
    virtual void requestCall(Agv::Station station) = 0;
    // Cierra la carga del AGV que esta en el puesto y lo manda a su destino. Los bultos ya
    // no se pueden cambiar
    virtual void requestFinishLoad(Agv::Station station, int basketId, int profiles) = 0;
    // El operario ha dejado en la ubicacion "slot" del almacen la cesta que trae el AGV del horno
    virtual void requestStore(int agvId, const QString &slot) = 0;
    virtual void requestCharge(int agvId) = 0;
    // El operario confirma que ha retirado el obstaculo y que el AGV puede seguir
    virtual void requestResume(int agvId) = 0;
    // Reconoce una alarma para todos los terminales
    virtual void requestAcknowledge(const QString &alarmKey) = 0;

signals:
    void connectionChanged();
    void agvLost(int agvId); // Se sabe que no hay comunicacion con el AGV, sin esperar a echarlo en falta
    // Cada AGV debe publicarse al menos una vez por segundo, aunque no cambie: si deja
    // de llegar, la pantalla lo da por desconectado
    void agvUpdated(const AgvStatus &status);
    void callUpdated(Agv::Station station, const CallStatus &status);
    // Estos cinco llevan siempre la lista completa y se emiten al empezar y cuando cambian
    void stockUpdated(const StockStatus &stock);
    void ordersUpdated(const QList<OrderStatus> &orders);
    void transfersUpdated(const QList<TransferStatus> &transfers); // Los de hoy
    void hoursUpdated(const QList<HourStatus> &hours);             // Las de hoy
    void alarmsUpdated(const QList<Alarm> &alarms);
    // La zona a la que se queria mandar un AGV esta ocupada
    void zoneOccupied(Agv::Zone zone);
    void commandRejected(const QString &reason);
};

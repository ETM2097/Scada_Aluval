#pragma once

#include "agvbackend.h"
#include "agvstatemachine.h"
#include "alarmregister.h"
#include "simulatedstock.h"

#include <QElapsedTimer>
#include <QList>
#include <QTimer>
#include <QVariantList>

// Planta simulada: tres AGV que se mueven entre zonas, cargan, descargan y gastan
// bateria. Hace tambien de gestor de flota (decide que AGV atiende cada llamada) y de
// registro de la jornada (traslados y contadores por hora).
class SimulatedPlant : public AgvBackend
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Se crea en C++")

    Q_PROPERTY(double speedFactor READ speedFactor WRITE setSpeedFactor NOTIFY speedFactorChanged)
    Q_PROPERTY(QVariantList automaticStations READ automaticStations NOTIFY automaticChanged)

public:
    explicit SimulatedPlant(QObject *parent = nullptr)
        : SimulatedPlant(QDateTime::currentDateTime(), parent) {}
    explicit SimulatedPlant(const QDateTime &startTime, QObject *parent = nullptr);

    void start() override;
    QDateTime now() const override; // Corre mas deprisa si se acelera la simulacion
    void requestCall(Agv::Station station) override;
    void requestFinishLoad(Agv::Station station, int basketId, int profiles) override;
    void requestStore(int agvId, const QString &slot) override;
    void requestCharge(int agvId) override;
    void requestResume(int agvId) override;
    void requestAcknowledge(const QString &alarmKey) override;

    // Puestos que maneja el propio simulador, porque su operario usa la otra pantalla
    void setAutomatic(const QList<Agv::Station> &stations);
    QVariantList automaticStations() const;
    Q_INVOKABLE void toggleAutomatic(Agv::Station station);

    // Avanza la simulacion. Lo llama el temporizador; las pruebas lo llaman directamente
    void advance(double seconds);

    int agvCount() const { return int(m_vehicles.size()); } // Se numeran desde el 1
    AgvStatus status(int agvId) const;
    CallStatus callStatus(Agv::Station station) const;
    const SimulatedStock &stock() const { return m_stock; }
    const QList<TransferStatus> &transfers() const { return m_transfers; }
    const QList<HourStatus> &hours() const { return m_hours; }

    double speedFactor() const { return m_speedFactor; }
    void setSpeedFactor(double factor);

    // Incidencias que se provocan a mano desde el panel de simulacion
    Q_INVOKABLE void setObstacle(int agvId, bool present);
    Q_INVOKABLE void setFault(int agvId, bool present);
    Q_INVOKABLE void setCommunicationLost(int agvId, bool lost);
    Q_INVOKABLE void setBattery(int agvId, double percent);
    Q_INVOKABLE bool communicationLost(int agvId) const;

signals:
    void speedFactorChanged();
    void automaticChanged();
    void published(); // Se acaban de publicar todos los datos

private:
    struct Vehicle
    {
        int id = 0;
        AgvStateMachine machine;
        double battery = 100.0;
        AgvLoad load;
        Agv::Zone zone = Agv::Zone::Parking;
        Agv::Zone destination = Agv::Zone::None;
        double distance = 0.0;  // m de la ruta actual
        double travelled = 0.0; // m recorridos
        double workLeft = 0.0;  // s que faltan de descarga, o de carga si la hace el simulador
        double waited = 0.0;    // s que lleva en espera con cesta
        bool obstacle = false;
        bool chargeRequested = false;
        bool communicationLost = false;
        QString faultCause;
    };

    static double zonePosition(Agv::Zone zone);
    static double routeLength(Agv::Zone from, Agv::Zone to);

    Vehicle *vehicle(int agvId);
    const Vehicle *vehicle(int agvId) const;
    static bool isAt(const Vehicle &v, Agv::Zone zone);
    bool isReserved(Agv::Zone zone) const;
    bool rejectIfUnreachable(const Vehicle &v);

    void step(double dt);
    void stepVehicle(Vehicle &v, double dt);
    void arrive(Vehicle &v);
    bool dispatch(Vehicle &v, Agv::Zone destination);
    bool finishLoad(Vehicle &v, Agv::Station station, int basketId, int profiles);
    // El AGV ha llegado al almacen con una cesta del horno y espera la ubicacion
    static bool awaitsStore(const Vehicle &v);
    void finishStore(Vehicle &v, const QString &slot);
    void call(Agv::Station station);
    QString reasonNotToCall(Agv::Station station) const; // Vacio si se puede
    HourStatus &currentHour();
    void startNewDay();
    Vehicle *candidateFor(Agv::Station station);
    void assignPendingCalls();
    void runAutomaticStations();
    AgvStatus statusOf(const Vehicle &v) const;
    void publish();

    QList<Vehicle> m_vehicles;
    QList<Agv::Station> m_pending; // Llamadas sin AGV, por orden de llegada
    QList<Agv::Station> m_automatic;
    SimulatedStock m_stock;
    QList<TransferStatus> m_transfers;
    QList<HourStatus> m_hours;
    int m_lastTransfer = 0;
    AlarmRegister m_alarms;
    bool m_alarmsChanged = true;
    bool m_recordsChanged = true; // Hay que publicar pedidos, cestas, traslados y horas
    QDateTime m_lacquerCalled;
    QTimer m_timer;
    QElapsedTimer m_sinceLastTick;
    QDateTime m_startTime;
    QDate m_today;
    double m_elapsed = 0.0; // s simulados
    double m_speedFactor = 1.0;
};

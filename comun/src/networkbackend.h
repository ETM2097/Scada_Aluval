#pragma once

#include "agvbackend.h"

#include <QElapsedTimer>
#include <QJsonObject>
#include <QSet>
#include <QTcpSocket>
#include <QTimer>

// Cliente del servidor de la planta (Qt Network): recibe los datos y le manda las ordenes.
// Los mensajes estan en networkprotocol.h. Si se corta, vuelve a conectarse solo.
class NetworkBackend : public AgvBackend
{
    Q_OBJECT

public:
    NetworkBackend(const QString &host, quint16 port, QObject *parent = nullptr);
    ~NetworkBackend() override;

    void start() override;
    QDateTime now() const override { return m_connected ? m_now : AgvBackend::now(); }
    bool isConnected() const override { return m_connected; }

    void requestCall(Agv::Station station) override;
    void requestFinishLoad(Agv::Station station, int basketId, int profiles) override;
    void requestStore(int agvId, const QString &slot) override;
    void requestCharge(int agvId) override;
    void requestResume(int agvId) override;
    void requestAcknowledge(const QString &alarmKey) override;

private:
    void connectToServer();
    void checkConnection();
    void setConnected(bool connected);
    void read();
    void handle(const QJsonObject &message);
    void send(const QJsonObject &order);

    QString m_host;
    quint16 m_port;
    QTcpSocket m_socket;
    QTimer m_checkTimer;
    QElapsedTimer m_lastData;    // Desde el ultimo estado recibido
    QElapsedTimer m_lastAttempt; // Desde el ultimo intento de conexion
    bool m_connected = false;
    QSet<int> m_knownAgvs;
    QDateTime m_now;
};

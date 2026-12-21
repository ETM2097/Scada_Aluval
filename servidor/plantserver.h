#pragma once

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QTcpServer>

class QTcpSocket;
class SimulatedPlant;

// Publica la planta a las pantallas por TCP (Qt Network) y le pasa sus ordenes. Los mensajes
// estan en networkprotocol.h.
//
// No hay cifrado ni usuarios: por eso, si no se pide otra cosa, solo atiende a programas
// de este mismo equipo.
class PlantServer : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString address READ address CONSTANT)
    Q_PROPERTY(int clients READ clients NOTIFY clientsChanged)

public:
    // Hay que crearlo antes de que la planta empiece a publicar
    PlantServer(SimulatedPlant *plant, quint16 port, bool allInterfaces, QObject *parent = nullptr);

    bool start(); // false si no se puede abrir el puerto
    void stop();  // Deja de publicar sin cerrar las conexiones, como si se colgara. Para las pruebas
    QString address() const { return m_address; }
    int clients() const { return int(m_clients.size()); }

signals:
    void clientsChanged();

private:
    void accept();
    void read(QTcpSocket *client);
    void execute(QTcpSocket *client, const QJsonObject &order);
    void setList(const QString &type, const QJsonValue &data);
    QByteArray state();
    void sendToAll(const QByteArray &message);

    SimulatedPlant *m_plant;
    QTcpServer m_server;
    quint16 m_port;
    bool m_allInterfaces;
    bool m_publishing = true;
    QString m_address;
    QList<QTcpSocket *> m_clients;
    QHash<QString, QByteArray> m_lists;    // Ultimo mensaje de cada lista, para los que se conectan
    QHash<int, QJsonObject> m_lastKnown;   // Ultimo estado de cada AGV con comunicacion
};

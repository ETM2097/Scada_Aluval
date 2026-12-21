#include "backendfactory.h"

#include "networkbackend.h"
#include "networkprotocol.h"
#include "simulatedplant.h"

#include <QCommandLineParser>
#include <QCoreApplication>

AgvBackend *createBackend(const QCoreApplication &app, const QList<Agv::Station> &automatic)
{
    QCommandLineParser parser;
    const QCommandLineOption simulation(QStringLiteral("simulacion"),
                                        QStringLiteral("Planta simulada dentro del programa, sin servidor."));
    const QCommandLineOption server(QStringLiteral("servidor"),
                                    QStringLiteral("Datos del servidor de otro equipo."),
                                    QStringLiteral("direccion"));
    parser.addHelpOption();
    parser.addOptions({simulation, server});
    parser.process(app);

    if (!parser.isSet(simulation)) {
        const QString host = parser.isSet(server) ? parser.value(server) : QStringLiteral("127.0.0.1");
        return new NetworkBackend(host, Protocol::DefaultPort);
    }
    auto *plant = new SimulatedPlant;
    plant->setAutomatic(automatic);
    return plant;
}

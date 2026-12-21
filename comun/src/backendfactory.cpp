#include "backendfactory.h"

#include "networkbackend.h"
#include "networkprotocol.h"
#include "simulatedplant.h"

#include <QCommandLineParser>
#include <QCoreApplication>

AgvBackend *createBackend(const QCoreApplication &app, const QList<Agv::Station> &automatic)
{
    QCommandLineParser parser;
    const QCommandLineOption local(QStringLiteral("conectar"),
                                   QStringLiteral("Datos del servidor de este mismo equipo."));
    const QCommandLineOption server(QStringLiteral("servidor"),
                                    QStringLiteral("Datos del servidor de otro equipo."),
                                    QStringLiteral("direccion"));
    parser.addHelpOption();
    parser.addOptions({local, server});
    parser.process(app);

    if (parser.isSet(server))
        return new NetworkBackend(parser.value(server), Protocol::DefaultPort);
    if (parser.isSet(local))
        return new NetworkBackend(QStringLiteral("127.0.0.1"), Protocol::DefaultPort);

    auto *plant = new SimulatedPlant;
    plant->setAutomatic(automatic);
    return plant;
}

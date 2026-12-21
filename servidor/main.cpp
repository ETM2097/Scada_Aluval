#include "fleet.h"
#include "networkprotocol.h"
#include "plantserver.h"
#include "simulatedplant.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(-1); }, Qt::QueuedConnection);

    // Con --red atiende tambien a otros equipos. No hay cifrado ni usuarios: solo en una red
    // de confianza
    const bool network = app.arguments().contains(QStringLiteral("--red"));

    auto *plant = new SimulatedPlant(&engine);
    PlantServer server(plant, Protocol::DefaultPort, network);
    if (!server.start()) {
        qCritical("No se puede abrir el puerto %d: puede que ya haya otro servidor en marcha",
                  Protocol::DefaultPort);
        return 1;
    }

    engine.singletonInstance<Fleet *>("AgvComun", "Fleet")->setBackend(plant);
    engine.setInitialProperties({{QStringLiteral("server"), QVariant::fromValue(&server)}});
    engine.loadFromModule("ServidorAGV", "Main");
    return app.exec();
}

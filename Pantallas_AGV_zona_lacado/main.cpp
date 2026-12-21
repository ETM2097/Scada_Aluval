#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include "backendfactory.h"
#include "fleet.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    // Planta simulada dentro del programa, en la que el simulador hace tambien de operario de
    // la otra pantalla. Con --conectar o --servidor, datos del servidor de la planta
    engine.singletonInstance<Fleet *>("AgvComun", "Fleet")->setBackend(createBackend(app, {Agv::Station::Oven, Agv::Station::Storage}));

    engine.loadFromModule("Pantallas_AGV_zona_lacado", "Main");

    return QGuiApplication::exec();
}

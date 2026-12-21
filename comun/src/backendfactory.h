#pragma once

#include "agvtypes.h"

#include <QList>

class AgvBackend;
class QCoreApplication;

// Elige de donde salen los datos de la pantalla, segun como se ha arrancado:
//   (nada)                    servidor de este mismo equipo
//   --servidor <direccion>    servidor de otro equipo
//   --simulacion              planta simulada dentro del programa, solo para esta pantalla
// automatic: puestos que maneja la planta simulada interna, por no haber otra pantalla
AgvBackend *createBackend(const QCoreApplication &app, const QList<Agv::Station> &automatic);

#include "Escenario.h"
#include <algorithm>
#include <cmath>

Escenario::Escenario(QObject *parent)
    : QObject(parent), fisica(1100.0, 395.0), heroe(new Heroe(100.0, 395.0)),
      jefeActual(nullptr), escenarioIglesia(nullptr), ondaX(0.0), ondaY(0.0),
      ondaRadio(0.0), posSalidaIglesiaX(0.0), siguienteObstaculoX(450.0),
      siguienteEnemigoX(1150.0), nivelActual(1), dificultadActual(FACIL),
      tiempoTransicionNivel2(0.0f), tiempoMuerte(0.0f),
      tiempoSiguienteBalin(2.0f), tiempoBombaCielo(1.8f),
      tiempoBalinParabolico(2.4f), tiempoGolpazo(0.0f), estadoBanderas(0),
      generadorAleatorio(random_device{}()) {
  obstaculos.reserve(16);
  iglesias.reserve(3);
  inicializarIglesias();
  generarObstaculosPorDesplazamiento();
}

Escenario::~Escenario() {
  delete heroe;
  delete jefeActual;
  delete escenarioIglesia;
  for (Obstaculo *obs : obstaculos) {
    delete obs;
  }
  obstaculos.clear();
  for (PuntoMuerto *ig : iglesias) {
    delete ig;
  }
  iglesias.clear();
}

void Escenario::setDificultad(Dificultad d) {
  dificultadActual = d;
  double tiempoCombo = (dificultadActual == DIFICIL) ? 5.0 : 7.0;
  for (PuntoMuerto *ig : iglesias) {
    if (ig) {
      ig->setTiempoLimiteQTE(tiempoCombo);
    }
  }
}

void Escenario::inicializarIglesias() {
  static constexpr int teclasPosibles[4] = {'G', 'H', 'J', 'K'};
  static constexpr double posicionesX[3] = {700.0, 2300.0, 3900.0};
  const double tiempoCombo = (dificultadActual == DIFICIL) ? 5.0 : 7.0;

  uniform_int_distribution<size_t> distTecla(0, 3);
  iglesias.reserve(3);
  for (double posX : posicionesX) {
    vector<int> combo;
    combo.reserve(4);
    for (int i = 0; i < 4; ++i) {
      combo.push_back(teclasPosibles[distTecla(generadorAleatorio)]);
    }
    iglesias.push_back(new PuntoMuerto(posX, combo, tiempoCombo));
  }
}

void Escenario::entrarAIglesia(PuntoMuerto *punto) {
  if (!punto || !heroe || escenarioIglesia)
    return;

  setBandera(BANDERA_EN_IGLESIA, true);
  setBandera(BANDERA_QTE_VISIBLE, false);
  escenarioIglesia =
      new Iglesia(punto->getPosX() + 80.0, fisica.getNivelSueloY(), 12.0,
                  dificultadActual == DIFICIL);

  heroe->setPos(80.0, fisica.getNivelSueloY());
  heroe->setVel(0.0, 0.0);
  heroe->setEnSuelo(true);

  emit qteActualizado(-1, 0.0, false);
  emit escenarioCambiado(true);

  for (Buff *b : escenarioIglesia->getPoderes()) {
    emit entidadCreada(b);
  }
}

void Escenario::salirDeIglesia() {
  if (!escenarioIglesia || !heroe)
    return;

  for (Buff *b : escenarioIglesia->getPoderes()) {
    if (b && b->estaActiva()) {
      b->setActiva(false);
      emit entidadEliminada(b);
    }
  }

  posSalidaIglesiaX = escenarioIglesia->getPosXRetornoCalle();
  setBandera(BANDERA_PROTECCION_IGLESIA, true);

  if (nivelActual == 2) {
    // En Nivel 2, ubicar a Finn sobre el castillo más cercano al punto de
    // retorno
    Obstaculo *mejorCastillo = nullptr;
    double mejorDist = 1e9;
    for (Obstaculo *obs : obstaculos) {
      if (obs && obs->getTipo() == Obstaculo::CASTILLO && obs->estaActiva()) {
        double centro = obs->getPosX() + obs->getAncho() * 0.5;
        double d = abs(centro - posSalidaIglesiaX);
        if (d < mejorDist) {
          mejorDist = d;
          mejorCastillo = obs;
        }
      }
    }
    if (mejorCastillo) {
      heroe->setPos(mejorCastillo->getPosX() + mejorCastillo->getAncho() * 0.5 -
                        heroe->getAncho() * 0.5,
                    mejorCastillo->getPosY() + mejorCastillo->getMargenTop() -
                        heroe->getAlto());
    } else {
      heroe->setPos(posSalidaIglesiaX, fisica.getNivelSueloY());
    }
  } else {
    heroe->setPos(posSalidaIglesiaX, fisica.getNivelSueloY());
  }
  heroe->setVel(0.0, 0.0);
  heroe->setEnSuelo(true);

  delete escenarioIglesia;
  escenarioIglesia = nullptr;
  setBandera(BANDERA_EN_IGLESIA, false);

  emit escenarioCambiado(false);
}

void Escenario::iniciarZonaPuertaJefe() {
  if (tieneBandera(BANDERA_EN_ZONA_PUERTA) || !heroe)
    return;

  setBandera(BANDERA_EN_ZONA_PUERTA, true);

  emit qteActualizado(-1, 0.0, false);

  const int anchoPuerta = 65;
  const int altoPuerta = 110;

  if (nivelActual == 2) {
    // En Nivel 2, conservar los castillos hasta que Finn entre por la puerta al
    // Palacio
    double maxDerX = DISTANCIA_FASE_JEFE;
    for (auto it = obstaculos.begin(); it != obstaculos.end();) {
      Obstaculo *obs = *it;
      if (obs && obs->getTipo() == Obstaculo::CASTILLO) {
        if (obs->estaActiva()) {
          double der = obs->getPosX() + obs->getAncho();
          if (der > maxDerX) {
            maxDerX = der;
          }
        }
        ++it;
      } else {
        if (obs) {
          obs->setActiva(false);
          emit entidadEliminada(obs);
          delete obs;
        }
        it = obstaculos.erase(it);
      }
    }

    // Castillo final de acceso con la puerta sobre su techo (desde Y=600)
    const double basePantallaY = 600.0;
    const int wFinal = 320;
    const int hFinal = 187;
    double xFinal = maxDerX + 85.0;
    auto *castilloFinal =
        new Obstaculo(xFinal, basePantallaY - hFinal, 0.0, 0.0, 1, wFinal,
                      hFinal, false, Obstaculo::CASTILLO, 0);
    agregarObstaculo(castilloFinal);

    double puertaX = xFinal + wFinal - anchoPuerta - 35.0;
    double puertaY =
        castilloFinal->getPosY() + castilloFinal->getMargenTop() - altoPuerta;
    agregarObstaculo(new Obstaculo(puertaX, puertaY, 0.0, 0.0, 0, anchoPuerta,
                                   altoPuerta, false,
                                   Obstaculo::PUERTA_TIENDA));
  } else {
    // Nivel 1: limpiar el escenario de caminata y colocar la puerta en el suelo
    for (Obstaculo *obs : obstaculos) {
      if (obs) {
        obs->setActiva(false);
        emit entidadEliminada(obs);
        delete obs;
      }
    }
    obstaculos.clear();

    const double piesSueloY = fisica.getNivelSueloY() + 80.0;
    agregarObstaculo(new Obstaculo(
        DISTANCIA_FASE_JEFE + 640.0, piesSueloY - altoPuerta, 0.0, 0.0, 0,
        anchoPuerta, altoPuerta, false, Obstaculo::PUERTA_TIENDA));
  }

  emit zonaPuertaIniciada(DISTANCIA_FASE_JEFE);
}

void Escenario::entrarTiendaLlorente() {
  if (tieneBandera(BANDERA_EN_TIENDA_LLORENTE) || !heroe)
    return;

  setBandera(BANDERA_EN_TIENDA_LLORENTE, true);
  setBandera(BANDERA_EN_ZONA_PUERTA, false);

  // Eliminar la puerta de transición
  for (Obstaculo *obs : obstaculos) {
    if (obs) {
      obs->setActiva(false);
      emit entidadEliminada(obs);
      delete obs;
    }
  }
  obstaculos.clear();

  // Ubicar a Finn al lado izquierdo de la Tienda de Llorente (1800x600)
  heroe->setPos(80.0, fisica.getNivelSueloY());
  heroe->setVel(0.0, 0.0);
  heroe->setEnSuelo(true);

  // Aparecer a Llorente al lado derecho de su tienda e inicializar Object Pool
  // de bombas (5 Fácil / 8 Difícil)
  if (jefeActual) {
    emit entidadEliminada(jefeActual);
    delete jefeActual;
    jefeActual = nullptr;
  }
  const double piesSueloY = fisica.getNivelSueloY() + 80.0;
  jefeActual =
      new Llorente(1520.0, piesSueloY - 90.0, dificultadActual == DIFICIL);
  inicializarPoolBombas();
  emit entidadCreada(jefeActual);
  emit tiendaLlorenteIniciada();
  emit jefeVidaCambiada(jefeActual->getVidaActual(),
                        jefeActual->getVidaMaxima());
}

void Escenario::entrarPalacioRey() {
  if (tieneBandera(BANDERA_EN_PALACIO_REY) || !heroe)
    return;

  setBandera(BANDERA_EN_PALACIO_REY, true);
  setBandera(BANDERA_EN_ZONA_PUERTA, false);

  // Eliminar la puerta de transición
  for (Obstaculo *obs : obstaculos) {
    if (obs) {
      obs->setActiva(false);
      emit entidadEliminada(obs);
      delete obs;
    }
  }
  obstaculos.clear();

  // Ubicar a Finn al lado izquierdo del Palacio del Rey (1800x600)
  heroe->setPos(80.0, fisica.getNivelSueloY());
  heroe->setVel(0.0, 0.0);
  heroe->setEnSuelo(true);

  // Aparecer al Rey de España al lado derecho de su palacio
  const double piesSueloY = fisica.getNivelSueloY() + 80.0;

  // Cuadrados de cobertura sin daño para bloquear/esquivar los misiles
  // dirigidos del Rey
  static constexpr double posCuadradosX[3] = {360.0, 760.0, 1160.0};
  for (size_t i = 0; i < 3; ++i) {
    double yCuadro = (i % 2 == 0) ? (piesSueloY - 56.0) : (piesSueloY - 120.0);
    agregarObstaculo(new Obstaculo(posCuadradosX[i], yCuadro, 0.0, 0.0, 0, 46,
                                   46, false, Obstaculo::PLATAFORMA));
  }

  if (jefeActual) {
    emit entidadEliminada(jefeActual);
    delete jefeActual;
    jefeActual = nullptr;
  }
  jefeActual = new ReyDeEspana(1520.0, piesSueloY - 100.0);
  inicializarPoolMisiles();
  emit entidadCreada(jefeActual);
  emit palacioReyIniciado();
  emit jefeVidaCambiada(jefeActual->getVidaActual(),
                        jefeActual->getVidaMaxima());
}

void Escenario::activarMuerteHeroe() {
  if (tieneBandera(BANDERA_MUERTE_PENDIENTE) || !heroe)
    return;
  setBandera(BANDERA_MUERTE_PENDIENTE, true);
  if (tieneBandera(BANDERA_QTE_VISIBLE)) {
    setBandera(BANDERA_QTE_VISIBLE, false);
    emit qteActualizado(-1, 0.0, false);
  }
  tiempoMuerte = 1.6f;
  heroe->setVel(0.0, 0.0);
  emit heroeMuerto();
}

void Escenario::reiniciarNivel(int nivel) {
  nivelActual = nivel;
  estadoBanderas =
      0; // Limpia todas las banderas de estado del escenario en 1 operación
  tiempoTransicionNivel2 = 0.0f;
  tiempoMuerte = 0.0f;
  tiempoGolpazo = 0.0f;
  emit ondaExpansivaActualizada(false, 0.0, 0.0, 0.0);

  if (jefeActual) {
    emit entidadEliminada(jefeActual);
    delete jefeActual;
    jefeActual = nullptr;
  }
  emit jefeVidaCambiada(0, 1);

  if (escenarioIglesia) {
    for (Buff *b : escenarioIglesia->getPoderes()) {
      if (b) {
        b->setActiva(false);
        emit entidadEliminada(b);
      }
    }
    delete escenarioIglesia;
    escenarioIglesia = nullptr;
  }

  for (Obstaculo *obs : obstaculos) {
    if (obs) {
      obs->setActiva(false);
      emit entidadEliminada(obs);
      delete obs;
    }
  }
  obstaculos.clear();

  for (PuntoMuerto *ig : iglesias) {
    delete ig;
  }
  iglesias.clear();

  if (heroe) {
    heroe->reiniciar(100.0, fisica.getNivelSueloY());
    heroe->setParacaidasDesbloqueado(nivel == 2);
    emit vidaCambiada(heroe->getVidaActual());
    emit poderesCambiados(heroe->getPoderesRecolectados());
    emit escudoUsosCambiados(heroe->getUsosEscudoJake());
  }

  siguienteObstaculoX = 450.0;
  siguienteEnemigoX = 1150.0;
  tiempoSiguienteBalin = 2.0f;
  tiempoBombaCielo = 1.8f;
  tiempoBalinParabolico = 2.4f;

  inicializarIglesias();
  emit nivelIniciado(nivel);

  if (nivel == 2) {
    generarCastillosNivel2();
    inicializarPoolBalines();
  } else {
    generarObstaculosPorDesplazamiento();
  }
}

void Escenario::iniciarNivel1() { reiniciarNivel(1); }

void Escenario::iniciarNivel2() { reiniciarNivel(2); }

void Escenario::agregarObstaculo(Obstaculo *obs) {
  if (!obs)
    return;
  obstaculos.push_back(obs);
  emit entidadCreada(obs);
}

void Escenario::inicializarPoolBombas() {
  const int tamPool = (dificultadActual == DIFICIL) ? 8 : 5;
  for (int i = 0; i < tamPool; ++i) {
    auto *bomba = new BombaFlorero(-500.0, -500.0, 0.0, 0.0, 1, 1.6);
    bomba->setActiva(false);
    agregarObstaculo(bomba);
  }
}

void Escenario::inicializarPoolMisiles() {
  const int tamPool = (dificultadActual == DIFICIL) ? 8 : 5;
  for (int i = 0; i < tamPool; ++i) {
    auto *misil = new ProyectilDirigido(-500.0, -500.0, 0.0, 0.0, 1);
    misil->setActiva(false);
    agregarObstaculo(misil);
  }
}

void Escenario::activarBombaDePool(double x, double y, double vx, double vy,
                                   double mecha) {
  for (Obstaculo *obs : obstaculos) {
    if (obs && obs->getTipo() == Obstaculo::BOMBA_FLORERO &&
        !obs->estaActiva()) {
      static_cast<BombaFlorero *>(obs)->reiniciar(x, y, vx, vy, mecha);
      return;
    }
  }
}

void Escenario::activarMisilDePool(double x, double y, double vx, double vy) {
  for (Obstaculo *obs : obstaculos) {
    if (obs && obs->getTipo() == Obstaculo::PROYECTIL_DIRIGIDO &&
        !obs->estaActiva()) {
      static_cast<ProyectilDirigido *>(obs)->reiniciar(x, y, vx, vy);
      return;
    }
  }
}

void Escenario::reposicionarObstaculoEstatico(Obstaculo *obs) {
  if (!obs)
    return;

  const double limiteSpawnX = DISTANCIA_FASE_JEFE - 250.0;
  if (siguienteObstaculoX >= limiteSpawnX) {
    // Ya se llegó al final de la calle: desactivar para liberar memoria
    obs->setActiva(false);
    return;
  }

  const double piesSueloY = fisica.getNivelSueloY() + 80.0;
  obs->setPos(siguienteObstaculoX, piesSueloY - obs->getAlto());
  obs->setActiva(true);

  uniform_real_distribution<double> distPaso(260.0, 500.0);
  siguienteObstaculoX += distPaso(generadorAleatorio);
}

void Escenario::generarObstaculosPorDesplazamiento() {
  if (!heroe)
    return;

  // Pool fijo de máximo 4 obstáculos estáticos en el suelo (sin new/delete
  // continuos)
  const double piesSueloY = fisica.getNivelSueloY() + 80.0;
  int estaticosEnPool = 0;
  for (const Obstaculo *obs : obstaculos) {
    if (obs && obs->getTipo() == Obstaculo::ESTATICO &&
        obs->getPosY() + obs->getAlto() >= piesSueloY - 5.0) {
      estaticosEnPool++;
    }
  }
  if (estaticosEnPool >= 4)
    return;

  const double limiteSpawnX = DISTANCIA_FASE_JEFE - 250.0;

  while (estaticosEnPool < 4 &&
         heroe->getPosX() + 850.0 >= siguienteObstaculoX &&
         siguienteObstaculoX < limiteSpawnX) {
    uniform_int_distribution<int> distAncho(120, 145);
    uniform_int_distribution<int> distAlto(82, 90);
    int anchoObs = distAncho(generadorAleatorio);
    int altoObs = distAlto(generadorAleatorio);

    agregarObstaculo(new Obstaculo(siguienteObstaculoX, piesSueloY - altoObs,
                                   0.0, 0.0, 1, anchoObs, altoObs, false));
    estaticosEnPool++;

    uniform_real_distribution<double> distPaso(260.0, 500.0);
    siguienteObstaculoX += distPaso(generadorAleatorio);
  }
}

void Escenario::generarCastillosNivel2() {
  // Dimensiones proporcionales sin compresión (escala uniforme 0.72x de los
  // sprites normalizados)
  static const int ANCHOS_CASTILLO[4] = {245, 187, 228, 187};
  static const int ALTOS_CASTILLO[4] = {187, 148, 173, 140};

  const double basePantallaY = 600.0;

  // Primer castillo seguro debajo de Finn, apoyado desde la base de la pantalla
  // (Y=600)
  int w0 = ANCHOS_CASTILLO[1];
  int h0 = ALTOS_CASTILLO[1];
  auto *primerCastillo = new Obstaculo(40.0, basePantallaY - h0, 0.0, 0.0, 1,
                                       w0, h0, false, Obstaculo::CASTILLO, 1);
  agregarObstaculo(primerCastillo);
  if (heroe) {
    heroe->setPos(80.0, primerCastillo->getPosY() +
                            primerCastillo->getMargenTop() - heroe->getAlto());
    heroe->setEnSuelo(true);
  }

  double cursorX = 40.0 + w0;
  int techoAnterior = static_cast<int>(primerCastillo->getPosY() +
                                       primerCastillo->getMargenTop());
  uniform_real_distribution<double> distGap(
      (dificultadActual == DIFICIL) ? 140.0 : 75.0,
      (dificultadActual == DIFICIL) ? 190.0 : 115.0);
  uniform_int_distribution<int> distVar(0, 3);

  // Pool fijo de 7 castillos en total (1 inicial + 6 reciclables)
  for (int i = 1; i < 7; ++i) {
    cursorX += distGap(generadorAleatorio);
    int v = distVar(generadorAleatorio);
    int w = ANCHOS_CASTILLO[v];
    int h = ALTOS_CASTILLO[v];
    Obstaculo tmp(cursorX, basePantallaY - h, 0.0, 0.0, 1, w, h, false,
                  Obstaculo::CASTILLO, v);
    int techoActual = static_cast<int>(tmp.getPosY() + tmp.getMargenTop());
    // Garantizar que la diferencia entre techos consecutivos sea siempre
    // saltable
    if (techoAnterior - techoActual > 55) {
      h -= (techoAnterior - techoActual - 55);
    } else if (techoActual - techoAnterior > 65) {
      h += (techoActual - techoAnterior - 65);
    }

    auto *castillo = new Obstaculo(cursorX, basePantallaY - h, 0.0, 0.0, 1, w,
                                   h, false, Obstaculo::CASTILLO, v);
    agregarObstaculo(castillo);
    cursorX += w;
    techoAnterior =
        static_cast<int>(castillo->getPosY() + castillo->getMargenTop());
  }
  siguienteObstaculoX = cursorX;
}

void Escenario::reposicionarCastillo(Obstaculo *castillo) {
  if (!castillo)
    return;

  // Asegurar que los castillos lleguen hasta la zona de la puerta del Rey (5400
  // px)
  const double limiteSpawnX = DISTANCIA_FASE_JEFE + 40.0;
  if (siguienteObstaculoX >= limiteSpawnX) {
    castillo->setActiva(false);
    return;
  }

  const double basePantallaY = 600.0;
  uniform_real_distribution<double> distGap(
      (dificultadActual == DIFICIL) ? 140.0 : 75.0,
      (dificultadActual == DIFICIL) ? 190.0 : 115.0);

  double nuevaX = siguienteObstaculoX + distGap(generadorAleatorio);
  if (nuevaX >= limiteSpawnX) {
    castillo->setActiva(false);
    return;
  }

  castillo->setPos(nuevaX, basePantallaY - castillo->getAlto());
  castillo->setActiva(true);
  siguienteObstaculoX = nuevaX + castillo->getAncho();
}

void Escenario::inicializarPoolBalines() {
  const int tamPool = (dificultadActual == DIFICIL) ? 8 : 6;
  for (int i = 0; i < tamPool; ++i) {
    auto *balin = new Obstaculo(-500.0, -500.0, 0.0, 0.0, 1, 28, 28, true,
                                Obstaculo::BALIN);
    balin->setActiva(false);
    agregarObstaculo(balin);
  }
}

void Escenario::activarBalinDePool(double x, double y, double vx, double vy,
                                   Obstaculo::Tipo tipo) {
  for (Obstaculo *obs : obstaculos) {
    if (obs &&
        (obs->getTipo() == Obstaculo::BALIN ||
         obs->getTipo() == Obstaculo::BALIN_PARABOLICO) &&
        !obs->estaActiva()) {
      obs->reiniciarBalin(x, y, vx, vy, tipo);
      emit balinParabolicoDisparado();
      return;
    }
  }
}

void Escenario::generarBalinesMoviles(double dt) {
  if (!heroe)
    return;

  tiempoSiguienteBalin -= static_cast<float>(dt);
  if (tiempoSiguienteBalin <= 0.0f) {
    // Calcular borde derecho visible de la cámara
    double camX = max(0.0, heroe->getPosX() - 250.0);
    if (camX > 10000.0 - 800.0)
      camX = 10000.0 - 800.0;
    double spawnX = camX + 820.0;

    // Altura aleatoria en un rango amplio del eje Y (desde altura de salto
    // hasta ras de suelo)
    uniform_real_distribution<double> distY(295.0, 455.0);
    uniform_real_distribution<double> distVel(-340.0, -260.0);
    uniform_real_distribution<float> distTiempo(2.0f, 3.5f);

    double spawnY = distY(generadorAleatorio);
    double vx = distVel(generadorAleatorio);

    // Balín móvil del Object Pool: 28x28 px, daño 1
    activarBalinDePool(spawnX, spawnY, vx, 0.0, Obstaculo::BALIN);

    tiempoSiguienteBalin = distTiempo(generadorAleatorio);
  }
}

void Escenario::reposicionarEnemigo(Obstaculo *enemigo) {
  if (!enemigo || !heroe)
    return;

  double camX = max(0.0, heroe->getPosX() - 250.0);
  if (camX > 10000.0 - 800.0)
    camX = 10000.0 - 800.0;

  const double piesSueloY = fisica.getNivelSueloY() + 80.0;
  uniform_real_distribution<double> distOffset(40.0, 460.0);
  uniform_real_distribution<double> distVel(-150.0, -105.0);

  double nuevaX = camX + 820.0 + distOffset(generadorAleatorio);
  double nuevaVx = distVel(generadorAleatorio);

  enemigo->setPos(nuevaX, piesSueloY - enemigo->getAlto());
  enemigo->setVel(nuevaVx, 0.0);
  enemigo->setActiva(true);
}

void Escenario::generarEnemigosPorDesplazamiento() {
  if (!heroe)
    return;

  // Pool fijo de máximo 1 enemigo: aparece según desplazamiento y se recicla
  int enemigosEnPool = 0;
  double maxEnemigoX = 0.0;
  for (const Obstaculo *obs : obstaculos) {
    if (obs && obs->getTipo() == Obstaculo::ENEMIGO) {
      enemigosEnPool++;
      if (obs->getPosX() > maxEnemigoX) {
        maxEnemigoX = obs->getPosX();
      }
    }
  }
  if (enemigosEnPool >= 1)
    return;

  if (heroe->getPosX() + 850.0 >= siguienteEnemigoX) {
    double camX = max(0.0, heroe->getPosX() - 250.0);
    if (camX > 10000.0 - 800.0)
      camX = 10000.0 - 800.0;

    uniform_real_distribution<double> distSeparacion(600.0, 950.0);
    double spawnX =
        max(camX + 880.0, maxEnemigoX + distSeparacion(generadorAleatorio));

    const double piesSueloY = fisica.getNivelSueloY() + 80.0;
    const int anchoEnemigo = 54;
    const int altoEnemigo = 66;

    uniform_real_distribution<double> distVel(-140.0, -100.0);
    double vx = distVel(generadorAleatorio);

    // Enemigo móvil en el suelo (destructible = true): 48x70 px, daño 1
    agregarObstaculo(new Obstaculo(spawnX, piesSueloY - altoEnemigo, vx, 0.0, 1,
                                   anchoEnemigo, altoEnemigo, true,
                                   Obstaculo::ENEMIGO));

    // El siguiente enemigo del pool solo aparecerá tras otro tramo de
    // desplazamiento
    siguienteEnemigoX =
        heroe->getPosX() + 850.0 + distSeparacion(generadorAleatorio);
  }
}

void Escenario::actualizarMundo(double dt) {
  if (tieneBandera(BANDERA_EN_IGLESIA) && escenarioIglesia) {
    if (heroe && heroe->estaActiva()) {
      fisica.aplicarGravedad(heroe, dt);
      heroe->actualizar(dt);
    }

    escenarioIglesia->actualizar(dt);

    // Colisión solo con poderes (Buff) dentro de la iglesia
    for (Buff *b : escenarioIglesia->getPoderesMut()) {
      if (!b || !b->estaActiva())
        continue;
      if (fisica.verificarColisionAABB(heroe, b, 10.0, 10.0)) {
        int usosEscudoPorItem = (nivelActual == 2) ? 1 : 2;
        b->aplicarA(heroe, usosEscudoPorItem);
        if (b->getTipo() == 0) {
          emit poderesCambiados(heroe->getPoderesRecolectados());
          emit poderRecogido();
        } else if (b->getTipo() == 1) {
          emit escudoUsosCambiados(heroe->getUsosEscudoJake());
          emit poderRecogido();
        } else if (b->getTipo() == 2) {
          emit vidaCambiada(heroe->getVidaActual());
          emit vidaRecogida();
        }
        emit entidadEliminada(b);
      }
    }

    if (heroe && escenarioIglesia->debeSalir(heroe->getPosX())) {
      salirDeIglesia();
    }
    return;
  }

  if (tieneBandera(BANDERA_MUERTE_PENDIENTE)) {
    tiempoMuerte -= static_cast<float>(dt);
    if (tiempoMuerte <= 0.0f) {
      reiniciarNivel(nivelActual);
    }
    return;
  }

  if (tieneBandera(BANDERA_VICTORIA_NIVEL_2)) {
    return;
  }

  if (tieneBandera(BANDERA_VICTORIA_NIVEL_1)) {
    tiempoTransicionNivel2 -= static_cast<float>(dt);
    if (tiempoTransicionNivel2 <= 0.0f) {
      iniciarNivel2();
    }
    return;
  }

  if (heroe && heroe->estaActiva()) {
    double prevPiesY = heroe->getPosY() + heroe->getAlto();
    const unsigned short mascaraFasesSinAbismo = BANDERA_EN_IGLESIA |
                                                 BANDERA_EN_TIENDA_LLORENTE |
                                                 BANDERA_EN_PALACIO_REY;
    bool conSueloBase =
        !(nivelActual == 2 && (estadoBanderas & mascaraFasesSinAbismo) == 0);
    fisica.aplicarGravedad(heroe, dt, conSueloBase);
    if (!tieneBandera(BANDERA_EN_IGLESIA) &&
        (!tieneBandera(BANDERA_EN_ZONA_PUERTA) || nivelActual == 2) &&
        !tieneBandera(BANDERA_EN_TIENDA_LLORENTE)) {
      fisica.resolverPlataformas(heroe, obstaculos, prevPiesY);
    }
    heroe->actualizar(dt);

    if (tieneBandera(BANDERA_GOLPAZO_PENDIENTE)) {
      tiempoGolpazo -= static_cast<float>(dt);
      if (tiempoGolpazo <= 0.0f) {
        tiempoGolpazo = 0.0f;
        ejecutarOndaGolpazo();
      }
    }

    // Desactivar protección de salida de iglesia cuando se mueva más de su
    // propio ancho
    if (tieneBandera(BANDERA_PROTECCION_IGLESIA) &&
        abs(heroe->getPosX() - posSalidaIglesiaX) > heroe->getAncho()) {
      setBandera(BANDERA_PROTECCION_IGLESIA, false);
    }

    const unsigned short mascaraFasesJefe = BANDERA_EN_ZONA_PUERTA |
                                            BANDERA_EN_TIENDA_LLORENTE |
                                            BANDERA_EN_PALACIO_REY;
    if ((estadoBanderas & mascaraFasesJefe) == 0 &&
        heroe->getPosX() >= DISTANCIA_FASE_JEFE) {
      iniciarZonaPuertaJefe();
    }

    if (tieneBandera(BANDERA_EN_TIENDA_LLORENTE) ||
        tieneBandera(BANDERA_EN_PALACIO_REY)) {
      // Mantener a Finn dentro de la arena del jefe [0, 1800]
      double maxX = 1800.0 - heroe->getAncho();
      if (heroe->getPosX() < 0.0) {
        heroe->setPos(0.0, heroe->getPosY());
      } else if (heroe->getPosX() > maxX) {
        heroe->setPos(maxX, heroe->getPosY());
      }

      if (jefeActual && jefeActual->estaActiva()) {
        auto *reyPrev = (jefeActual->getClaseEntidad() == Entidad::CLASE_REY)
                            ? static_cast<ReyDeEspana *>(jefeActual)
                            : nullptr;
        bool reySubiendoAntes = reyPrev ? (reyPrev->getVelY() < -100.0) : false;

        fisica.aplicarGravedad(jefeActual, dt);
        jefeActual->percibir(heroe);
        jefeActual->actualizar(dt);

        if (reyPrev && !reySubiendoAntes && reyPrev->getVelY() < -100.0) {
          emit reySalto();
        }

        if (jefeActual->getClaseEntidad() == Entidad::CLASE_LLORENTE) {
          auto *llorente = static_cast<Llorente *>(jefeActual);
          for (const auto &atk : llorente->getAtaquesPendientes()) {
            activarBombaDePool(atk.x, atk.y, atk.vx, atk.vy, 1.6);
          }
          llorente->limpiarAtaquesPendientes();
        } else if (jefeActual->getClaseEntidad() == Entidad::CLASE_REY) {
          auto *rey = static_cast<ReyDeEspana *>(jefeActual);
          for (const auto &disp : rey->getDisparosPendientes()) {
            activarMisilDePool(disp.x, disp.y, disp.vx, disp.vy);
          }
          rey->limpiarDisparosPendientes();
          if (rey->consumirOndaExpansiva()) {
            const double piesSueloY = fisica.getNivelSueloY() + 80.0;
            setBandera(BANDERA_ONDA_ACTIVA, true);
            ondaX = rey->getPosX() + rey->getAncho() * 0.5;
            ondaY = piesSueloY;
            ondaRadio = 24.0;
            setBandera(BANDERA_ONDA_YA_GOLPEO, false);
            emit ondaExpansivaActualizada(true, ondaX, ondaY, ondaRadio);
          }
        }
      }

      if (tieneBandera(BANDERA_ONDA_ACTIVA)) {
        ondaRadio += 720.0 * dt;
        const double radioMaxOnda =
            (dificultadActual == DIFICIL) ? 620.0 : 400.0;
        if (!tieneBandera(BANDERA_ONDA_YA_GOLPEO) && heroe &&
            !heroe->tieneEscudoJake()) {
          double heroeCentroX = heroe->getPosX() + heroe->getAncho() * 0.5;
          double heroeCentroY = heroe->getPosY() + heroe->getAlto() * 0.5;
          double dx = heroeCentroX - ondaX;
          double dy = heroeCentroY - ondaY;
          double dist = sqrt(dx * dx + dy * dy);
          if (dist <= ondaRadio) {
            setBandera(BANDERA_ONDA_YA_GOLPEO, true);
            fisica.aplicarOndaExpansiva(heroe, -420.0);
            double dir = (heroeCentroX < ondaX) ? -1.0 : 1.0;
            double distRestante = max(160.0, radioMaxOnda - abs(dx));
            double rapidezEmpuje = min(880.0, distRestante / 0.50);
            heroe->recibirEmpuje(dir * rapidezEmpuje, -420.0, 0.50);
            emit vidaCambiada(heroe->getVidaActual());
            if (!heroe->estaActiva()) {
              activarMuerteHeroe();
            } else {
              emit heroeHerido();
            }
            if (jefeActual && jefeActual->estaActiva()) {
              jefeActual->aprender(4);
            }
          }
        }
        if (ondaRadio >= radioMaxOnda) {
          setBandera(BANDERA_ONDA_ACTIVA, false);
          emit ondaExpansivaActualizada(false, 0.0, 0.0, 0.0);
        } else {
          emit ondaExpansivaActualizada(true, ondaX, ondaY, ondaRadio);
        }
      }

      // Lluvia aleatoria de bombas desde arriba en la Tienda de Llorente
      if (tieneBandera(BANDERA_EN_TIENDA_LLORENTE) && jefeActual &&
          jefeActual->estaActiva()) {
        tiempoBombaCielo -= static_cast<float>(dt);
        if (tiempoBombaCielo <= 0.0f) {
          double camX = max(0.0, min(1000.0, heroe->getPosX() - 250.0));
          uniform_real_distribution<double> distX(camX + 30.0, camX + 740.0);
          uniform_real_distribution<float> distTiempo(
              (dificultadActual == DIFICIL) ? 0.65f : 1.4f,
              (dificultadActual == DIFICIL) ? 1.25f : 2.5f);
          activarBombaDePool(distX(generadorAleatorio), -30.0, 0.0, 110.0, 1.5);
          tiempoBombaCielo = distTiempo(generadorAleatorio);
        }
      }

      // Disparos dirigidos aleatorios desde los bordes laterales en el Palacio
      // del Rey
      if (tieneBandera(BANDERA_EN_PALACIO_REY) && jefeActual &&
          jefeActual->estaActiva()) {
        tiempoBombaCielo -= static_cast<float>(dt);
        if (tiempoBombaCielo <= 0.0f) {
          double camX = max(0.0, min(1000.0, heroe->getPosX() - 250.0));
          uniform_int_distribution<int> distLado(0, 1);
          const double piesSueloY = fisica.getNivelSueloY() + 80.0;
          uniform_real_distribution<double> distY(130.0, piesSueloY - 40.0);
          uniform_real_distribution<float> distTiempo(0.9f, 1.6f);

          double spawnX = (distLado(generadorAleatorio) == 0) ? (camX - 10.0)
                                                              : (camX + 790.0);
          double spawnY = distY(generadorAleatorio);
          double dx = (heroe->getPosX() + heroe->getAncho() * 0.5) - spawnX;
          double dy = (heroe->getPosY() + heroe->getAlto() * 0.5) - spawnY;
          double mag = sqrt(dx * dx + dy * dy);
          double rapidez = 290.0;
          double vx = (mag > 1e-5) ? (dx / mag) * rapidez : -rapidez;
          double vy = (mag > 1e-5) ? (dy / mag) * rapidez : 0.0;

          activarMisilDePool(spawnX, spawnY, vx, vy);
          tiempoBombaCielo = distTiempo(generadorAleatorio);
        }
      }

      // Actualizar proyectiles lanzados por el jefe (parabólicos o dirigidos)
      for (Obstaculo *obs : obstaculos) {
        if (!obs || !obs->estaActiva())
          continue;
        if (obs->getTipo() == Obstaculo::BOMBA_FLORERO) {
          auto *bomba = static_cast<BombaFlorero *>(obs);
          bool explotadaAntes = bomba->estaExplotada();
          if (!explotadaAntes) {
            fisica.calcularTiroParabolico(bomba, dt);
          }
          bomba->actualizar(dt);
          if (!explotadaAntes && bomba->estaExplotada()) {
            emit bombaExplotada();
          }
        } else if (obs->getTipo() == Obstaculo::PROYECTIL_DIRIGIDO) {
          auto *proj = static_cast<ProyectilDirigido *>(obs);
          if (proj->esReboteConGravedad()) {
            // Rebotado por Escudo de Jake: cae por gravedad igual que los
            // balines
            proj->setVel(proj->getVelX(), proj->getVelY() + 1100.0 * dt);
            fisica.aplicarCinematica(proj, dt);
            proj->actualizar(dt);
          } else if (proj->estaReflejado()) {
            // Rebotado por Golpazo: deja de perseguir y viaja recto con su
            // última velocidad invertida
            fisica.aplicarCinematica(proj, dt);
            proj->actualizar(dt);

            // Si un misil reflejado por Golpazo impacta al Rey, le baja 3 veces
            // un golpe de espada (3 * 3 = 9 de daño) y regresa al Object Pool
            if (jefeActual && jefeActual->estaActiva() &&
                fisica.verificarColisionAABB(proj, jefeActual)) {
              proj->setActiva(false);
              jefeActual->recibirDano(9);
              jefeActual->aprender(1);
              emit jefeVidaCambiada(jefeActual->getVidaActual(),
                                    jefeActual->getVidaMaxima());
              if (!jefeActual->estaActiva()) {
                emit entidadEliminada(jefeActual);
                setBandera(BANDERA_VICTORIA_NIVEL_2, true);
                emit nivelCompletado(2);
              }
              continue;
            }
          } else {
            fisica.calcularPersecucion(proj, heroe, dt, 3.2);
            proj->actualizar(dt);
          }
          // Si el misil dirigido choca contra un cuadrado de cobertura, se
          // desactiva y regresa al Object Pool
          for (Obstaculo *bloque : obstaculos) {
            if (!bloque || !bloque->estaActiva() ||
                bloque->getTipo() != Obstaculo::PLATAFORMA)
              continue;
            if (fisica.verificarColisionAABB(proj, bloque)) {
              proj->setActiva(false);
              break;
            }
          }
        } else {
          fisica.aplicarCinematica(obs, dt);
          obs->actualizar(dt);
        }
      }
    } else if (tieneBandera(BANDERA_EN_ZONA_PUERTA)) {
      // Permitir que Finn siga caminando normalmente hasta la puerta sin cortes
      double maxX = DISTANCIA_FASE_JEFE + 800.0 - heroe->getAncho();
      if (heroe->getPosX() > maxX) {
        heroe->setPos(maxX, heroe->getPosY());
      }
      if (nivelActual == 2 && heroe->getPosY() >= 600.0) {
        heroe->recibirDano(heroe->getVidaActual());
        emit vidaCambiada(0);
        activarMuerteHeroe();
        return;
      }
    } else {
      if (nivelActual == 2) {
        generarBalinesMoviles(dt);

        // Balines verticales (de arriba hacia abajo) cuando Finn cruza espacios
        // entre techos
        bool sobreHueco = true;
        double hx = heroe->getPosX() + heroe->getAncho() * 0.5;
        for (const Obstaculo *obs : obstaculos) {
          if (obs && obs->getTipo() == Obstaculo::CASTILLO &&
              obs->estaActiva()) {
            if (hx >= obs->getPosX() &&
                hx <= obs->getPosX() + obs->getAncho()) {
              sobreHueco = false;
              break;
            }
          }
        }
        tiempoBombaCielo -= static_cast<float>(dt);
        if (sobreHueco && tiempoBombaCielo <= 0.0f) {
          uniform_real_distribution<double> distOffset(-18.0, 18.0);
          uniform_real_distribution<double> distVy(250.0, 320.0);
          uniform_real_distribution<float> distTiempoV(0.95f, 1.55f);
          activarBalinDePool(hx + distOffset(generadorAleatorio), -20.0, 0.0,
                             distVy(generadorAleatorio), Obstaculo::BALIN);
          tiempoBombaCielo = distTiempoV(generadorAleatorio);
        }

        // Balines parabólicos desde la izquierda:
        // - Difícil: estima la posición futura del héroe
        // - Fácil: tiro parabólico fijo y determinista sin estimar al héroe
        tiempoBalinParabolico -= static_cast<float>(dt);
        if (tiempoBalinParabolico <= 0.0f) {
          double camX =
              max(0.0, min(10000.0 - 800.0, heroe->getPosX() - 250.0));
          double spawnX = camX - 10.0;
          double spawnY = 0.0;
          double vx = 0.0;
          double vy = 0.0;

          if (dificultadActual == DIFICIL) {
            spawnY = max(120.0, heroe->getPosY() - 30.0);
            uniform_real_distribution<double> distErr(-35.0, 35.0);
            double targetX = heroe->getPosX() + heroe->getVelX() * 0.70 +
                             distErr(generadorAleatorio);
            double targetY = heroe->getPosY() + heroe->getAlto() * 0.5;
            double tVuelo = 1.15;
            vx = (targetX - spawnX) / tVuelo;
            vy = (targetY - spawnY - 0.5 * 1100.0 * tVuelo * tVuelo) / tVuelo;
          } else {
            // Punto de caída fijo respecto a la vista (trayectoria constante)
            spawnY = 200.0;
            double targetX = camX + 420.0;
            double targetY = 420.0;
            double tVuelo = 1.15;
            vx = (targetX - spawnX) / tVuelo;
            vy = (targetY - spawnY - 0.5 * 1100.0 * tVuelo * tVuelo) / tVuelo;
          }

          activarBalinDePool(spawnX, spawnY, vx, vy,
                             Obstaculo::BALIN_PARABOLICO);
          uniform_real_distribution<float> distTiempoP(
              (dificultadActual == DIFICIL) ? 1.8f : 2.6f,
              (dificultadActual == DIFICIL) ? 2.8f : 3.8f);
          tiempoBalinParabolico = distTiempoP(generadorAleatorio);
        }

        // En Nivel 2 (parkour de castillos): Finn cae al vacío y muere justo al
        // salir de la pantalla (Y >= 600)
        if (heroe->getPosY() >= 600.0) {
          heroe->recibirDano(heroe->getVidaActual());
          emit vidaCambiada(0);
          activarMuerteHeroe();
          return;
        }
      } else {
        generarObstaculosPorDesplazamiento();
        generarEnemigosPorDesplazamiento();
      }
    }
  }

  if (tieneBandera(BANDERA_EN_TIENDA_LLORENTE) ||
      tieneBandera(BANDERA_EN_PALACIO_REY) ||
      tieneBandera(BANDERA_EN_ZONA_PUERTA)) {
    // Golpes de Finn al jefe:
    // - Buff de Fuego (O): 6 puntos de daño por activación (4 golpes = 24)
    // - Espada normal (E): 3 de daño por pulsación (8 golpes = 24)
    if ((tieneBandera(BANDERA_EN_TIENDA_LLORENTE) ||
         tieneBandera(BANDERA_EN_PALACIO_REY)) &&
        jefeActual && jefeActual->estaActiva() && heroe) {
      double alcanceX =
          (heroe->tieneEspadaFuego() || heroe->tieneBuffFuego()) ? -16.0 : 12.0;
      if (fisica.verificarColisionAABB(heroe, jefeActual, alcanceX, 10.0)) {
        int danoAplicado = 0;
        if (heroe->consumirGolpeBuffAJefe()) {
          danoAplicado = (nivelActual == 2) ? 9 : 6;
        } else if (heroe->consumirGolpeEspadaAJefe()) {
          danoAplicado = 3;
        }

        if (danoAplicado > 0) {
          jefeActual->recibirDano(danoAplicado);
          jefeActual->aprender(1);
          emit jefeVidaCambiada(jefeActual->getVidaActual(),
                                jefeActual->getVidaMaxima());
          if (!jefeActual->estaActiva()) {
            emit entidadEliminada(jefeActual);
            if (nivelActual == 1 && !tieneBandera(BANDERA_VICTORIA_NIVEL_1)) {
              setBandera(BANDERA_VICTORIA_NIVEL_1, true);
              tiempoTransicionNivel2 = 2.5f;
              emit nivelCompletado(1);
            } else if (nivelActual == 2) {
              setBandera(BANDERA_VICTORIA_NIVEL_2, true);
              emit nivelCompletado(2);
            }
          }
        }
      }
    }
    verificarColisiones();
    return;
  }

  // Actualizar QTE de las iglesias cercanas en la calle
  bool hayQTEActivo = false;
  for (PuntoMuerto *ig : iglesias) {
    if (!ig || ig->estaAbierta() || ig->estaExpirada())
      continue;

    if (heroe && abs(heroe->getPosX() - ig->getPosX()) <= 140.0) {
      ig->iniciarQTE();
    }

    if (ig->estaQTEActivo()) {
      ig->actualizarQTE(dt);
      if (ig->estaQTEActivo()) {
        hayQTEActivo = true;
        setBandera(BANDERA_QTE_VISIBLE, true);
        emit qteActualizado(ig->indiceSpriteActual(),
                            ig->getTiempoRestanteQTE(), true);
      }
    }
  }
  if (!hayQTEActivo && tieneBandera(BANDERA_QTE_VISIBLE)) {
    setBandera(BANDERA_QTE_VISIBLE, false);
    emit qteActualizado(-1, 0.0, false);
  }

  for (Obstaculo *obs : obstaculos) {
    if (!obs || !obs->estaActiva())
      continue;

    // Las plataformas y castillos son superficies transitables, no hacen daño
    if (obs->getTipo() == Obstaculo::PLATAFORMA ||
        obs->getTipo() == Obstaculo::CASTILLO) {
      continue;
    }

    if (obs->getTipo() == Obstaculo::PROYECTIL_DIRIGIDO) {
      if (obs->estaReflejado()) {
        // Un misil reflejado conserva la última velocidad invertida en MRU
        fisica.aplicarCinematica(obs, dt);
      } else {
        fisica.calcularPersecucion(static_cast<ProyectilDirigido *>(obs), heroe,
                                   dt);
      }
    } else if (obs->getTipo() == Obstaculo::BOMBA_FLORERO) {
      fisica.calcularTiroParabolico(obs, dt);
    } else if (obs->getTipo() == Obstaculo::BALIN_PARABOLICO) {
      obs->setVel(obs->getVelX(), obs->getVelY() + 1100.0 * dt);
      fisica.aplicarCinematica(obs, dt);
    } else {
      fisica.aplicarCinematica(obs, dt);
    }
    obs->actualizar(dt);
  }

  verificarColisiones();
}

void Escenario::verificarColisiones() {
  if (!heroe || !heroe->estaActiva())
    return;

  // 1. Colisiones de rayos teledirigidos contra obstáculos intermedios (solo en
  // Palacio)
  if (tieneBandera(BANDERA_EN_PALACIO_REY)) {
    for (size_t i = 0; i < obstaculos.size(); ++i) {
      if (!obstaculos[i] ||
          obstaculos[i]->getTipo() != Obstaculo::PROYECTIL_DIRIGIDO ||
          !obstaculos[i]->estaActiva())
        continue;
      auto *proj = static_cast<ProyectilDirigido *>(obstaculos[i]);

      for (size_t j = 0; j < obstaculos.size(); ++j) {
        if (i == j)
          continue;
        Obstaculo *otro = obstaculos[j];
        if (!otro || !otro->estaActiva() || !otro->esDestructible())
          continue;

        if (fisica.verificarColisionAABB(proj, otro)) {
          proj->setActiva(false);
          otro->setActiva(false);
          if (otro->getTipo() != Obstaculo::PROYECTIL_DIRIGIDO &&
              otro->getTipo() != Obstaculo::BALIN &&
              otro->getTipo() != Obstaculo::BALIN_PARABOLICO &&
              otro->getTipo() != Obstaculo::BOMBA_FLORERO) {
            emit entidadEliminada(otro);
          }
          break;
        }
      }
    }
  }

  // 2. Colisiones de obstáculos contra el héroe
  // Hitbox ajustada en Finn (12 px lados, 10 px arriba) y reducida en el
  // obstáculo estático (8 px lados, 8 px arriba)
  const double MARGEN_X = 12.0;
  const double MARGEN_TOP = 10.0;
  const double MARGEN_OBS_X = 8.0;
  const double MARGEN_OBS_TOP = 8.0;

  for (Obstaculo *obs : obstaculos) {
    if (!obs || !obs->estaActiva())
      continue;

    // Las plataformas son superficies transitables, no hacen daño
    if (obs->getTipo() == Obstaculo::PLATAFORMA || obs->estaReflejado()) {
      continue;
    }

    // Mientras siga dentro de su ancho al salir de la iglesia, ningún obstáculo
    // le hace daño
    if (tieneBandera(BANDERA_PROTECCION_IGLESIA) &&
        obs->getTipo() != Obstaculo::PUERTA_TIENDA) {
      continue;
    }

    bool esBalin = (obs->getTipo() == Obstaculo::BALIN ||
                    obs->getTipo() == Obstaculo::BALIN_PARABOLICO);
    double obsMX = esBalin ? 1.5 : (obs->esDestructible() ? 0.0 : MARGEN_OBS_X);
    double obsMTop =
        esBalin ? 3.0 : (obs->esDestructible() ? 0.0 : obs->getMargenTop());

    // Si tiene la espada activa, ampliamos el alcance horizontal frente a
    // enemigos
    // Si tiene la espada o el buff de fuego activos, ampliamos el alcance
    // horizontal
    double heroeMX =
        (heroe->tieneBuffFuego() ||
         (obs->getTipo() == Obstaculo::ENEMIGO && heroe->tieneEspadaFuego()))
            ? -14.0
            : MARGEN_X;
    // Si está agachado, bajamos el límite superior del hitbox para esquivar
    // balas
    double heroeMTop = heroe->estaAgachado() ? 34.0 : MARGEN_TOP;

    if (fisica.verificarColisionAABB(heroe, obs, heroeMX, heroeMTop, obsMX,
                                     obsMTop)) {
      if (obs->getTipo() == Obstaculo::PUERTA_TIENDA) {
        // Puerta de transición al jefe del nivel actual
        if (nivelActual == 1) {
          entrarTiendaLlorente();
        } else {
          entrarPalacioRey();
        }
        return;
      }

      if (heroe->tieneBuffFuego() &&
          obs->getTipo() != Obstaculo::BOMBA_FLORERO &&
          obs->getTipo() != Obstaculo::CASTILLO) {
        // Poder Buff Fuego (5s): destruye bloques, balas y enemigos sin daño
        // (las bombas de florero SÍ explotan y dañan a Finn si las golpea con
        // la espada de fuego)
        if (obs->getTipo() == Obstaculo::ENEMIGO) {
          emit enemigoDerrotado();
          reposicionarEnemigo(obs);
        } else {
          obs->setActiva(false);
          if (obs->getTipo() != Obstaculo::PROYECTIL_DIRIGIDO &&
              obs->getTipo() != Obstaculo::BALIN &&
              obs->getTipo() != Obstaculo::BALIN_PARABOLICO) {
            emit entidadEliminada(obs);
          }
        }
        continue;
      }

      if (!obs->esDestructible()) {
        // Sin daño por arriba en bloques y castillos
        double piesHeroe = heroe->getPosY() + heroe->getAlto();
        double topObs = obs->getPosY() + obsMTop;
        if (piesHeroe <= topObs + 20.0) {
          continue;
        }

        // Toque lateral con el obstáculo estático: hace daño y empuja hacia
        // atrás
        double hx = heroe->getPosX() + MARGEN_X;
        double hw = heroe->getAncho() - 2.0 * MARGEN_X;
        double bx = obs->getPosX() + obsMX;
        double bw = obs->getAncho() - 2.0 * obsMX;

        double centroHeroe = hx + hw * 0.5;
        double centroObs = bx + bw * 0.5;

        bool chocaPorIzquierda = (centroHeroe <= centroObs);
        double nuevaX = chocaPorIzquierda
                            ? (bx - (heroe->getAncho() - MARGEN_X) - 1.0)
                            : (bx + bw - MARGEN_X + 1.0);
        double empujeX = chocaPorIzquierda ? -220.0 : 220.0;

        heroe->setPos(nuevaX, heroe->getPosY());

        if (!heroe->estaHerido()) {
          heroe->recibirDano(obs->getDano());
          emit vidaCambiada(heroe->getVidaActual());

          if (!heroe->estaActiva()) {
            activarMuerteHeroe();
          } else {
            emit heroeHerido();
            heroe->recibirEmpuje(empujeX, -300.0, 0.45);
          }
        }
      } else if (obs->getTipo() == Obstaculo::ENEMIGO) {
        // Si Escudo de Jake está activo: los enemigos pasan derecho sin hacer
        // daño
        if (heroe->tieneEscudoJake()) {
          continue;
        }
        // En modo Fácil: saltar encima del enemigo lo elimina sin hacer daño
        double piesHeroe = heroe->getPosY() + heroe->getAlto();
        if (dificultadActual == FACIL && heroe->getVelY() >= 0.0 &&
            piesHeroe <= obs->getPosY() + 24.0) {
          emit enemigoDerrotado();
          heroe->setVel(heroe->getVelX(), -320.0);
          heroe->setEnSuelo(false);
          reposicionarEnemigo(obs);
          continue;
        }
        // Enemigo móvil (soldado): solo lo derrota cuando la animación del
        // golpe ya es efectiva
        if (heroe->golpeEspadaEfectivo()) {
          emit enemigoDerrotado();
        } else if (!heroe->estaHerido()) {
          heroe->recibirDano(obs->getDano());
          emit vidaCambiada(heroe->getVidaActual());

          if (!heroe->estaActiva()) {
            activarMuerteHeroe();
          } else {
            emit heroeHerido();
            double empujeX =
                (heroe->getPosX() <= obs->getPosX()) ? -200.0 : 200.0;
            heroe->recibirEmpuje(empujeX, -260.0, 0.45);
          }
        }
        // Reciclaje (Object Pool): se reposiciona fuera de la cámara sin borrar
        // ni crear en Heap
        reposicionarEnemigo(obs);
      } else if (obs->getTipo() == Obstaculo::BOMBA_FLORERO) {
        auto *bomba = static_cast<BombaFlorero *>(obs);
        // Si el Escudo de Jake (P) está activo: atraviesa las bombas y esquiva
        // su impacto/explosión
        if (heroe->tieneEscudoJake()) {
          continue;
        }
        // BombaFlorero: si Finn no tiene Buff Fuego y no está herido, recibe
        // daño y retrocede
        if (!heroe->estaHerido()) {
          heroe->recibirDano(obs->getDano());
          emit vidaCambiada(heroe->getVidaActual());
          if (!heroe->estaActiva()) {
            activarMuerteHeroe();
          } else {
            emit heroeHerido();
            double empujeX =
                (heroe->getPosX() <= obs->getPosX()) ? -200.0 : 200.0;
            heroe->recibirEmpuje(empujeX, -260.0, 0.45);
          }
          if (jefeActual && jefeActual->estaActiva()) {
            jefeActual->aprender(4);
          }
        }
        if (!bomba->estaExplotada()) {
          bomba->explotar();
          emit bombaExplotada();
        }
      } else {
        // Balín o misil del Rey:
        // Si el Escudo de Jake (P) está activo, refleja el proyectil en la
        // trayectoria contraria sin dañar a Finn
        if (heroe->tieneEscudoJake()) {
          if (obs->getTipo() == Obstaculo::BALIN ||
              obs->getTipo() == Obstaculo::BALIN_PARABOLICO) {
            // Rebote elástico con constante k = 0.35 + caída por gravedad
            fisica.reflejarProyectil(obs, 0.35);
            if (obs->getVelY() == 0.0) {
              obs->setVel(obs->getVelX(), -140.0);
            }
            obs->setTipo(Obstaculo::BALIN_PARABOLICO);
          } else if (obs->getTipo() == Obstaculo::PROYECTIL_DIRIGIDO) {
            // Rebote con Escudo de Jake: k = 0.35 + caída por gravedad (igual
            // que los balines)
            fisica.reflejarProyectil(obs, 0.35);
            if (obs->getVelY() == 0.0) {
              obs->setVel(obs->getVelX(), -140.0);
            }
            obs->setReboteEscudo();
          }
          continue;
        }
        if (!heroe->estaHerido()) {
          heroe->recibirDano(obs->getDano());
          emit vidaCambiada(heroe->getVidaActual());

          if (!heroe->estaActiva()) {
            activarMuerteHeroe();
          } else {
            emit heroeHerido();
            double empujeX =
                (heroe->getPosX() <= obs->getPosX()) ? -180.0 : 180.0;
            heroe->recibirEmpuje(empujeX, -220.0, 0.45);
          }
        }
        obs->setActiva(false);
        if (obs->getTipo() != Obstaculo::PROYECTIL_DIRIGIDO &&
            obs->getTipo() != Obstaculo::BALIN &&
            obs->getTipo() != Obstaculo::BALIN_PARABOLICO) {
          emit entidadEliminada(obs);
        }
      }
    }
  }

  // 3. Liberar memoria del Heap de obstáculos desactivados o balas que salieron
  // de la pantalla
  double camX = max(0.0, heroe->getPosX() - 250.0);
  if (camX > 10000.0 - 800.0)
    camX = 10000.0 - 800.0;

  for (auto it = obstaculos.begin(); it != obstaculos.end();) {
    Obstaculo *obs = *it;

    // Los enemigos (soldado) se reciclan fuera de cámara cuando salen
    // por la izquierda
    if (obs && obs->getTipo() == Obstaculo::ENEMIGO) {
      if (obs->getPosX() + obs->getAncho() < camX - 20.0) {
        reposicionarEnemigo(obs);
      }
      ++it;
      continue;
    }

    // Los obstáculos estáticos del suelo se reciclan en pool; los de
    // plataformas quedan fijos
    const double piesSueloY = fisica.getNivelSueloY() + 80.0;
    const unsigned short mascaraFasesJefe = BANDERA_EN_ZONA_PUERTA |
                                            BANDERA_EN_TIENDA_LLORENTE |
                                            BANDERA_EN_PALACIO_REY;
    if (obs && obs->getTipo() == Obstaculo::ESTATICO && obs->estaActiva() &&
        (estadoBanderas & mascaraFasesJefe) == 0) {
      if (obs->getPosY() + obs->getAlto() < piesSueloY - 5.0) {
        ++it;
        continue;
      }
      if (obs->getPosX() + obs->getAncho() < camX - 40.0) {
        reposicionarObstaculoEstatico(obs);
        if (obs->estaActiva()) {
          ++it;
          continue;
        }
      } else {
        ++it;
        continue;
      }
    }

    // Los castillos del Nivel 2 se conservan hasta entrar por la puerta al
    // Palacio del Rey
    if (obs && obs->getTipo() == Obstaculo::CASTILLO && obs->estaActiva() &&
        (estadoBanderas &
         (BANDERA_EN_TIENDA_LLORENTE | BANDERA_EN_PALACIO_REY)) == 0) {
      if (!tieneBandera(BANDERA_EN_ZONA_PUERTA) &&
          obs->getPosX() + obs->getAncho() < camX - 40.0) {
        reposicionarCastillo(obs);
        if (obs->estaActiva()) {
          ++it;
          continue;
        }
      } else {
        ++it;
        continue;
      }
    }

    // Los cuadrados de cobertura del Palacio y plataformas permanecen activos
    // en la arena
    if (obs && obs->getTipo() == Obstaculo::PLATAFORMA && obs->estaActiva() &&
        !tieneBandera(BANDERA_EN_ZONA_PUERTA)) {
      ++it;
      continue;
    }

    if (obs && (obs->getTipo() == Obstaculo::BOMBA_FLORERO ||
                obs->getTipo() == Obstaculo::PROYECTIL_DIRIGIDO ||
                obs->getTipo() == Obstaculo::BALIN ||
                obs->getTipo() == Obstaculo::BALIN_PARABOLICO)) {
      bool fuera = false;
      if (tieneBandera(BANDERA_EN_TIENDA_LLORENTE)) {
        fuera = (obs->getPosX() < -50.0) || (obs->getPosX() > 1850.0);
      } else {
        fuera =
            (obs->getPosX() + obs->getAncho() < camX - 20.0) ||
            (obs->getPosX() > camX + 950.0) || (obs->getPosY() > 620.0) ||
            (obs->estaReflejado() && obs->getPosY() + obs->getAlto() < -40.0);
      }
      if (fuera) {
        obs->setActiva(false);
      }
      ++it;
      continue;
    }

    bool fueraDePantalla = false;
    if (obs) {
      if (tieneBandera(BANDERA_EN_TIENDA_LLORENTE)) {
        fueraDePantalla = (obs->getPosX() < -50.0) || (obs->getPosX() > 1850.0);
      } else if (obs->esDestructible()) {
        // Las balas se eliminan del Heap en cuanto salen por el borde
        // izquierdo, derecho o inferior (para balas verticales)
        fueraDePantalla = (obs->getPosX() + obs->getAncho() < camX - 20.0) ||
                          (obs->getPosX() > camX + 950.0) ||
                          (obs->getPosY() > 620.0);
      } else {
        fueraDePantalla =
            (obs->getPosX() < -200.0) || (obs->getPosX() > 10200.0);
      }
    }

    if (!obs || !obs->estaActiva() || fueraDePantalla) {
      if (obs) {
        obs->setActiva(false);
        if (obs->getTipo() != Obstaculo::PROYECTIL_DIRIGIDO &&
            obs->getTipo() != Obstaculo::BALIN &&
            obs->getTipo() != Obstaculo::BALIN_PARABOLICO) {
          emit entidadEliminada(obs);
        }
      }
      delete obs;
      it = obstaculos.erase(it);
    } else {
      ++it;
    }
  }
}

void Escenario::procesarTeclaCombo(int tecla) {
  if (tieneBandera(BANDERA_EN_IGLESIA))
    return;

  for (PuntoMuerto *ig : iglesias) {
    if (!ig || !ig->estaQTEActivo())
      continue;

    size_t indiceAntes = ig->getIndiceActual();
    if (ig->procesarTecla(tecla)) {
      entrarAIglesia(ig);
    } else {
      if (ig->getIndiceActual() > indiceAntes) {
        emit comboProgreso(static_cast<int>(ig->getIndiceActual()));
      }
      emit qteActualizado(ig->indiceSpriteActual(), ig->getTiempoRestanteQTE(),
                          true);
    }
    break;
  }
}

void Escenario::activarBuffFuegoHeroe() {
  if (!heroe)
    return;
  if (nivelActual == 2 && !heroe->isEnSuelo())
    return;
  double duracion = (nivelActual == 2) ? 0.95 : 5.0;
  if (heroe->activarBuffFuego(duracion)) {
    emit poderesCambiados(heroe->getPoderesRecolectados());
    emit buffFuegoActivado(nivelActual);

    if (nivelActual == 2) {
      // Nivel 2 (Golpazo de Jake): la onda expansiva se dispara por
      // temporizador lógico (0.40 s, coincidiendo con el impacto)
      setBandera(BANDERA_GOLPAZO_PENDIENTE, true);
      tiempoGolpazo = 0.40f;
    }
  }
}

void Escenario::ejecutarOndaGolpazo() {
  if (!heroe || !tieneBandera(BANDERA_GOLPAZO_PENDIENTE))
    return;
  setBandera(BANDERA_GOLPAZO_PENDIENTE, false);

  // Nivel 2 (Golpazo de Jake): refleja balines en radio 280 px en la
  // trayectoria contraria y en el Palacio del Rey devuelve los proyectiles
  // dirigidos con su última velocidad invertida
  const double hx = heroe->getPosX() + heroe->getAncho() * 0.5;
  const double hy = heroe->getPosY() + heroe->getAlto();
  const double RADIO_GOLPAZO = 280.0;

  for (Obstaculo *obs : obstaculos) {
    if (!obs || !obs->estaActiva() || obs->estaReflejado())
      continue;
    bool esProyectilRey = (obs->getTipo() == Obstaculo::PROYECTIL_DIRIGIDO);
    bool esBalin = (obs->getTipo() == Obstaculo::BALIN ||
                    obs->getTipo() == Obstaculo::BALIN_PARABOLICO);
    if (esProyectilRey && tieneBandera(BANDERA_EN_PALACIO_REY)) {
      fisica.reflejarProyectil(obs);
    } else if (esBalin) {
      double bx = obs->getPosX() + obs->getAncho() * 0.5;
      double by = obs->getPosY() + obs->getAlto() * 0.5;
      double dx = bx - hx;
      double dy = by - hy;
      if (dx * dx + dy * dy <= RADIO_GOLPAZO * RADIO_GOLPAZO) {
        fisica.reflejarProyectil(obs);
      }
    }
  }

  emit golpazoActivado(hx, hy, RADIO_GOLPAZO);
}

void Escenario::activarEscudoJakeHeroe() {
  if (!heroe)
    return;
  if (heroe->activarEscudoJake(2.5)) {
    emit escudoUsosCambiados(heroe->getUsosEscudoJake());
    emit escudoJakeActivado();
    if (tieneBandera(BANDERA_EN_PALACIO_REY) && jefeActual &&
        jefeActual->estaActiva()) {
      jefeActual->aprender(
          3); // El Rey aprende que Finn activó el Escudo de Jake
    }
  }
}

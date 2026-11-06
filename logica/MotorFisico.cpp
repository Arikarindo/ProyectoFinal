#include "MotorFisico.h"
#include <cmath>

MotorFisico::MotorFisico(double grav, double sueloY)
    : gravedad(grav), nivelSueloY(sueloY) {}

void MotorFisico::aplicarCinematica(Entidad *ent, double dt) const {
  if (!ent || !ent->estaActiva())
    return;

  double nx = ent->getPosX() + ent->getVelX() * dt;
  double ny = ent->getPosY() + ent->getVelY() * dt;
  ent->setPos(nx, ny);
}

void MotorFisico::aplicarGravedad(Personaje *p, double dt,
                                  bool conSueloBase) const {
  if (!p || !p->estaActiva())
    return;

  if (!p->isEnSuelo()) {
    const Heroe *h = (p->getClaseEntidad() == Entidad::CLASE_HEROE)
                         ? static_cast<const Heroe *>(p)
                         : nullptr;
    if (h && h->tieneParacaidas()) {
      // Caída lenta con el paracaídas de Jake
      double nuevaVelY = p->getVelY() + (gravedad * 0.22) * dt;
      if (nuevaVelY > 135.0) {
        nuevaVelY = 135.0;
      }
      p->setVel(p->getVelX(), nuevaVelY);
    } else {
      p->setVel(p->getVelX(), p->getVelY() + gravedad * dt);
    }
  }

  aplicarCinematica(p, dt);

  // Detección de contacto con el suelo (alineado con los pies del personaje)
  if (conSueloBase) {
    double sueloPersonaje = nivelSueloY + (80 - p->getAlto());
    if (p->getPosY() >= sueloPersonaje) {
      p->setPos(p->getPosX(), sueloPersonaje);
      p->setVel(p->getVelX(), 0.0);
      p->setEnSuelo(true);
    }
  }
}

void MotorFisico::resolverPlataformas(Personaje *p,
                                      const vector<Obstaculo *> &obstaculos,
                                      double prevPiesY) const {
  if (!p || !p->estaActiva())
    return;

  const double sueloPersonaje = nivelSueloY + (80 - p->getAlto());
  const double piesY = p->getPosY() + p->getAlto();
  const double pIzq = p->getPosX() + 12.0;
  const double pDer = p->getPosX() + p->getAncho() - 12.0;

  bool sobrePlataforma = false;
  for (const Obstaculo *obs : obstaculos) {
    if (!obs || !obs->estaActiva())
      continue;
    if (obs->getTipo() != Obstaculo::PLATAFORMA &&
        obs->getTipo() != Obstaculo::ESTATICO &&
        obs->getTipo() != Obstaculo::CASTILLO)
      continue;

    const double margenTop = obs->getMargenTop();
    const double platTop = obs->getPosY() + margenTop;
    const double platIzq = obs->getPosX();
    const double platDer = obs->getPosX() + obs->getAncho();

    if (pDer <= platIzq || pIzq >= platDer)
      continue;

    // Aterrizar desde arriba mientras cae o camina sobre la superficie
    if (p->getVelY() >= 0.0 && prevPiesY <= platTop + 10.0 &&
        piesY >= platTop) {
      p->setPos(p->getPosX(), platTop - p->getAlto());
      p->setVel(p->getVelX(), 0.0);
      p->setEnSuelo(true);
      sobrePlataforma = true;
      break;
    }
  }

  // Si salió del borde de una plataforma y está por encima del suelo base,
  // comienza a caer
  if (!sobrePlataforma && p->isEnSuelo() &&
      p->getPosY() < sueloPersonaje - 1.0) {
    p->setEnSuelo(false);
  }
}

void MotorFisico::calcularTiroParabolico(Obstaculo *obs, double dt) const {
  if (!obs || !obs->estaActiva())
    return;

  double sueloObstaculo = nivelSueloY + (80 - obs->getAlto());

  // Si ya reposa en el suelo, no seguir aplicando gravedad
  if (obs->getPosY() >= sueloObstaculo && obs->getVelY() >= 0.0 &&
      obs->getVelX() == 0.0) {
    return;
  }

  // Aceleración gravitacional vertical
  obs->setVel(obs->getVelX(), obs->getVelY() + gravedad * dt);
  aplicarCinematica(obs, dt);

  // Al tocar el suelo, el florero queda estático como bomba en el piso
  if (obs->getPosY() >= sueloObstaculo) {
    obs->setPos(obs->getPosX(), sueloObstaculo);
    obs->setVel(0.0, 0.0);
  }
}

void MotorFisico::aplicarOndaExpansiva(Personaje *p, double impulsoY) const {
  if (!p || !p->estaActiva())
    return;

  p->recibirDano(1);

  // Impulso vertical negativo (hacia arriba) y desactivar enSuelo
  p->setVel(p->getVelX(), impulsoY);
  p->setEnSuelo(false);
}

void MotorFisico::reflejarProyectil(Obstaculo *obs, double k) const {
  if (!obs || !obs->estaActiva() || obs->estaReflejado())
    return;

  // Reflexión en trayectoria contraria con factor de rebote k (v' = -k * v)
  obs->setVel(-k * obs->getVelX(), -k * obs->getVelY());
  obs->setReflejado(true);
}

void MotorFisico::calcularPersecucion(ProyectilDirigido *proj,
                                      const Heroe *objetivo, double dt,
                                      double factorGiro) const {
  if (!proj || !proj->estaActiva() || !objetivo)
    return;

  // Vector hacia el centro del objetivo
  double dx = (objetivo->getPosX() + objetivo->getAncho() * 0.5) -
              (proj->getPosX() + proj->getAncho() * 0.5);
  double dy = (objetivo->getPosY() + objetivo->getAlto() * 0.5) -
              (proj->getPosY() + proj->getAlto() * 0.5);
  double dist = sqrt(dx * dx + dy * dy);

  if (dist > 1e-5) {
    double ux = dx / dist;
    double uy = dy / dist;

    // Mantener la rapidez actual del proyectil e interpolar dirección
    // suavemente
    double rapidez = sqrt(proj->getVelX() * proj->getVelX() +
                          proj->getVelY() * proj->getVelY());
    if (rapidez < 1.0)
      rapidez = 240.0;

    double vxDeseada = ux * rapidez;
    double vyDeseada = uy * rapidez;

    double alpha = factorGiro * dt;
    if (alpha > 1.0)
      alpha = 1.0;

    double nuevaVx = proj->getVelX() + (vxDeseada - proj->getVelX()) * alpha;
    double nuevaVy = proj->getVelY() + (vyDeseada - proj->getVelY()) * alpha;
    proj->setVel(nuevaVx, nuevaVy);
  }

  aplicarCinematica(proj, dt);
}

bool MotorFisico::verificarColisionAABB(const Entidad *a, const Entidad *b,
                                        double margenAX, double margenATop,
                                        double margenBX,
                                        double margenBTop) const {
  if (!a || !b || !a->estaActiva() || !b->estaActiva())
    return false;

  double ax = a->getPosX() + margenAX;
  double aw = a->getAncho() - 2.0 * margenAX;
  double ay = a->getPosY() + margenATop;
  double ah = a->getAlto() - margenATop;

  double bx = b->getPosX() + margenBX;
  double bw = b->getAncho() - 2.0 * margenBX;
  double by = b->getPosY() + margenBTop;
  double bh = b->getAlto() - margenBTop;

  bool solapaX = ax < bx + bw && ax + aw > bx;
  bool solapaY = ay < by + bh && ay + ah > by;

  return solapaX && solapaY;
}

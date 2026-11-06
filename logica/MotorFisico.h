#ifndef MOTORFISICO_H
#define MOTORFISICO_H

#include "Entidad.h"
#include "Heroe.h"
#include "Obstaculo.h"
#include "Personaje.h"
#include <vector>

using namespace std;

class MotorFisico {
private:
  double gravedad;
  double nivelSueloY;

public:
  MotorFisico(double grav = 1100.0, double sueloY = 395.0);

  // 1. Cinemática Lineal (MRU / integración de posición)
  void aplicarCinematica(Entidad *ent, double dt) const;

  // 2. Gravedad y Salto para Personajes (con soporte de caída lenta por
  // paracaídas)
  void aplicarGravedad(Personaje *p, double dt, bool conSueloBase = true) const;

  // 2b. Aterrizaje y permanencia sobre plataformas (superficies elevadas)
  void resolverPlataformas(Personaje *p, const vector<Obstaculo *> &obstaculos,
                           double prevPiesY) const;

  // 3. Tiro Parabólico para obstáculos/floreros en arco
  void calcularTiroParabolico(Obstaculo *obs, double dt) const;

  // 4. Onda Expansiva: daño directo (1 vida) + impulso vertical
  void aplicarOndaExpansiva(Personaje *p, double impulsoY = -420.0) const;

  // 5. Persecución Dirigida con Giro Suave
  void calcularPersecucion(ProyectilDirigido *proj, const Heroe *objetivo,
                           double dt, double factorGiro = 4.0) const;

  // 6. Detección de Colisiones Rectangulares (AABB) con margen opcional para
  // reducir hitbox
  bool verificarColisionAABB(const Entidad *a, const Entidad *b,
                             double margenAX = 0.0, double margenATop = 0.0,
                             double margenBX = 0.0,
                             double margenBTop = 0.0) const;

    // 7. Reflexión / Rebote Elástico de Proyectiles (invierte el vector velocidad v' = -k * v)
    void reflejarProyectil(Obstaculo* obs, double k = 1.0) const;

  double getNivelSueloY() const { return nivelSueloY; }
};

#endif // MOTORFISICO_H

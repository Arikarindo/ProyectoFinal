#ifndef OBSTACULO_H
#define OBSTACULO_H

#include "Entidad.h"

class Obstaculo : public Entidad {
public:
  enum Tipo : unsigned char {
    ESTATICO = 0,
    BALIN = 1,
    ENEMIGO = 2,
    PUERTA_TIENDA = 3,
    BOMBA_FLORERO = 4,
    PLATAFORMA = 5,
    CASTILLO = 6,
    BALIN_PARABOLICO = 7,
    PROYECTIL_DIRIGIDO = 8
  };

protected:
  int dano;
  Tipo tipo;
  bool destructible;
  unsigned char estadoRebote; // 0 = normal, 1 = golpazo (recto), 2 = escudo (con gravedad)
  int variante;

public:
  Obstaculo(double x, double y, double vx, double vy, int d, int w = 32,
            int h = 32, bool dest = true, Tipo t = ESTATICO, int var = 0);
  virtual ~Obstaculo() override = default;

  void actualizar(double dt) override;
  void reiniciarBalin(double x, double y, double vx, double vy, Tipo t = BALIN);

  int getDano() const { return dano; }
  bool esDestructible() const { return destructible; }
  bool estaReflejado() const { return estadoRebote != 0; }
  bool esReboteConGravedad() const { return estadoRebote == 2; }
  void setReflejado(bool r) { estadoRebote = r ? 1 : 0; }
  void setReboteEscudo() { estadoRebote = 2; }
  Tipo getTipo() const { return tipo; }
  void setTipo(Tipo t) { tipo = t; }
  int getVariante() const { return variante; }
  void setTam(int w, int h) { ancho = w; alto = h; }
  double getMargenTop() const {
    if (tipo == ESTATICO) return 8.0;
    if (tipo == CASTILLO) {
      static const double FRACCIONES[4] = {0.09, 0.08, 0.09, 0.09};
      return alto * FRACCIONES[(variante >= 0 && variante < 4) ? variante : 0];
    }
    return 0.0;
  }
};

class ProyectilDirigido : public Obstaculo {
public:
  ProyectilDirigido(double x, double y, double vx, double vy, int d);
  void reiniciar(double x, double y, double vx, double vy);
  void actualizar(double dt) override;
};

class BombaFlorero : public Obstaculo {
private:
  float tiempoMecha;
  float tiempoExplosion;
  bool explotada;

public:
  BombaFlorero(double x, double y, double vx, double vy, int d,
               double mecha = 1.8);
  void reiniciar(double x, double y, double vx, double vy, double mecha = 1.8);
  void actualizar(double dt) override;

  bool estaExplotada() const { return explotada; }
  bool explosionTerminada() const {
    return explotada && tiempoExplosion <= 0.0;
  }
  void explotar();
};

#endif // OBSTACULO_H

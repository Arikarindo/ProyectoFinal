#ifndef HEROE_H
#define HEROE_H

#include "Personaje.h"

class Heroe : public Personaje {
private:
  enum banderaEstado : unsigned short {
    bandera_ESPADA_FUEGO = 1u << 0,
    bandera_BUFF_FUEGO = 1u << 1,
    bandera_ESCUDO_JAKE = 1u << 2,
    bandera_AGACHADO = 1u << 3,
    bandera_GOLPEO_ESPADA = 1u << 4,
    bandera_GOLPEO_BUFF = 1u << 5,
    bandera_PARACAIDAS_DESBL = 1u << 6,
    bandera_PARACAIDAS_ACTIVO = 1u << 7,
    bandera_TECLA_SALTO = 1u << 8
  };

  float tiempoEspada;
  float tiempoBuffFuego;
  float tiempoEscudoJake;
  float tiempoHerido;
  int usosEscudoJake; // +2 en Nivel 1, +1 en Nivel 2
  int poderesRecolectados;
  unsigned short estadobanderas;

  bool tienebandera(banderaEstado f) const { return (estadobanderas & f) != 0; }
  void setbandera(banderaEstado f, bool activo) {
    if (activo) {
      estadobanderas |= f;
    } else {
      estadobanderas &= static_cast<unsigned short>(~f);
    }
  }

public:
  Heroe(double x, double y);

  void mover(int dir); // -1 izquierda, 0 quieto, 1 derecha
  void saltar();
  void setTeclaSaltoPresionada(bool presionada) {
    setbandera(bandera_TECLA_SALTO, presionada);
  }
  void setParacaidasDesbloqueado(bool desbloqueado) {
    setbandera(bandera_PARACAIDAS_DESBL, desbloqueado);
  }
  void agacharse(bool estado);
  void activarEspadaFuego(double duracion = 0.65);
  bool activarBuffFuego(double duracion = 5.0);
  bool activarEscudoJake(double duracion = 2.5);
  void recibirEmpuje(double vx, double vy, double duracionHerido = 0.45);
  void reiniciar(double x, double y);
  void agregarPoder() { poderesRecolectados++; }
  void agregarEscudoJake(int usos = 2) { usosEscudoJake += usos; }
  bool consumirGolpeEspadaAJefe();
  bool consumirGolpeBuffAJefe();

  void recibirDano(int d) override;
  void actualizar(double dt) override;

  bool estaAgachado() const { return tienebandera(bandera_AGACHADO); }
  bool tieneEspadaFuego() const { return tienebandera(bandera_ESPADA_FUEGO); }
  bool golpeEspadaEfectivo() const;
  bool tieneBuffFuego() const { return tienebandera(bandera_BUFF_FUEGO); }
  bool tieneEscudoJake() const { return tienebandera(bandera_ESCUDO_JAKE); }
  int getUsosEscudoJake() const { return usosEscudoJake; }
  bool estaHerido() const { return tiempoHerido > 0.0; }
  bool tieneParacaidas() const {
    return tienebandera(bandera_PARACAIDAS_ACTIVO);
  }
  int getPoderesRecolectados() const { return poderesRecolectados; }
};

#endif // HEROE_H

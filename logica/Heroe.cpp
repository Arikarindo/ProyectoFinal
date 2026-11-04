#include "Heroe.h"

Heroe::Heroe(double x, double y)
    : Personaje(x, y, 4), tiempoEspada(0.0f), tiempoBuffFuego(0.0f),
      tiempoEscudoJake(0.0f), tiempoHerido(0.0f), usosEscudoJake(0),
      poderesRecolectados(0), estadobanderas(0) {
  claseEntidad = CLASE_HEROE;
}

void Heroe::mover(int dir) {
  if (tiempoHerido > 0.0f)
    return;

  const double VELOCIDAD_HORIZONTAL = 160.0;
  if (tienebandera(bandera_AGACHADO)) {
    velX = 0.0;
    return;
  }
  velX = dir * VELOCIDAD_HORIZONTAL;
}

void Heroe::saltar() {
  if (tiempoHerido > 0.0f)
    return;

  if (enSuelo && !tienebandera(bandera_AGACHADO)) {
    velY = -480.0;
    enSuelo = false;
  }
}

void Heroe::agacharse(bool estado) {
  setbandera(bandera_AGACHADO, estado);
  if (estado) {
    velX = 0.0;
  }
}

void Heroe::activarEspadaFuego(double duracion) {
  // No reiniciar ni interrumpir el Escudo de Jake ni una animación de espada activa
  if (tienebandera(bandera_ESPADA_FUEGO) || tienebandera(bandera_ESCUDO_JAKE))
    return;
  setbandera(bandera_GOLPEO_ESPADA, false);
  setbandera(bandera_ESPADA_FUEGO, true);
  tiempoEspada = static_cast<float>(duracion > 0.0 ? duracion : 0.65);
}

bool Heroe::golpeEspadaEfectivo() const {
  // Efectivo de inmediato al iniciar el golpe y durante toda la animación,
  // sin permitir nuevos golpes hasta que termine la animación actual.
  return tienebandera(bandera_ESPADA_FUEGO);
}

bool Heroe::activarBuffFuego(double duracion) {
  if (poderesRecolectados > 0 && !tienebandera(bandera_BUFF_FUEGO) &&
      !tienebandera(bandera_ESCUDO_JAKE)) {
    poderesRecolectados--;
    setbandera(bandera_BUFF_FUEGO, true);
    tiempoBuffFuego = static_cast<float>(duracion);
    setbandera(bandera_GOLPEO_BUFF, false);
    return true;
  }
  return false;
}

bool Heroe::consumirGolpeEspadaAJefe() {
  if (golpeEspadaEfectivo() && !tienebandera(bandera_GOLPEO_ESPADA)) {
    setbandera(bandera_GOLPEO_ESPADA, true);
    return true;
  }
  return false;
}

bool Heroe::consumirGolpeBuffAJefe() {
  if (tienebandera(bandera_BUFF_FUEGO) && !tienebandera(bandera_GOLPEO_BUFF)) {
    setbandera(bandera_GOLPEO_BUFF, true);
    return true;
  }
  return false;
}

bool Heroe::activarEscudoJake(double duracion) {
  if (usosEscudoJake > 0 && !tienebandera(bandera_ESCUDO_JAKE)) {
    usosEscudoJake--;
    setbandera(bandera_BUFF_FUEGO, false);
    setbandera(bandera_ESPADA_FUEGO, false);
    setbandera(bandera_PARACAIDAS_ACTIVO, false);
    tiempoBuffFuego = 0.0f;
    tiempoEspada = 0.0f;
    setbandera(bandera_ESCUDO_JAKE, true);
    tiempoEscudoJake = static_cast<float>(duracion);
    return true;
  }
  return false;
}

void Heroe::recibirEmpuje(double vx, double vy, double duracionHerido) {
  velX = vx;
  velY = vy;
  enSuelo = false;
  setbandera(bandera_AGACHADO, false);
  tiempoHerido = static_cast<float>(duracionHerido);
}

void Heroe::reiniciar(double x, double y) {
  posX = x;
  posY = y;
  velX = 0.0;
  velY = 0.0;
  vidaActual = vidaMaxima;
  activa = true;
  enSuelo = true;
  tiempoEspada = 0.0f;
  tiempoBuffFuego = 0.0f;
  tiempoEscudoJake = 0.0f;
  usosEscudoJake = 0;
  tiempoHerido = 0.0f;
  poderesRecolectados = 0;
  estadobanderas &= bandera_PARACAIDAS_DESBL; // Limpia todas las banderas de combate/estado en 1 operación
}

void Heroe::recibirDano(int d) { Personaje::recibirDano(d); }

void Heroe::actualizar(double dt) {
  float fdt = static_cast<float>(dt);
  if (tiempoEscudoJake > 0.0f) {
    tiempoEscudoJake -= fdt;
    if (tiempoEscudoJake <= 0.0f) {
      tiempoEscudoJake = 0.0f;
      setbandera(bandera_ESCUDO_JAKE, false);
    }
  }

  if (tiempoBuffFuego > 0.0f) {
    tiempoBuffFuego -= fdt;
    if (tiempoBuffFuego <= 0.0f) {
      tiempoBuffFuego = 0.0f;
      setbandera(bandera_BUFF_FUEGO, false);
    }
  }

  if (tiempoEspada > 0.0f) {
    tiempoEspada -= fdt;
    if (tiempoEspada <= 0.0f) {
      tiempoEspada = 0.0f;
      setbandera(bandera_ESPADA_FUEGO, false);
    }
  }

  if (tiempoHerido > 0.0f) {
    tiempoHerido -= fdt;
    if (tiempoHerido <= 0.0f) {
      tiempoHerido = 0.0f;
      velX = 0.0; // Detener el empuje al terminar el estado herido
    }
  }

  // Activar paracaídas de Jake si está desbloqueado (Nivel 2), está cayendo en
  // el aire y mantiene W/Espacio
  const unsigned short mascaraBloqueoParacaidas =
      bandera_AGACHADO | bandera_BUFF_FUEGO | bandera_ESCUDO_JAKE | bandera_ESPADA_FUEGO;
  bool puedeParacaidas = tienebandera(bandera_PARACAIDAS_DESBL) &&
                         tienebandera(bandera_TECLA_SALTO) && !enSuelo &&
                         velY > 0.0 && tiempoHerido <= 0.0f &&
                         (estadobanderas & mascaraBloqueoParacaidas) == 0;
  setbandera(bandera_PARACAIDAS_ACTIVO, puedeParacaidas);

  // La cinemática (pos += vel * dt) y la gravedad las aplica MotorFisico.
  // Aquí solo validamos límites horizontales del nivel:
  if (posX < 0.0)
    posX = 0.0;
  if (posX > 10000.0 - ancho)
    posX = 10000.0 - ancho;
}

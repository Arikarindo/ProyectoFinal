#include "Obstaculo.h"
#include <cmath>

Obstaculo::Obstaculo(double x, double y, double vx, double vy, int d,
                     int w, int h, bool dest, Tipo t, int var)
    : Entidad(x, y, w, h), dano(d), tipo(t), destructible(dest), estadoRebote(0), variante(var) {
    velX = vx;
    velY = vy;
}

void Obstaculo::actualizar(double dt) {
    (void)dt;
    // La cinemática la resuelve MotorFisico::aplicarCinematica
}

void Obstaculo::reiniciarBalin(double x, double y, double vx, double vy, Tipo t) {
    posX = x;
    posY = y;
    velX = vx;
    velY = vy;
    ancho = 28;
    alto = 28;
    dano = 1;
    tipo = t;
    destructible = true;
    estadoRebote = 0;
    activa = true;
}

ProyectilDirigido::ProyectilDirigido(double x, double y, double vx, double vy, int d)
    : Obstaculo(x, y, vx, vy, d, 80, 42, true, PROYECTIL_DIRIGIDO) {}

void ProyectilDirigido::reiniciar(double x, double y, double vx, double vy) {
    posX = x;
    posY = y;
    velX = vx;
    velY = vy;
    ancho = 80;
    alto = 42;
    tipo = PROYECTIL_DIRIGIDO;
    estadoRebote = 0;
    activa = true;
}

void ProyectilDirigido::actualizar(double dt) {
    (void)dt;
    // La persecución suave la resuelve MotorFisico::calcularPersecucion
}

BombaFlorero::BombaFlorero(double x, double y, double vx, double vy, int d, double mecha)
    : Obstaculo(x, y, vx, vy, d, 36, 36, true, BOMBA_FLORERO),
      tiempoMecha(static_cast<float>(mecha)),
      tiempoExplosion(0.35f),
      explotada(false) {}

void BombaFlorero::reiniciar(double x, double y, double vx, double vy, double mecha) {
    posX = x;
    posY = y;
    velX = vx;
    velY = vy;
    ancho = 36;
    alto = 36;
    explotada = false;
    tiempoMecha = static_cast<float>(mecha);
    tiempoExplosion = 0.35f;
    activa = true;
}

void BombaFlorero::explotar() {
    if (explotada) return;
    explotada = true;
    velX = 0.0;
    velY = 0.0;

    // Expande el área en un 70% adicional respecto al tamaño del mismo elemento
    int nuevoAncho = static_cast<int>(round(ancho * 1.70));
    int nuevoAlto = static_cast<int>(round(alto * 1.70));
    posX -= (nuevoAncho - ancho) * 0.5;
    posY -= (nuevoAlto - alto) * 0.5;
    ancho = nuevoAncho;
    alto = nuevoAlto;
}

void BombaFlorero::actualizar(double dt) {
    if (!explotada) {
        // Cuando ya aterrizó en el suelo (vel == 0), corre la mecha hasta explotar
        if (velX == 0.0 && velY == 0.0) {
            tiempoMecha -= dt;
            if (tiempoMecha <= 0.0) {
                explotar();
            }
        }
    } else {
        tiempoExplosion -= dt;
        if (tiempoExplosion <= 0.0) {
            tiempoExplosion = 0.0;
            activa = false;
        }
    }
}


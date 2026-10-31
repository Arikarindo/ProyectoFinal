#ifndef PERSONAJE_H
#define PERSONAJE_H

#include "Entidad.h"

class Personaje : public Entidad {
protected:
    int vidaActual;
    int vidaMaxima;
    bool enSuelo;

public:
    Personaje(double x, double y, int vidaMax, int w = 60, int h = 80)
        : Entidad(x, y, w, h),
          vidaActual(vidaMax),
          vidaMaxima(vidaMax),
          enSuelo(true) {}

    virtual ~Personaje() override = default;

    virtual void recibirDano(int d) {
        vidaActual -= d;
        if (vidaActual <= 0) {
            vidaActual = 0;
            activa = false;
        }
    }

    void curarVida(int cantidad) {
        vidaActual += cantidad;
        if (vidaActual > vidaMaxima + 4) {
            vidaActual = vidaMaxima + 4;
        }
    }

    int getVidaActual() const { return vidaActual; }
    int getVidaMaxima() const { return vidaMaxima; }
    bool isEnSuelo() const { return enSuelo; }
    void setEnSuelo(bool val) { enSuelo = val; }
};

#endif // PERSONAJE_H

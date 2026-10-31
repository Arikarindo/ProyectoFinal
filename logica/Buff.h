#ifndef BUFF_H
#define BUFF_H

#include "Entidad.h"
#include "Heroe.h"

class Buff : public Entidad {
private:
    int tipo; // 0 = Poder Finn, 1 = Poder Jake, 2 = Vida (+1)

public:
    Buff(double x, double y, int t = 0)
        : Entidad(x, y, 24, 24, CLASE_BUFF), tipo(t) {}

    void actualizar(double dt) override {
        (void)dt;
    }

    void aplicarA(Heroe* h, int usosEscudo = 2) {
        if (h) {
            if (tipo == 0) {
                h->agregarPoder();              // Buff de Finn (Fuego)
            } else if (tipo == 1) {
                h->agregarEscudoJake(usosEscudo); // Buff de Jake (2 en Nivel 1, 1 en Nivel 2)
            } else if (tipo == 2) {
                h->curarVida(1);                // Vida (+1 hasta vidaMaxima)
            }
        }
        setActiva(false);
    }

    int getTipo() const { return tipo; }
};

#endif // BUFF_H

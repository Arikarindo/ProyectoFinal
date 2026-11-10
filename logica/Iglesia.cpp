#include "Iglesia.h"

Iglesia::Iglesia(double xRetorno, double sueloY, double duracionMax, bool modoDificil)
    : posXRetornoCalle(xRetorno),
      tiempoPermanencia(duracionMax),
      anchoEscenario(1800.0) {
    // Nivel de los pies: sueloY + 80; en Difícil se reducen a la mitad (1 de c/u)
    poderes.reserve(modoDificil ? 3 : 6);
    double piesY = sueloY + 80.0;
    poderes.push_back(new Buff(350.0,  piesY - 36.0, 0)); // Finn
    poderes.push_back(new Buff(520.0,  piesY - 36.0, 2)); // Vida +1
    poderes.push_back(new Buff(680.0,  piesY - 95.0, 1)); // Jake (saltando)
    if (!modoDificil) {
        poderes.push_back(new Buff(1020.0, piesY - 36.0, 0)); // Finn
        poderes.push_back(new Buff(1190.0, piesY - 36.0, 2)); // Vida +1
        poderes.push_back(new Buff(1360.0, piesY - 95.0, 1)); // Jake (saltando)
    }
}

Iglesia::~Iglesia() {
    for (Buff* b : poderes) {
        delete b;
    }
    poderes.clear();
}

void Iglesia::actualizar(double dt) {
    if (tiempoPermanencia > 0.0) {
        tiempoPermanencia -= dt;
        if (tiempoPermanencia < 0.0) {
            tiempoPermanencia = 0.0;
        }
    }
}

bool Iglesia::debeSalir(double heroX) const {
    // Sale al llegar a la puerta derecha de la iglesia o al acabarse el tiempo interior
    return (heroX >= 1660.0) || (tiempoPermanencia <= 0.0);
}

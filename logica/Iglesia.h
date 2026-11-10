#ifndef IGLESIA_H
#define IGLESIA_H

#include <vector>
#include "Buff.h"

using namespace std;

class Iglesia {
private:
    double posXRetornoCalle;
    float tiempoPermanencia;
    double anchoEscenario;
    vector<Buff*> poderes;

public:
    Iglesia(double xRetorno, double sueloY, double duracionMax = 12.0, bool modoDificil = false);
    ~Iglesia();

    void actualizar(double dt);
    bool debeSalir(double heroX) const;

    double getPosXRetornoCalle() const { return posXRetornoCalle; }
    double getTiempoPermanencia() const { return tiempoPermanencia; }
    double getAnchoEscenario() const { return anchoEscenario; }
    const vector<Buff*>& getPoderes() const { return poderes; }
    vector<Buff*>& getPoderesMut() { return poderes; }
};

#endif // IGLESIA_H

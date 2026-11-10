#ifndef JEFES_H
#define JEFES_H

#include <vector>
#include "Villano.h"
#include "Heroe.h"

using namespace std;

struct AtaqueFlorero {
    double x;
    double y;
    double vx;
    double vy;
};

class Llorente : public Villano {
private:
    vector<AtaqueFlorero> ataquesPendientes;
    double objetivoX;
    int florerosCargados;
    int contadorLanzamientos;
    float tiempoAccion;
    float cooldownAtaque;
    float tiempoVulnerable;
    bool modoDificil;

public:
    Llorente(double x, double y, bool dificil = false);

    void percibir(Heroe* h) override;
    void actuar(double dt) override;
    void aprender(int ev) override;
    void actualizar(double dt) override;

    void lanzarFlorero();
    void lanzarLluviaDelCielo();
    const vector<AtaqueFlorero>& getAtaquesPendientes() const { return ataquesPendientes; }
    void limpiarAtaquesPendientes() { ataquesPendientes.clear(); }
};

class ReyDeEspana : public Villano {
private:
    enum BanderaRey : unsigned char {
        BANDERA_EN_TRONO             = 1u << 0,
        BANDERA_SALTO_PENDIENTE_ONDA = 1u << 1,
        BANDERA_ONDA_GENERADA        = 1u << 2,
        BANDERA_OBJETIVO_CON_ESCUDO  = 1u << 3
    };

    double objetivoX;
    double objetivoY;
    vector<AtaqueFlorero> disparosPendientes;
    int contadorDisparos; // 1..5
    float tiempoAccion;
    float cooldownDisparo;
    float tiempoRecargaTrono;
    float cooldownSaltoProximidad;
    unsigned char estadoBanderas;

    bool tieneBandera(BanderaRey b) const { return (estadoBanderas & b) != 0; }
    void setBandera(BanderaRey b, bool activo) {
        if (activo) {
            estadoBanderas |= b;
        } else {
            estadoBanderas &= static_cast<unsigned char>(~b);
        }
    }

public:
    ReyDeEspana(double x, double y);

    void percibir(Heroe* h) override;
    void actuar(double dt) override;
    void aprender(int ev) override;
    void actualizar(double dt) override;

    void ejecutarSaltoExpansivo();
    const vector<AtaqueFlorero>& getDisparosPendientes() const { return disparosPendientes; }
    void limpiarDisparosPendientes() { disparosPendientes.clear(); }
    bool consumirOndaExpansiva();
    bool estaLanzando() const {
        return cooldownDisparo > 0.85f && contadorDisparos > 0 && !vulnerable &&
               !tieneBandera(BANDERA_SALTO_PENDIENTE_ONDA);
    }
};

#endif // JEFES_H

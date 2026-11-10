#ifndef VILLANO_H
#define VILLANO_H

#include "Personaje.h"

class Heroe;

class Villano : public Personaje {
protected:
    enum CondicionIA {
        COND_LEJOS    = 0,
        COND_CERCA    = 1,
        COND_ESCUDO   = 2,
        COND_GOLPEADO = 3
    };

    enum AccionIA {
        ACC_ATACAR     = 0,
        ACC_ESPECIAL   = 1,
        ACC_RETROCEDER = 2,
        ACC_ACERCARSE  = 3
    };

    // Celda de 16 bits empaquetada con bitmasking:
    // Bits 0..3 : Peso de decisión (1..15)
    // Bit  4    : BIT_HABILITADA (1 = acción permitida)
    // Bit  5    : BIT_ULTIMA_USADA (1 = última acción elegida en esta condición)
    // Bits 6..9 : Contador de éxitos acumulados (0..15)
    static constexpr unsigned short MASK_PESO        = 0x000Fu;
    static constexpr unsigned short BIT_HABILITADA   = 1u << 4;
    static constexpr unsigned short BIT_ULTIMA_USADA = 1u << 5;
    static constexpr unsigned short MASK_EXITO       = 0x03C0u;
    static constexpr unsigned short SHIFT_EXITO      = 6;

    unsigned short matrizAdyacencia[4][4];
    bool vulnerable;
    unsigned char ultimaAccionMask; // 4 condiciones x 2 bits (índice 0..3 de última acción)
    unsigned char ultimaValidaMask; // Bits 0..3: 1 si la condición ya tiene acción registrada
    unsigned char condicionActual;

    void limpiarMatriz() {
        for (int c = 0; c < 4; ++c) {
            for (int a = 0; a < 4; ++a) {
                matrizAdyacencia[c][a] = 0;
            }
        }
        ultimaAccionMask = 0;
        ultimaValidaMask = 0;
    }

    void configurarCelda(int c, int a, int peso, bool habilitada = true) {
        if (c < 0 || c >= 4 || a < 0 || a >= 4) return;
        int p = (peso < 1) ? 1 : (peso > 15 ? 15 : peso);
        unsigned short celda = static_cast<unsigned short>(p) & MASK_PESO;
        if (habilitada) {
            celda |= BIT_HABILITADA;
        }
        matrizAdyacencia[c][a] = celda;
    }

    int getPesoCelda(int c, int a) const {
        if (c < 0 || c >= 4 || a < 0 || a >= 4) return 0;
        return static_cast<int>(matrizAdyacencia[c][a] & MASK_PESO);
    }

    int getExitosCelda(int c, int a) const {
        if (c < 0 || c >= 4 || a < 0 || a >= 4) return 0;
        return static_cast<int>((matrizAdyacencia[c][a] & MASK_EXITO) >> SHIFT_EXITO);
    }

    void ajustarPesoCelda(int c, int a, int delta) {
        if (c < 0 || c >= 4 || a < 0 || a >= 4) return;
        int p = getPesoCelda(c, a) + delta;
        if (p < 1) p = 1;
        if (p > 15) p = 15;
        matrizAdyacencia[c][a] = static_cast<unsigned short>(
            (matrizAdyacencia[c][a] & ~MASK_PESO) | (static_cast<unsigned short>(p) & MASK_PESO));
    }

    void marcarUltimaAccion(int c, int a) {
        if (c < 0 || c >= 4 || a < 0 || a >= 4) return;
        const unsigned char bitCond = static_cast<unsigned char>(1u << c);
        const int shift = c * 2;
        const bool yaValida = (ultimaValidaMask & bitCond) != 0;
        const int previa = (ultimaAccionMask >> shift) & 0x03;

        if (yaValida && previa == a) return;
        if (yaValida) {
            matrizAdyacencia[c][previa] &= static_cast<unsigned short>(~BIT_ULTIMA_USADA);
        }
        matrizAdyacencia[c][a] |= BIT_ULTIMA_USADA;
        ultimaAccionMask = static_cast<unsigned char>(
            (ultimaAccionMask & ~(0x03u << shift)) | ((static_cast<unsigned char>(a) & 0x03u) << shift));
        ultimaValidaMask |= bitCond;
    }

    void registrarResultadoUltima(int c, bool exito) {
        if (c < 0 || c >= 4) return;
        if ((ultimaValidaMask & (1u << c)) == 0) return;

        const int col = (ultimaAccionMask >> (c * 2)) & 0x03;
        if (exito) {
            ajustarPesoCelda(c, col, 2);
            int ex = static_cast<int>((matrizAdyacencia[c][col] & MASK_EXITO) >> SHIFT_EXITO);
            if (ex < 15) {
                ex++;
                matrizAdyacencia[c][col] = static_cast<unsigned short>(
                    (matrizAdyacencia[c][col] & ~MASK_EXITO) |
                    ((static_cast<unsigned short>(ex) << SHIFT_EXITO) & MASK_EXITO));
            }
        } else {
            ajustarPesoCelda(c, col, -1);
        }
    }

    int elegirMejorAccion(int c) const {
        if (c < 0 || c >= 4) return ACC_ATACAR;
        int mejorAccion = ACC_ATACAR;
        int mejorPuntuacion = -1;
        for (int col = 0; col < 4; ++col) {
            unsigned short celda = matrizAdyacencia[c][col];
            if ((celda & BIT_HABILITADA) == 0) continue;
            int puntuacion = static_cast<int>(celda & MASK_PESO) +
                             static_cast<int>((celda & MASK_EXITO) >> SHIFT_EXITO);
            if (puntuacion > mejorPuntuacion) {
                mejorPuntuacion = puntuacion;
                mejorAccion = col;
            }
        }
        return mejorAccion;
    }

public:
    Villano(double x, double y, int vidaMax, int w = 70, int h = 90)
        : Personaje(x, y, vidaMax, w, h),
          vulnerable(false),
          ultimaAccionMask(0),
          ultimaValidaMask(0),
          condicionActual(COND_LEJOS) {
        limpiarMatriz();
    }

    virtual ~Villano() override = default;

    virtual void percibir(Heroe* h) = 0;
    virtual void actuar(double dt) = 0;
    virtual void aprender(int ev) = 0;

    bool esVulnerable() const { return vulnerable; }
    void setVulnerable(bool v) { vulnerable = v; }
};

#endif // VILLANO_H

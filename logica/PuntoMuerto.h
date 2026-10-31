#ifndef PUNTOMUERTO_H
#define PUNTOMUERTO_H
using namespace std;
#include <vector>

class PuntoMuerto {
private:
  enum BanderaPuntoMuerto : unsigned char {
    BANDERA_ABIERTA = 1u << 0,
    BANDERA_EXPIRADA = 1u << 1,
    BANDERA_QTE_ACTIVO = 1u << 2
  };

  double posX;
  vector<int> comboRequerido;
  size_t indiceActual;
  float tiempoRestanteQTE;
  unsigned char estadoBanderas;

  bool tieneBandera(BanderaPuntoMuerto b) const {
    return (estadoBanderas & b) != 0;
  }
  void setBandera(BanderaPuntoMuerto b, bool activo) {
    if (activo) {
      estadoBanderas |= b;
    } else {
      estadoBanderas &= static_cast<unsigned char>(~b);
    }
  }

public:
  PuntoMuerto(double x, const std::vector<int> &combo,
              double tiempoLimite = 4.0)
      : posX(x), comboRequerido(combo), indiceActual(0),
        tiempoRestanteQTE(static_cast<float>(tiempoLimite)), estadoBanderas(0) {
  }

  void iniciarQTE() {
    if (estadoBanderas == 0) {
      setBandera(BANDERA_QTE_ACTIVO, true);
    }
  }

  void setTiempoLimiteQTE(double t) {
    if (estadoBanderas == 0) {
      tiempoRestanteQTE = static_cast<float>(t);
    }
  }

  void actualizarQTE(double dt) {
    if (!tieneBandera(BANDERA_QTE_ACTIVO) || tieneBandera(BANDERA_ABIERTA) ||
        tieneBandera(BANDERA_EXPIRADA))
      return;
    tiempoRestanteQTE -= static_cast<float>(dt);
    if (tiempoRestanteQTE <= 0.0f) {
      tiempoRestanteQTE = 0.0f;
      setBandera(BANDERA_QTE_ACTIVO, false);
      setBandera(BANDERA_EXPIRADA,
                 true); // Se agotó el tiempo: ya no se puede entrar
    }
  }

  // Retorna true si completó toda la secuencia
  bool procesarTecla(int teclaQt) {
    if (!tieneBandera(BANDERA_QTE_ACTIVO) || tieneBandera(BANDERA_ABIERTA) ||
        tieneBandera(BANDERA_EXPIRADA))
      return false;
    if (indiceActual < comboRequerido.size() &&
        comboRequerido[indiceActual] == teclaQt) {
      indiceActual++;
      if (indiceActual >= comboRequerido.size()) {
        abrirIglesia();
        return true;
      }
    } else {
      // Si falla la tecla, reinicia el progreso del combo (el tiempo sigue
      // corriendo)
      indiceActual = 0;
    }
    return false;
  }

  void abrirIglesia() {
    setBandera(BANDERA_ABIERTA, true);
    setBandera(BANDERA_QTE_ACTIVO, false);
  }

  int letraActual() const {
    if (indiceActual < comboRequerido.size()) {
      return comboRequerido[indiceActual];
    }
    return 0;
  }

  int indiceSpriteActual() const {
    switch (letraActual()) {
    case 'G':
      return 0;
    case 'H':
      return 1;
    case 'J':
      return 2;
    case 'K':
      return 3;
    default:
      return -1;
    }
  }

  double getPosX() const { return posX; }
  size_t getIndiceActual() const { return indiceActual; }
  bool estaAbierta() const { return tieneBandera(BANDERA_ABIERTA); }
  bool estaExpirada() const { return tieneBandera(BANDERA_EXPIRADA); }
  bool estaQTEActivo() const { return tieneBandera(BANDERA_QTE_ACTIVO); }
  double getTiempoRestanteQTE() const { return tiempoRestanteQTE; }
};

#endif // PUNTOMUERTO_H

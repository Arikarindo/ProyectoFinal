#ifndef ESCENARIO_H
#define ESCENARIO_H

#include "Heroe.h"
#include "Iglesia.h"
#include "Jefes.h"
#include "MotorFisico.h"
#include "Obstaculo.h"
#include "PuntoMuerto.h"
#include "Villano.h"
#include <QObject>
#include <QString>
#include <random>
#include <vector>

using namespace std;

class Escenario : public QObject {
  Q_OBJECT

public:
  enum Dificultad : unsigned char { FACIL = 0, DIFICIL = 1 };

private:
  static constexpr double ANCHO_FONDO_CAMINATA = 1800.0;
  static constexpr double DISTANCIA_FASE_JEFE =
      ANCHO_FONDO_CAMINATA * 3.0; // 5400 px (3 recorridos)

  MotorFisico fisica;
  Heroe *heroe;
  Villano *jefeActual;
  vector<Obstaculo *> obstaculos;
  vector<PuntoMuerto *> iglesias;
  enum BanderaEscenario : unsigned short {
    BANDERA_EN_IGLESIA = 1u << 0,
    BANDERA_EN_ZONA_PUERTA = 1u << 1,
    BANDERA_EN_TIENDA_LLORENTE = 1u << 2,
    BANDERA_EN_PALACIO_REY = 1u << 3,
    BANDERA_VICTORIA_NIVEL_1 = 1u << 4,
    BANDERA_VICTORIA_NIVEL_2 = 1u << 5,
    BANDERA_MUERTE_PENDIENTE = 1u << 6,
    BANDERA_ONDA_ACTIVA = 1u << 7,
    BANDERA_ONDA_YA_GOLPEO = 1u << 8,
    BANDERA_PROTECCION_IGLESIA = 1u << 9,
    BANDERA_GOLPAZO_PENDIENTE = 1u << 10,
    BANDERA_QTE_VISIBLE = 1u << 11
  };

  Iglesia *escenarioIglesia;
  double ondaX;
  double ondaY;
  double ondaRadio;
  double posSalidaIglesiaX;

  double siguienteObstaculoX;
  double siguienteEnemigoX;
  int nivelActual;
  Dificultad dificultadActual;
  float tiempoTransicionNivel2;
  float tiempoMuerte;
  float tiempoSiguienteBalin;
  float tiempoBombaCielo;
  float tiempoBalinParabolico;
  float tiempoGolpazo;
  unsigned short estadoBanderas;
  mt19937 generadorAleatorio;

  bool tieneBandera(BanderaEscenario b) const {
    return (estadoBanderas & b) != 0;
  }
  void setBandera(BanderaEscenario b, bool activo) {
    if (activo) {
      estadoBanderas |= b;
    } else {
      estadoBanderas &= static_cast<unsigned short>(~b);
    }
  }

  void generarObstaculosPorDesplazamiento();
  void reposicionarObstaculoEstatico(Obstaculo *obs);
  void generarCastillosNivel2();
  void reposicionarCastillo(Obstaculo *castillo);
  void inicializarPoolBalines();
  void activarBalinDePool(double x, double y, double vx, double vy,
                          Obstaculo::Tipo tipo = Obstaculo::BALIN);
  void generarBalinesMoviles(double dt);
  void generarEnemigosPorDesplazamiento();
  void reposicionarEnemigo(Obstaculo *enemigo);
  void inicializarPoolBombas();
  void inicializarPoolMisiles();
  void activarBombaDePool(double x, double y, double vx, double vy,
                          double mecha);
  void activarMisilDePool(double x, double y, double vx, double vy);
  void inicializarIglesias();
  void entrarAIglesia(PuntoMuerto *punto);
  void salirDeIglesia();
  void iniciarZonaPuertaJefe();
  void entrarTiendaLlorente();
  void entrarPalacioRey();
  void activarMuerteHeroe();
  void reiniciarNivel(int nivel);
  void ejecutarOndaGolpazo();

public:
  explicit Escenario(QObject *parent = nullptr);
  ~Escenario() override;

  void iniciarNivel1();
  void iniciarNivel2();
  void setDificultad(Dificultad d);
  Dificultad getDificultad() const { return dificultadActual; }

  void actualizarMundo(double dt);
  void verificarColisiones();
  void procesarTeclaCombo(int tecla);
  void activarBuffFuegoHeroe();
  void activarEscudoJakeHeroe();
  void agregarObstaculo(Obstaculo *obs);

  Heroe *getHeroe() const { return heroe; }
  Villano *getJefeActual() const { return jefeActual; }
  const vector<Obstaculo *> &getObstaculos() const { return obstaculos; }
  const vector<PuntoMuerto *> &getIglesias() const { return iglesias; }
  bool estaEnMuerte() const { return tieneBandera(BANDERA_MUERTE_PENDIENTE); }
  bool estaEnVictoriaNivel1() const {
    return tieneBandera(BANDERA_VICTORIA_NIVEL_1);
  }
  bool estaEnVictoriaNivel2() const {
    return tieneBandera(BANDERA_VICTORIA_NIVEL_2);
  }
  double getNivelSueloY() const { return fisica.getNivelSueloY(); }

signals:
  void vidaCambiada(int vida);
  void jefeVidaCambiada(int vidaActual, int vidaMaxima);
  void poderesCambiados(int totalPoderes);
  void escudoUsosCambiados(int usosRestantes);
  void qteActualizado(int indiceLetra, double tiempoRestante, bool activo);
  void comboProgreso(int paso);
  void escenarioCambiado(bool enIglesia);
  void buffFuegoActivado(int nivel);
  void golpazoActivado(double x, double y, double radioMax);
  void balinParabolicoDisparado();
  void escudoJakeActivado();
  void heroeHerido();
  void heroeMuerto();
  void poderRecogido();
  void vidaRecogida();
  void reySalto();
  void bombaExplotada();
  void enemigoDerrotado();
  void zonaPuertaIniciada(double arenaX);
  void tiendaLlorenteIniciada();
  void palacioReyIniciado();
  void ondaExpansivaActualizada(bool activa, double x, double y, double radio);
  void nivelCompletado(int nivel);
  void nivelIniciado(int nivel);
  void entidadCreada(Entidad *ent);
  void entidadEliminada(Entidad *ent);
};

#endif // ESCENARIO_H

#ifndef VISTAJUEGO_H
#define VISTAJUEGO_H

#include "Escenario.h"
#include "GestorSonido.h"
#include "ObjetoGrafico.h"
#include <QElapsedTimer>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QGraphicsView>
#include <QKeyEvent>
#include <QLabel>
#include <QPixmap>
#include <QTimer>
#include <vector>

using namespace std;


class VistaJuego : public QGraphicsView {
  Q_OBJECT

private:
  QGraphicsScene *escena;
  QTimer *timerFPS;
  QElapsedTimer relojFotograma;
  Escenario *escenario;
  GestorSonido *gestorSonido;
  vector<QPixmap>
      texturas; // Flyweight secuencial por índice (O(1), sin nodos de árbol)
  QPixmap letrasQTE[4]; // Letras G, H, J, K precortadas y escaladas (84x84) una sola vez
  vector<ObjetoGrafico *>
      spritesActivos; // Almacenados en orden de creación en memoria contigua
  ObjetoGrafico *spriteHeroe;

  // HUD en pantalla (esquina superior izquierda + QTE con sprite de letra)
  vector<QGraphicsRectItem *> hudVidas;
  vector<QGraphicsRectItem *> hudPoderes;
  vector<QGraphicsRectItem *> hudEscudoJake;
  QGraphicsRectItem *hudBarraJefeFondo;
  QGraphicsRectItem *hudBarraJefeRelleno;
  QGraphicsRectItem *hudFondoQTE;
  QGraphicsTextItem *hudTextoQTE;
  QGraphicsPixmapItem *hudLetraQTE;
  QGraphicsPixmapItem *hudWin;
  QGraphicsEllipseItem *efectoOndaRey;
  QGraphicsEllipseItem *efectoGolpazo;
  QGraphicsRectItem *hudConsejoFondo;
  QGraphicsTextItem *hudConsejoTexto;
  QGraphicsTextItem *hudVolverMenu;
  const char *const *consejosActuales;
  QWidget *menuInicial;
  QLabel *lblMenuFacil;
  QLabel *lblMenuDificil;
  enum BanderaVista : unsigned char {
    BANDERA_TECLA_IZQ = 1u << 0,
    BANDERA_TECLA_DER = 1u << 1,
    BANDERA_EN_IGLESIA = 1u << 2,
    BANDERA_EN_ZONA_PUERTA = 1u << 3,
    BANDERA_EN_TIENDA = 1u << 4,
    BANDERA_EN_PALACIO = 1u << 5,
    BANDERA_ONDA_ACTIVA_PREVIA = 1u << 6
  };

  double arenaJefeX;
  double ultimaCamX;
  double golpazoX;
  double golpazoY;
  double golpazoRadio;
  double golpazoRadioMax;
  int ultimoIndiceLetraQTE;
  int ultimaDecimaQTE;
  int nivelActual;
  int indiceConsejo;
  int totalConsejos;
  unsigned char estadoBanderas;

  bool tieneBandera(BanderaVista b) const { return (estadoBanderas & b) != 0; }
  void setBandera(BanderaVista b, bool activo) {
    if (activo) {
      estadoBanderas |= b;
    } else {
      estadoBanderas &= static_cast<unsigned char>(~b);
    }
  }

  void cargarTexturasGlobales();
  void cargarTexturasNivel(int nivel);
  void cargarTexturasJefe(int nivel);
  void liberarTexturasCalle(int nivel);
  bool tieneTextura(int id) const;
  void inicializarHUD();
  void inicializarMenu();
  void volverAlMenu();
  void actualizarEstiloMenuDificultad();
  void actualizarPosicionHUD(double camX);
  void mostrarConsejos(const char *const *lista, int cantidad);
  void avanzarConsejo();

protected:
  void keyPressEvent(QKeyEvent *event) override;
  void keyReleaseEvent(QKeyEvent *event) override;
  void drawBackground(QPainter *painter, const QRectF &rect) override;

public:
  explicit VistaJuego(Escenario *escenarioLogico, QWidget *parent = nullptr);
  ~VistaJuego() override = default;

public slots:
  void actualizarFotograma();
  void vidaCambiada(int vida);
  void jefeVidaCambiada(int vidaActual, int vidaMaxima);
  void poderesCambiados(int totalPoderes);
  void escudoUsosCambiados(int usosRestantes);
  void qteActualizado(int indiceLetra, double tiempoRestante, bool activo);
  void escenarioCambiado(bool enIglesia);
  void zonaPuertaIniciada(double arenaX);
  void tiendaLlorenteIniciada();
  void palacioReyIniciado();
  void ondaExpansivaActualizada(bool activa, double x, double y, double radio);
  void golpazoActivado(double x, double y, double radioMax);
  void nivelCompletado(int nivel);
  void nivelIniciado(int nivel);
  void entidadCreada(Entidad *ent);
  void entidadEliminada(Entidad *ent);
};

#endif // VISTAJUEGO_H

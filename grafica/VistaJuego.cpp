#include "VistaJuego.h"
#include "Buff.h"
#include <QCoreApplication>
#include <QDir>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QRandomGenerator>
#include <QString>
#include <QVBoxLayout>

static QString resolverRutaSprites() {
  QString local = QCoreApplication::applicationDirPath() + "/Sprites";
  return QDir(local).exists() ? local : QString(RUTA_SPRITES);
}

VistaJuego::VistaJuego(Escenario *escenarioLogico, QWidget *parent)
    : QGraphicsView(parent), escenario(escenarioLogico),
      gestorSonido(new GestorSonido(this)), spriteHeroe(nullptr),
      hudBarraJefeFondo(nullptr), hudBarraJefeRelleno(nullptr),
      hudFondoQTE(nullptr), hudTextoQTE(nullptr), hudLetraQTE(nullptr), hudWin(nullptr),
      efectoOndaRey(nullptr), efectoGolpazo(nullptr), hudConsejoFondo(nullptr),
      hudConsejoTexto(nullptr), hudVolverMenu(nullptr), consejosActuales(nullptr), menuInicial(nullptr),
      lblMenuFacil(nullptr), lblMenuDificil(nullptr), arenaJefeX(5400.0),
      ultimaCamX(-1.0), golpazoX(0.0), golpazoY(0.0), golpazoRadio(0.0),
      golpazoRadioMax(280.0), ultimoIndiceLetraQTE(-1), ultimaDecimaQTE(-1),
      nivelActual(1), indiceConsejo(0), totalConsejos(0), estadoBanderas(0) {
  escena = new QGraphicsScene(0, 0, 10000, 600, this);
  escena->setItemIndexMethod(QGraphicsScene::NoIndex);
  spritesActivos.reserve(24);
  setScene(escena);
  setSceneRect(0, 0, 800, 600);
  setFixedSize(804, 604);
  setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

  cargarTexturasGlobales();
  cargarTexturasNivel(1);
  inicializarHUD();

  // Registrar sprites iniciales (héroe y obstáculos del nivel)
  if (escenario) {
    if (escenario->getHeroe()) {
      entidadCreada(escenario->getHeroe());
    }
    for (Obstaculo *obs : escenario->getObstaculos()) {
      entidadCreada(obs);
    }
  }

  // Conectar señales lógicas con la vista
  connect(escenario, &Escenario::vidaCambiada, this, &VistaJuego::vidaCambiada);
  connect(escenario, &Escenario::jefeVidaCambiada, this,
          &VistaJuego::jefeVidaCambiada);
  connect(escenario, &Escenario::poderesCambiados, this,
          &VistaJuego::poderesCambiados);
  connect(escenario, &Escenario::escudoUsosCambiados, this,
          &VistaJuego::escudoUsosCambiados);
  connect(escenario, &Escenario::qteActualizado, this,
          &VistaJuego::qteActualizado);
  connect(escenario, &Escenario::escenarioCambiado, this,
          &VistaJuego::escenarioCambiado);
  connect(escenario, &Escenario::zonaPuertaIniciada, this,
          &VistaJuego::zonaPuertaIniciada);
  connect(escenario, &Escenario::tiendaLlorenteIniciada, this,
          &VistaJuego::tiendaLlorenteIniciada);
  connect(escenario, &Escenario::palacioReyIniciado, this,
          &VistaJuego::palacioReyIniciado);
  connect(escenario, &Escenario::ondaExpansivaActualizada, this,
          &VistaJuego::ondaExpansivaActualizada);
  connect(escenario, &Escenario::golpazoActivado, this,
          &VistaJuego::golpazoActivado);
  connect(escenario, &Escenario::nivelCompletado, this,
          &VistaJuego::nivelCompletado);
  connect(escenario, &Escenario::nivelIniciado, this,
          &VistaJuego::nivelIniciado);
  connect(escenario, &Escenario::entidadCreada, this,
          &VistaJuego::entidadCreada);
  connect(escenario, &Escenario::entidadEliminada, this,
          &VistaJuego::entidadEliminada);

  // Conectar señales lógicas con el gestor de sonido
  connect(escenario, &Escenario::comboProgreso, gestorSonido,
          &GestorSonido::reproducirComboPaso);
  connect(escenario, &Escenario::escenarioCambiado, this,
          [this](bool enIglesia) {
            if (enIglesia && gestorSonido) {
              gestorSonido->reproducirIglesia();
            }
          });
  connect(escenario, &Escenario::buffFuegoActivado, gestorSonido,
          &GestorSonido::reproducirBuffFuego);
  connect(escenario, &Escenario::escudoJakeActivado, gestorSonido,
          &GestorSonido::detenerBuffFuego);
  connect(escenario, &Escenario::escudoJakeActivado, gestorSonido,
          &GestorSonido::reproducirEscudo);
  connect(escenario, &Escenario::heroeHerido, gestorSonido,
          &GestorSonido::reproducirHerido);
  connect(escenario, &Escenario::heroeMuerto, gestorSonido,
          &GestorSonido::detenerBuffFuego);
  connect(escenario, &Escenario::heroeMuerto, gestorSonido,
          &GestorSonido::detenerMusica);
  connect(escenario, &Escenario::heroeMuerto, gestorSonido,
          &GestorSonido::reproducirMuerte);
  connect(escenario, &Escenario::poderRecogido, gestorSonido,
          &GestorSonido::reproducirPoderRecogido);
  connect(escenario, &Escenario::vidaRecogida, gestorSonido,
          &GestorSonido::reproducirVidaRecogida);
  connect(escenario, &Escenario::nivelIniciado, gestorSonido,
          &GestorSonido::detenerBuffFuego);
  connect(escenario, &Escenario::reySalto, gestorSonido,
          &GestorSonido::reproducirSaltoRey);
  connect(escenario, &Escenario::bombaExplotada, gestorSonido,
          &GestorSonido::reproducirExplosionFlorero);
  connect(escenario, &Escenario::balinParabolicoDisparado, gestorSonido,
          &GestorSonido::reproducirCanon);
  connect(escenario, &Escenario::enemigoDerrotado, gestorSonido,
          &GestorSonido::reproducirPoof);
  connect(escenario, &Escenario::nivelCompletado, gestorSonido,
          &GestorSonido::detenerMusica);
  connect(escenario, &Escenario::nivelCompletado, gestorSonido,
          &GestorSonido::reproducirVictoria);
  connect(escenario, &Escenario::heroeMuerto, this, [this]() {
    if (texturas[37].isNull()) {
      QPixmap muerteSheet(resolverRutaSprites() +
                          "/normalizados/finn_muerte.png");
      if (!muerteSheet.isNull())
        texturas[37] = muerteSheet;
    }
  });
  connect(escenario, &Escenario::ondaExpansivaActualizada, this,
          [this](bool activa, double, double, double) {
            bool previa = tieneBandera(BANDERA_ONDA_ACTIVA_PREVIA);
            if (activa && !previa && gestorSonido) {
              gestorSonido->reproducirExpansionRey();
            }
            setBandera(BANDERA_ONDA_ACTIVA_PREVIA, activa);
          });

  // Game loop a ~60 FPS (inicia al elegir nivel en el menú)
  timerFPS = new QTimer(this);
  connect(timerFPS, &QTimer::timeout, this, &VistaJuego::actualizarFotograma);

  inicializarMenu();
  setFocus();
  if (gestorSonido) {
    gestorSonido->reproducirMusicaMenu();
  }
}

void VistaJuego::cargarTexturasGlobales() {
  texturas.resize(44);
  QString rutaBase = resolverRutaSprites();

  // ID 1: Héroe caminando (hoja normalizada 1x17 de 48x52)
  QPixmap finnSheet(rutaBase + "/normalizados/finn_caminando.png");
  if (!finnSheet.isNull()) {
    texturas[1] = finnSheet;
  } else {
    QPixmap fallback(60, 80);
    fallback.fill(Qt::blue);
    texturas[1] = fallback;
  }

  // ID 2: Obstáculo estático por defecto (rojo)
  QPixmap obsFallback(32, 32);
  obsFallback.fill(Qt::red);
  texturas[2] = obsFallback;

  // ID 3: Héroe herido (hoja normalizada 1x4 de 48x52)
  QPixmap finnHeridoSheet(rutaBase + "/normalizados/finn_heridos.png");
  if (!finnHeridoSheet.isNull()) {
    texturas[3] = finnHeridoSheet;
  }

  // ID 6: Héroe con Espada Giratoria (hoja normalizada 1x10 de 84x58)
  QPixmap finnEspadaSheet(rutaBase + "/normalizados/finn_espada.png");
  if (!finnEspadaSheet.isNull()) {
    texturas[6] = finnEspadaSheet;
  }

  // ID 7: Héroe agachado (hoja normalizada 1x6 de 48x52)
  QPixmap finnAgachadoSheet(rutaBase + "/normalizados/finn_agachados.png");
  if (!finnAgachadoSheet.isNull()) {
    texturas[7] = finnAgachadoSheet;
  }

  // ID 8: Fondo interior de la Iglesia (1800x600)
  QPixmap iglesiaFondo(rutaBase + "/Iglesia.png");
  if (!iglesiaFondo.isNull()) {
    texturas[8] = iglesiaFondo.scaledToHeight(600, Qt::SmoothTransformation);
  }

  // ID 9: Poder / Buff de Finn dentro de la iglesia (cuadrado naranja fuego)
  QPixmap poderFinnTex(24, 24);
  poderFinnTex.fill(QColor(255, 85, 20));
  texturas[9] = poderFinnTex;

  // ID 11: Letras del combo G, H, J, K normalizadas (1x4 de 48x48),
  // precortadas y escaladas una sola vez a 84x84 para evitar copy/scaled en
  // partida
  QPixmap letrasSheet(rutaBase + "/normalizados/letras.png");
  if (!letrasSheet.isNull()) {
    int anchoCelda = letrasSheet.width() / 4;
    int altoCelda = letrasSheet.height();
    for (int i = 0; i < 4; ++i) {
      letrasQTE[i] =
          letrasSheet.copy(i * anchoCelda, 0, anchoCelda, altoCelda)
              .scaled(84, 84, Qt::KeepAspectRatio, Qt::FastTransformation);
    }
  }

  // ID 13: Héroe con Escudo de Jake (hoja normalizada 1x22 de 74x70)
  QPixmap finnEscudoSheet(rutaBase + "/normalizados/finn_escudo.png");
  if (!finnEscudoSheet.isNull()) {
    texturas[13] = finnEscudoSheet;
  }

  // ID 14: Poder / Buff de Jake dentro de la iglesia (cuadrado amarillo dorado)
  QPixmap poderJakeTex(24, 24);
  poderJakeTex.fill(QColor(255, 215, 0));
  texturas[14] = poderJakeTex;

  // ID 16: Puerta de transición al jefe
  QPixmap puertaTex(65, 110);
  puertaTex.fill(QColor(115, 62, 24));
  {
    QPainter p(&puertaTex);
    p.setPen(QPen(QColor(60, 30, 10), 4));
    p.drawRect(2, 2, 61, 106);
    p.setBrush(QColor(255, 215, 0));
    p.setPen(Qt::NoPen);
    p.drawEllipse(48, 54, 10, 10);
  }
  texturas[16] = puertaTex;

  // ID 21: Vida dentro de la iglesia (cuadrado rojo con cruz blanca)
  QPixmap vidaTex(24, 24);
  vidaTex.fill(QColor(220, 30, 50));
  {
    QPainter p(&vidaTex);
    p.setPen(QPen(Qt::white, 3));
    p.drawLine(12, 5, 12, 19);
    p.drawLine(5, 12, 19, 12);
  }
  texturas[21] = vidaTex;
  // IDs 37 (muerte) y 43 (WIN) se cargan bajo demanda al morir o ganar
}

void VistaJuego::cargarTexturasNivel(int nivel) {
  QString rutaBase = resolverRutaSprites();

  // Liberar texturas bajo demanda de muerte/victoria
  for (int id : {35, 36, 37, 43}) {
    texturas[id] = QPixmap();
  }

  if (nivel == 1) {
    // Liberar texturas exclusivas del Nivel 2 y de jefes para ahorrar RAM
    for (int id : {4,  15, 17, 18, 19, 20, 22, 23, 24, 25,
                   26, 27, 28, 29, 30, 38, 39, 40, 41, 42}) {
      texturas[id] = QPixmap();
    }

    // ID 0: Fondo calle panorámico (1800x600)
    if (texturas[0].isNull()) {
      QPixmap fondo(rutaBase + "/Escenario_nivel_1.png");
      if (!fondo.isNull()) {
        texturas[0] = fondo.scaledToHeight(600, Qt::SmoothTransformation);
      }
    }
    if (texturas[5].isNull()) {
      QPixmap soldadoSheet(rutaBase + "/normalizados/soldado.png");
      if (!soldadoSheet.isNull()) {
        texturas[5] = soldadoSheet;
      } else {
        QPixmap enemigoFallback(48, 70);
        enemigoFallback.fill(Qt::blue);
        texturas[5] = enemigoFallback;
      }
    }
    if (texturas[12].isNull()) {
      QPixmap finnBuffFuegoSheet(rutaBase +
                                 "/normalizados/finn_buff_fuego.png");
      if (!finnBuffFuegoSheet.isNull())
        texturas[12] = finnBuffFuegoSheet;
    }
    if (texturas[31].isNull())
      texturas[31] = QPixmap(rutaBase + "/normalizados/obs_carreta.png");
    if (texturas[32].isNull())
      texturas[32] = QPixmap(rutaBase + "/normalizados/obs_flores.png");
    if (texturas[33].isNull())
      texturas[33] = QPixmap(rutaBase + "/normalizados/obs_puesto.png");
    if (texturas[34].isNull())
      texturas[34] = QPixmap(rutaBase + "/normalizados/obs_venta.png");
  } else if (nivel == 2) {
    // Liberar texturas exclusivas del Nivel 1 y de jefes para ahorrar RAM
    for (int id : {0, 5, 12, 15, 17, 18, 19, 20, 23, 26, 27, 28, 29, 30, 31, 32,
                   33, 34}) {
      texturas[id] = QPixmap();
    }

    if (texturas[4].isNull()) {
      QPixmap balinTex(rutaBase + "/normalizados/balin.png");
      if (!balinTex.isNull())
        texturas[4] = balinTex;
    }
    if (texturas[22].isNull()) {
      texturas[22] = QPixmap(rutaBase + "/normalizados/finn_paracaidas.png");
    }
    if (texturas[24].isNull()) {
      QPixmap platTex(64, 64);
      platTex.fill(QColor(18, 18, 22));
      {
        QPainter p(&platTex);
        p.fillRect(0, 24, 64, 14, QColor(218, 165, 32));
        p.setPen(QPen(QColor(255, 215, 0), 2));
        p.drawRect(1, 1, 62, 62);
      }
      texturas[24] = platTex;
    }
    if (texturas[25].isNull()) {
      QPixmap nivel2Fondo(rutaBase + "/Escenario nivel 2.png");
      if (!nivel2Fondo.isNull()) {
        texturas[25] =
            nivel2Fondo.scaledToHeight(600, Qt::SmoothTransformation);
      }
    }
    for (int i = 0; i < 4; ++i) {
      if (texturas[38 + i].isNull()) {
        texturas[38 + i] = QPixmap(
            QString("%1/normalizados/castillo_%2.png").arg(rutaBase).arg(i));
      }
    }
    if (texturas[42].isNull()) {
      texturas[42] = QPixmap(rutaBase + "/normalizados/jacke_golpazo.png");
    }
  }
}

void VistaJuego::cargarTexturasJefe(int nivel) {
  QString rutaBase = resolverRutaSprites();
  if (nivel == 1) {
    if (texturas[15].isNull()) {
      QPixmap llorenteCaminar(rutaBase + "/normalizados/llorente_caminar.png");
      if (!llorenteCaminar.isNull()) {
        texturas[15] = llorenteCaminar;
      } else {
        QPixmap jefeTex(70, 90);
        jefeTex.fill(QColor(128, 0, 128));
        texturas[15] = jefeTex;
      }
    }
    if (texturas[17].isNull()) {
      QPixmap tiendaFondo(rutaBase + "/Tienda de llorente.png");
      if (!tiendaFondo.isNull()) {
        texturas[17] =
            tiendaFondo.scaledToHeight(600, Qt::SmoothTransformation);
      }
    }
    if (texturas[18].isNull()) {
      QPixmap floreroTex(rutaBase + "/normalizados/florero.png");
      if (!floreroTex.isNull()) {
        texturas[18] = floreroTex;
      } else {
        QPixmap bombaTex(36, 36);
        bombaTex.fill(QColor(255, 140, 0));
        texturas[18] = bombaTex;
      }
    }
    if (texturas[19].isNull()) {
      QPixmap floreroRotoTex(rutaBase + "/normalizados/florero_roto.png");
      if (!floreroRotoTex.isNull()) {
        texturas[19] = floreroRotoTex;
      } else {
        QPixmap explosionTex(62, 62);
        explosionTex.fill(QColor(255, 60, 0, 170));
        texturas[19] = explosionTex;
      }
    }
    if (texturas[20].isNull()) {
      QPixmap llorenteCargando(rutaBase +
                               "/normalizados/llorente_cargando.png");
      if (!llorenteCargando.isNull()) {
        texturas[20] = llorenteCargando;
      } else {
        QPixmap jefeVulnTex(70, 90);
        jefeVulnTex.fill(QColor(0, 200, 120));
        texturas[20] = jefeVulnTex;
      }
    }
  } else if (nivel == 2) {
    if (texturas[23].isNull()) {
      QPixmap palacioFondo(rutaBase + "/palacio del rey.png");
      if (!palacioFondo.isNull()) {
        texturas[23] =
            palacioFondo.scaledToHeight(600, Qt::SmoothTransformation);
      }
    }
    if (texturas[26].isNull())
      texturas[26] = QPixmap(rutaBase + "/normalizados/rey_caminar.png");
    if (texturas[27].isNull())
      texturas[27] = QPixmap(rutaBase + "/normalizados/rey_saltar.png");
    if (texturas[28].isNull())
      texturas[28] = QPixmap(rutaBase + "/normalizados/rey_lanzar.png");
    if (texturas[29].isNull())
      texturas[29] = QPixmap(rutaBase + "/normalizados/rey_danio.png");
    if (texturas[30].isNull()) {
      QPixmap reyProy(rutaBase + "/normalizados/Disparo rey.png");
      if (!reyProy.isNull()) {
        texturas[30] = reyProy.scaled(54, 54, Qt::KeepAspectRatio,
                                      Qt::SmoothTransformation);
      }
    }
  }
}

void VistaJuego::liberarTexturasCalle(int nivel) {
  if (nivel == 1) {
    for (int id : {0, 5, 31, 32, 33, 34}) {
      texturas[id] = QPixmap();
    }
  } else if (nivel == 2) {
    for (int id : {4, 25, 38, 39, 40, 41}) {
      texturas[id] = QPixmap();
    }
  }
}

bool VistaJuego::tieneTextura(int id) const {
  return id >= 0 && id < static_cast<int>(texturas.size()) &&
         !texturas[id].isNull();
}

void VistaJuego::inicializarHUD() {
  // 4 cuadraditos pequeños en la esquina superior izquierda para las vidas
  for (int i = 0; i < 4; ++i) {
    QGraphicsRectItem *cuadroVida =
        escena->addRect(0, 0, 18, 18, QPen(Qt::black, 2), QBrush(Qt::red));
    cuadroVida->setZValue(100);
    hudVidas.push_back(cuadroVida);
  }

  // Contador regresivo arriba de la letra QTE (cuadro azul con números amarillos)
  hudFondoQTE = escena->addRect(
      0, 0, 60, 32, QPen(QColor(255, 230, 60), 2),
      QBrush(QColor(22, 90, 248, 225)));
  hudFondoQTE->setZValue(99);
  hudFondoQTE->setVisible(false);

  hudTextoQTE = new QGraphicsTextItem("", hudFondoQTE);
  hudTextoQTE->setDefaultTextColor(Qt::yellow);
  hudTextoQTE->setFont(QFont("Arial", 17, QFont::Bold));
  hudTextoQTE->setPos(6.0, -2.0);

  // Sprite de la letra actual del QTE (una letra a la vez)
  hudLetraQTE = escena->addPixmap(QPixmap());
  hudLetraQTE->setZValue(100);
  hudLetraQTE->setVisible(false);

  // Barra de vida del Jefe (esquina superior derecha, oculta hasta entrar a la
  // pelea)
  hudBarraJefeFondo =
      escena->addRect(0, 0, 220, 18, QPen(Qt::black, 2), QBrush(Qt::darkGray));
  hudBarraJefeFondo->setZValue(100);
  hudBarraJefeFondo->setVisible(false);

  hudBarraJefeRelleno = escena->addRect(0, 0, 220, 18, QPen(Qt::NoPen),
                                        QBrush(QColor(170, 0, 220)));
  hudBarraJefeRelleno->setZValue(101);
  hudBarraJefeRelleno->setVisible(false);

  hudWin = escena->addPixmap(tieneTextura(43) ? texturas[43] : QPixmap());
  hudWin->setZValue(120);
  hudWin->setVisible(false);

  efectoOndaRey = escena->addEllipse(0, 0, 40, 40, QPen(QColor(255, 140, 0), 5),
                                     QBrush(QColor(255, 120, 0, 80)));
  efectoOndaRey->setZValue(50);
  efectoOndaRey->setVisible(false);

  efectoGolpazo =
      escena->addEllipse(0, 0, 20, 20, QPen(QColor(255, 195, 40, 220), 4),
                         QBrush(QColor(255, 165, 0, 45)));
  efectoGolpazo->setZValue(50);
  efectoGolpazo->setVisible(false);

  hudConsejoFondo =
      escena->addRect(0, 0, 460, 78, QPen(QColor(255, 224, 102), 2),
                      QBrush(QColor(15, 20, 35, 215)));
  hudConsejoFondo->setZValue(115);
  hudConsejoFondo->setVisible(false);

  hudConsejoTexto = escena->addText("");
  hudConsejoTexto->setDefaultTextColor(Qt::white);
  hudConsejoTexto->setFont(QFont("Arial", 10, QFont::Bold));
  hudConsejoTexto->setTextWidth(440);
  hudConsejoTexto->setZValue(116);
  hudConsejoTexto->setVisible(false);

  hudVolverMenu =
      escena->addText("Presiona delete para volver al menu inicial");
  hudVolverMenu->setDefaultTextColor(QColor(5, 0, 64));
  hudVolverMenu->setFont(QFont("Arial", 9, QFont::Bold));
  hudVolverMenu->setZValue(105);

  actualizarPosicionHUD(0.0);
}

void VistaJuego::mostrarConsejos(const char *const *lista, int cantidad) {
  consejosActuales = lista;
  totalConsejos = (lista && cantidad > 0) ? cantidad : 0;
  indiceConsejo = 0;
  if (!hudConsejoFondo || !hudConsejoTexto)
    return;

  if (totalConsejos == 0) {
    hudConsejoFondo->setVisible(false);
    hudConsejoTexto->setVisible(false);
    return;
  }

  hudConsejoTexto->setPlainText(QString::fromUtf8(consejosActuales[0]) +
                                "\n[Presiona ENTER para continuar]");
  hudConsejoFondo->setVisible(true);
  hudConsejoTexto->setVisible(true);
  actualizarPosicionHUD(sceneRect().left());
}

void VistaJuego::avanzarConsejo() {
  if (!consejosActuales || totalConsejos <= 0 || !hudConsejoFondo ||
      !hudConsejoTexto)
    return;
  indiceConsejo++;
  if (indiceConsejo >= totalConsejos) {
    consejosActuales = nullptr;
    totalConsejos = 0;
    indiceConsejo = 0;
    hudConsejoFondo->setVisible(false);
    hudConsejoTexto->setVisible(false);
  } else {
    hudConsejoTexto->setPlainText(
        QString::fromUtf8(consejosActuales[indiceConsejo]) +
        "\n[Presiona ENTER para continuar]");
  }
}

void VistaJuego::actualizarEstiloMenuDificultad() {
  if (!lblMenuFacil || !lblMenuDificil || !escenario)
    return;
  static const QString estiloInactivo = QStringLiteral(
      "background-color: #1F2A44; color: #D0D7E5; font-size: 14px; "
      "font-weight: bold; padding: 8px 18px; border-radius: 6px; border: 2px "
      "solid #4A5A7A; min-width: 110px;");
  static const QString estiloActivo = QStringLiteral(
      "background-color: #D97706; color: white; font-size: 14px; "
      "font-weight: bold; padding: 8px 18px; border-radius: 6px; border: 2px "
      "solid #FFE066; min-width: 110px;");

  bool esDificil = (escenario->getDificultad() == Escenario::DIFICIL);
  lblMenuFacil->setStyleSheet(esDificil ? estiloInactivo : estiloActivo);
  lblMenuDificil->setStyleSheet(esDificil ? estiloActivo : estiloInactivo);
}

void VistaJuego::inicializarMenu() {
  menuInicial = new QWidget(this);
  menuInicial->setGeometry(0, 0, 800, 600);
  menuInicial->setAttribute(Qt::WA_TransparentForMouseEvents, true);
  menuInicial->setStyleSheet(
      "background-color: rgba(15, 20, 35, 210); color: white;");

  QVBoxLayout *layout = new QVBoxLayout(menuInicial);
  layout->setAlignment(Qt::AlignCenter);
  layout->setSpacing(18);

  QLabel *titulo = new QLabel("FINN Y EL FLORERO DE LLORENTE", menuInicial);
  titulo->setAlignment(Qt::AlignCenter);
  titulo->setStyleSheet("background: transparent; font-size: 28px; "
                        "font-weight: bold; color: #050040ff;");

  QLabel *subtitulo =
      new QLabel("Usa las teclas numéricas [1-4] para elegir:", menuInicial);
  subtitulo->setAlignment(Qt::AlignCenter);
  subtitulo->setStyleSheet(
      "background: transparent; font-size: 16px; color: #E0E6F0;");

  QHBoxLayout *layoutDif = new QHBoxLayout();
  layoutDif->setAlignment(Qt::AlignCenter);
  layoutDif->setSpacing(14);

  lblMenuFacil = new QLabel("[1] Fácil", menuInicial);
  lblMenuFacil->setAlignment(Qt::AlignCenter);
  lblMenuDificil = new QLabel("[2] Difícil", menuInicial);
  lblMenuDificil->setAlignment(Qt::AlignCenter);
  actualizarEstiloMenuDificultad();

  layoutDif->addWidget(lblMenuFacil);
  layoutDif->addWidget(lblMenuDificil);

  QString estiloOpcion = "background-color: #165af8ff;"
                         "color: white;"
                         "font-size: 17px;"
                         "font-weight: bold;"
                         "padding: 12px 28px;"
                         "border-radius: 8px;"
                         "border: 2px solid #ff7723ff;"
                         "min-width: 340px;";

  QLabel *lblNivel1 =
      new QLabel("[3] Nivel 1: Calles y Tienda de Llorente", menuInicial);
  lblNivel1->setAlignment(Qt::AlignCenter);
  lblNivel1->setStyleSheet(estiloOpcion);

  QLabel *lblNivel2 =
      new QLabel("[4] Nivel 2: Castillos y Rey de España", menuInicial);
  lblNivel2->setAlignment(Qt::AlignCenter);
  lblNivel2->setStyleSheet(estiloOpcion);

  layout->addWidget(titulo);
  layout->addWidget(subtitulo);
  layout->addLayout(layoutDif);
  layout->addWidget(lblNivel1);
  layout->addWidget(lblNivel2);

  menuInicial->show();
}

void VistaJuego::volverAlMenu() {
  if (timerFPS && timerFPS->isActive()) {
    timerFPS->stop();
  }

  setBandera(BANDERA_TECLA_IZQ, false);
  setBandera(BANDERA_TECLA_DER, false);

  if (escenario && escenario->getHeroe()) {
    Heroe *h = escenario->getHeroe();
    h->setTeclaSaltoPresionada(false);
    h->agacharse(false);
  }

  if (hudFondoQTE)
    hudFondoQTE->setVisible(false);
  if (hudLetraQTE)
    hudLetraQTE->setVisible(false);
  if (hudWin)
    hudWin->setVisible(false);
  if (hudConsejoFondo)
    hudConsejoFondo->setVisible(false);
  if (hudConsejoTexto)
    hudConsejoTexto->setVisible(false);

  if (gestorSonido) {
    gestorSonido->detenerBuffFuego();
    gestorSonido->reproducirMusicaMenu();
  }

  if (menuInicial) {
    actualizarEstiloMenuDificultad();
    menuInicial->raise();
    menuInicial->show();
  }
  setFocus();
}

void VistaJuego::actualizarPosicionHUD(double camX) {
  for (size_t i = 0; i < hudVidas.size(); ++i) {
    hudVidas[i]->setPos(camX + 16.0 + i * 24.0, 16.0);
  }
  for (size_t i = 0; i < hudPoderes.size(); ++i) {
    hudPoderes[i]->setPos(camX + 16.0 + i * 18.0, 40.0);
  }
  for (size_t i = 0; i < hudEscudoJake.size(); ++i) {
    hudEscudoJake[i]->setPos(camX + 16.0 + i * 18.0, 60.0);
  }
  if (hudBarraJefeFondo && hudBarraJefeFondo->isVisible()) {
    hudBarraJefeFondo->setPos(camX + 560.0, 16.0);
  }
  if (hudBarraJefeRelleno && hudBarraJefeRelleno->isVisible()) {
    hudBarraJefeRelleno->setPos(camX + 560.0, 16.0);
  }
  if (hudFondoQTE && hudFondoQTE->isVisible()) {
    hudFondoQTE->setPos(camX + 34.0, 470.0);
  }
  if (hudLetraQTE && hudLetraQTE->isVisible()) {
    hudLetraQTE->setPos(camX + 28.0, 502.0);
  }
  if (hudWin && hudWin->isVisible()) {
    double xWin = camX + (800.0 - hudWin->pixmap().width()) * 0.5;
    hudWin->setPos(xWin, 190.0);
  }
  if (hudConsejoFondo && hudConsejoFondo->isVisible()) {
    hudConsejoFondo->setPos(camX + 324.0, 506.0);
  }
  if (hudConsejoTexto && hudConsejoTexto->isVisible()) {
    hudConsejoTexto->setPos(camX + 334.0, 512.0);
  }
  if (hudVolverMenu) {
    double xVolver =
        camX + (800.0 - hudVolverMenu->boundingRect().width()) * 0.5;
    hudVolverMenu->setPos(xVolver, 6.0);
  }
}

void VistaJuego::keyPressEvent(QKeyEvent *event) {
  if (event->isAutoRepeat())
    return;
  if (!escenario || !escenario->getHeroe())
    return;

  if (menuInicial && menuInicial->isVisible()) {
    switch (event->key()) {
    case Qt::Key_1:
      escenario->setDificultad(Escenario::FACIL);
      actualizarEstiloMenuDificultad();
      break;
    case Qt::Key_2:
      escenario->setDificultad(Escenario::DIFICIL);
      actualizarEstiloMenuDificultad();
      break;
    case Qt::Key_3:
      menuInicial->hide();
      escenario->iniciarNivel1();
      setFocus();
      relojFotograma.start();
      timerFPS->start(16);
      break;
    case Qt::Key_4:
      menuInicial->hide();
      escenario->iniciarNivel2();
      setFocus();
      relojFotograma.start();
      timerFPS->start(16);
      break;
    default:
      break;
    }
    return;
  }

  Heroe *h = escenario->getHeroe();

  switch (event->key()) {
  case Qt::Key_Backspace:
  case Qt::Key_Delete:
    volverAlMenu();
    break;
  case Qt::Key_Return:
  case Qt::Key_Enter:
    avanzarConsejo();
    break;
  case Qt::Key_A:
  case Qt::Key_Left:
    setBandera(BANDERA_TECLA_IZQ, true);
    break;
  case Qt::Key_D:
  case Qt::Key_Right:
    setBandera(BANDERA_TECLA_DER, true);
    break;
  case Qt::Key_W:
  case Qt::Key_Up:
    h->setTeclaSaltoPresionada(true);
    h->saltar();
    break;
  case Qt::Key_S:
  case Qt::Key_Down:
    h->agacharse(true);
    break;
  case Qt::Key_Space:
    if (!h->tieneEspadaFuego() && !h->tieneEscudoJake() && gestorSonido) {
      gestorSonido->reproducirEspada(h->tieneBuffFuego());
    }
    h->activarEspadaFuego();
    break;
  case Qt::Key_O:
    escenario->activarBuffFuegoHeroe();
    break;
  case Qt::Key_P:
    escenario->activarEscudoJakeHeroe();
    break;
  case Qt::Key_G:
  case Qt::Key_H:
  case Qt::Key_J:
  case Qt::Key_K:
    escenario->procesarTeclaCombo(event->key());
    break;
  default:
    QGraphicsView::keyPressEvent(event);
  }
}

void VistaJuego::keyReleaseEvent(QKeyEvent *event) {
  if (event->isAutoRepeat())
    return;
  if (!escenario || !escenario->getHeroe())
    return;
  Heroe *h = escenario->getHeroe();

  if (event->key() == Qt::Key_A || event->key() == Qt::Key_Left) {
    setBandera(BANDERA_TECLA_IZQ, false);
  } else if (event->key() == Qt::Key_D || event->key() == Qt::Key_Right) {
    setBandera(BANDERA_TECLA_DER, false);
  } else if (event->key() == Qt::Key_S || event->key() == Qt::Key_Down) {
    h->agacharse(false);
  } else if (event->key() == Qt::Key_W || event->key() == Qt::Key_Up) {
    h->setTeclaSaltoPresionada(false);
  }
}

void VistaJuego::drawBackground(QPainter *painter, const QRectF &rect) {
  int idFondo = 0;
  if (tieneBandera(BANDERA_EN_PALACIO) && tieneTextura(23)) {
    idFondo = 23;
  } else if (tieneBandera(BANDERA_EN_TIENDA)) {
    idFondo = 17;
  } else if (tieneBandera(BANDERA_EN_IGLESIA)) {
    idFondo = 8;
  } else if (nivelActual == 2 && tieneTextura(25)) {
    idFondo = 25;
  }

  if (!tieneTextura(idFondo)) {
    QGraphicsView::drawBackground(painter, rect);
    return;
  }

  const QPixmap &fondo = texturas[idFondo];
  int w = fondo.width();
  int h = fondo.height();

  int offsetX = ((static_cast<int>(rect.left()) % w) + w) % w;
  int offsetY = ((static_cast<int>(rect.top()) % h) + h) % h;

  painter->drawTiledPixmap(rect, fondo, QPoint(offsetX, offsetY));
}

void VistaJuego::actualizarFotograma() {
  if (!escenario)
    return;

  double dt =
      relojFotograma.isValid()
          ? qBound(0.001,
                   static_cast<double>(relojFotograma.restart()) / 1000.0, 0.05)
          : 0.016;

  // 0. Aplicar movimiento continuo según teclas sostenidas (si no está
  // herido/muerto/celebrando)
  if (Heroe *h = escenario->getHeroe()) {
    if (!h->estaHerido() && !escenario->estaEnMuerte() &&
        !escenario->estaEnVictoriaNivel1() &&
        !escenario->estaEnVictoriaNivel2()) {
      int dir = (tieneBandera(BANDERA_TECLA_DER) ? 1 : 0) -
                (tieneBandera(BANDERA_TECLA_IZQ) ? 1 : 0);
      h->mover(dir);
    }
  }

  // 1. Actualizar la capa lógica con delta time real
  escenario->actualizarMundo(dt);

  // 2. Sincronizar todos los sprites activos en orden secuencial (memoria
  // contigua)
  for (ObjetoGrafico *sprite : spritesActivos) {
    if (!sprite)
      continue;
    sprite->sincronizar();

    const Entidad *ent = sprite->getEntidadAsociada();
    if (!ent)
      continue;

    switch (ent->getClaseEntidad()) {
    case Entidad::CLASE_OBSTACULO: {
      const auto *obs = static_cast<const Obstaculo *>(ent);
      Obstaculo::Tipo tipo = obs->getTipo();
      if (tipo == Obstaculo::BOMBA_FLORERO) {
        const auto *bomba = static_cast<const BombaFlorero *>(obs);
        bool activa = bomba->estaActiva() && !tieneBandera(BANDERA_EN_IGLESIA);
        if (sprite->isVisible() != activa) {
          sprite->setVisible(activa);
        }
        if (activa) {
          const QPixmap &texDeseada =
              bomba->estaExplotada() ? texturas[19] : texturas[18];
          if (sprite->pixmap().cacheKey() != texDeseada.cacheKey()) {
            sprite->setTextura(texDeseada);
          }
        }
      } else if (tipo == Obstaculo::PROYECTIL_DIRIGIDO ||
                 tipo == Obstaculo::BALIN ||
                 tipo == Obstaculo::BALIN_PARABOLICO) {
        bool activa = obs->estaActiva() && !tieneBandera(BANDERA_EN_IGLESIA);
        if (sprite->isVisible() != activa) {
          sprite->setVisible(activa);
        }
      } else if (tipo == Obstaculo::ENEMIGO && texturas[5].width() > 60) {
        sprite->configurarAnimacion(&texturas[5], 1, 7, 0, 6, 0.70, true);
        sprite->setMirandoDerecha(obs->getVelX() > 0.0);
        sprite->actualizarAnimacion(dt);
      }
      break;
    }
    case Entidad::CLASE_REY: {
      const auto *rey = static_cast<const ReyDeEspana *>(ent);
      if (rey->getVelX() != 0.0) {
        sprite->setMirandoDerecha(rey->getVelX() > 0.0);
      } else if (Heroe *h = escenario->getHeroe()) {
        sprite->setMirandoDerecha(h->getPosX() >= rey->getPosX());
      }
      if (rey->esVulnerable() && tieneTextura(29)) {
        sprite->configurarAnimacion(&texturas[29], 1, 5, 0, 4, 0.75, true);
        sprite->actualizarAnimacion(dt);
      } else if (!rey->isEnSuelo() && tieneTextura(27)) {
        sprite->configurarAnimacion(&texturas[27], 1, 7, 0, 6, 0.65, true);
        sprite->actualizarAnimacion(dt);
      } else if (rey->estaLanzando() && tieneTextura(28)) {
        sprite->configurarAnimacion(&texturas[28], 1, 8, 0, 7, 0.55, true);
        sprite->actualizarAnimacion(dt);
      } else if (tieneTextura(26)) {
        sprite->configurarAnimacion(&texturas[26], 1, 8, 0, 7, 0.85, true);
        sprite->actualizarAnimacion(dt);
      }
      break;
    }
    case Entidad::CLASE_LLORENTE: {
      const auto *llorente = static_cast<const Llorente *>(ent);
      if (llorente->getVelX() != 0.0) {
        sprite->setMirandoDerecha(llorente->getVelX() > 0.0);
      } else if (Heroe *h = escenario->getHeroe()) {
        sprite->setMirandoDerecha(h->getPosX() >= llorente->getPosX());
      }
      if (llorente->esVulnerable() && texturas[20].width() > 90) {
        sprite->configurarAnimacion(&texturas[20], 1, 9, 0, 8, 1.0, true);
        sprite->actualizarAnimacion(dt);
      } else if (texturas[15].width() > 90) {
        sprite->configurarAnimacion(&texturas[15], 1, 8, 0, 7, 0.80, true);
        sprite->actualizarAnimacion(dt);
      } else {
        sprite->setTextura(llorente->esVulnerable() ? texturas[20]
                                                    : texturas[15]);
      }
      break;
    }
    default:
      break;
    }
  }

  // 3b. Animar onda circular de Jake Golpazo si está activa
  if (efectoGolpazo && efectoGolpazo->isVisible()) {
    golpazoRadio += 850.0 * dt;
    if (golpazoRadio >= golpazoRadioMax) {
      efectoGolpazo->setVisible(false);
    } else {
      efectoGolpazo->setRect(golpazoX - golpazoRadio, golpazoY - golpazoRadio,
                             golpazoRadio * 2.0, golpazoRadio * 2.0);
    }
  }

  // 3. Animar a Finn según su estado y mover la cámara + HUD
  if (escenario->getHeroe()) {
    Heroe *h = escenario->getHeroe();

    if (spriteHeroe) {
      ObjetoGrafico *spriteH = spriteHeroe;
      if (escenario->estaEnMuerte() && tieneTextura(37)) {
        spriteH->configurarAnimacion(&texturas[37], 1, 18, 0, 17, 1.5, false);
        spriteH->actualizarAnimacion(0.016);
      } else if (escenario->estaEnVictoriaNivel1() && tieneTextura(35)) {
        spriteH->configurarAnimacion(&texturas[35], 1, 10, 0, 9, 0.90, true);
        spriteH->actualizarAnimacion(0.016);
      } else if (escenario->estaEnVictoriaNivel2() && tieneTextura(36)) {
        spriteH->configurarAnimacion(&texturas[36], 1, 35, 0, 34, 2.2, true);
        spriteH->actualizarAnimacion(0.016);
      } else if (h->tieneBuffFuego() && nivelActual == 2 && tieneTextura(42)) {
        spriteH->configurarAnimacion(&texturas[42], 1, 9, 0, 8, 0.90, false);
        if (h->getVelX() != 0.0) {
          spriteH->setMirandoDerecha(h->getVelX() > 0.0);
        }
        spriteH->actualizarAnimacion(dt);
        if (spriteH->getFrameActual() >= 4) {
          escenario->ejecutarOndaGolpazo();
        }
      } else if (h->tieneBuffFuego() && tieneTextura(12)) {
        spriteH->configurarAnimacion(&texturas[12], 1, 19, 0, 18, 0.95, true);
        if (h->getVelX() != 0.0) {
          spriteH->setMirandoDerecha(h->getVelX() > 0.0);
        }
        spriteH->actualizarAnimacion(0.016);
      } else if (h->tieneEspadaFuego() && tieneTextura(6)) {
        spriteH->configurarAnimacion(&texturas[6], 1, 10, 0, 9, 0.65, false);
        if (h->getVelX() != 0.0) {
          spriteH->setMirandoDerecha(h->getVelX() > 0.0);
        }
        spriteH->actualizarAnimacion(0.016);
      } else if (h->tieneEscudoJake() && tieneTextura(13)) {
        spriteH->configurarAnimacion(&texturas[13], 1, 22, 0, 21, 1.25, true);
        if (h->getVelX() != 0.0) {
          spriteH->setMirandoDerecha(h->getVelX() > 0.0);
        }
        spriteH->actualizarAnimacion(0.016);
      } else if (h->estaHerido() && tieneTextura(3)) {
        spriteH->configurarAnimacion(&texturas[3], 1, 4, 0, 3, 0.45, false);
        spriteH->actualizarAnimacion(0.016);
      } else if (h->tieneParacaidas() && tieneTextura(22)) {
        spriteH->configurarAnimacion(&texturas[22], 1, 12, 5, 8, 0.55, true);
        if (h->getVelX() != 0.0) {
          spriteH->setMirandoDerecha(h->getVelX() > 0.0);
        }
        spriteH->actualizarAnimacion(0.016);
      } else if (h->estaAgachado() && tieneTextura(7)) {
        spriteH->configurarAnimacion(&texturas[7], 1, 6, 0, 3, 0.18, false);
        spriteH->actualizarAnimacion(0.016);
      } else {
        if (texturas[1].width() > 60) {
          spriteH->configurarAnimacion(&texturas[1], 1, 17, 0, 16, 0.85, true);
        }
        if (h->getVelX() != 0.0) {
          spriteH->setMirandoDerecha(h->getVelX() > 0.0);
          spriteH->actualizarAnimacion(0.016);
        } else {
          spriteH->reiniciarAnimacion();
        }
      }
      if (!h->tieneBuffFuego() && gestorSonido) {
        gestorSonido->detenerBuffFuego();
      }
    }

    double maxCamX = 10000.0 - 800.0;
    if (tieneBandera(BANDERA_EN_TIENDA) || tieneBandera(BANDERA_EN_PALACIO) ||
        tieneBandera(BANDERA_EN_IGLESIA)) {
      maxCamX = 1800.0 - 800.0;
    } else if (tieneBandera(BANDERA_EN_ZONA_PUERTA)) {
      maxCamX = arenaJefeX;
    }
    double camX = h->getPosX() - 250.0;
    if (camX < 0.0)
      camX = 0.0;
    if (camX > maxCamX)
      camX = maxCamX;
    if (camX != ultimaCamX) {
      ultimaCamX = camX;
      setSceneRect(camX, 0.0, 800.0, 600.0);
      actualizarPosicionHUD(camX);
    }
  }
}

void VistaJuego::entidadCreada(Entidad *ent) {
  if (!ent)
    return;
  for (const ObjetoGrafico *s : spritesActivos) {
    if (s && s->getEntidadAsociada() == ent)
      return;
  }

  const Entidad::ClaseEntidad clase = ent->getClaseEntidad();
  const bool esHeroe = (clase == Entidad::CLASE_HEROE);
  const bool esRey = (clase == Entidad::CLASE_REY);
  const bool esLlorente = (clase == Entidad::CLASE_LLORENTE);
  const Buff *buff =
      (clase == Entidad::CLASE_BUFF) ? static_cast<const Buff *>(ent) : nullptr;
  const Obstaculo *obs = (clase == Entidad::CLASE_OBSTACULO)
                             ? static_cast<const Obstaculo *>(ent)
                             : nullptr;

  QPixmap tex;
  int texFlyweightId = -1;
  if (esHeroe) {
    tex = texturas[1];
  } else if (esRey || esLlorente) {
    if (esRey && tieneTextura(26)) {
      tex = texturas[26];
    } else if (esLlorente && texturas[15].width() > 90) {
      tex = texturas[15];
    } else {
      texFlyweightId = 15;
    }
  } else if (obs && obs->getTipo() == Obstaculo::PROYECTIL_DIRIGIDO &&
             tieneTextura(30)) {
    tex = texturas[30];
  } else if (buff) {
    if (buff->getTipo() == 0) {
      tex = texturas[9];
    } else if (buff->getTipo() == 1) {
      tex = texturas[14];
    } else {
      tex = texturas[21];
    }
  } else if (obs && obs->getTipo() == Obstaculo::BOMBA_FLORERO) {
    tex = texturas[18];
  } else if (obs && obs->getTipo() == Obstaculo::PUERTA_TIENDA) {
    texFlyweightId = 16;
  } else if ((obs && (obs->getTipo() == Obstaculo::BALIN ||
                      obs->getTipo() == Obstaculo::BALIN_PARABOLICO)) &&
             tieneTextura(4)) {
    tex = texturas[4];
  } else if (obs && obs->getTipo() == Obstaculo::ENEMIGO) {
    tex = texturas[5];
  } else if (obs && obs->getTipo() == Obstaculo::PLATAFORMA) {
    texFlyweightId = 24;
  } else if (obs && obs->getTipo() == Obstaculo::CASTILLO) {
    int texId = 38 + (obs->getVariante() % 4);
    texFlyweightId = tieneTextura(texId) ? texId : 24;
  } else {
    int idObs = 31 + QRandomGenerator::global()->bounded(4);
    texFlyweightId = tieneTextura(idObs) ? idObs : 2;
  }

  ObjetoGrafico *item = new ObjetoGrafico(ent, tex);

  if (texFlyweightId >= 0 && tieneTextura(texFlyweightId)) {
    // Flyweight puro: escala directamente desde el QPixmap maestro sin copiar
    // píxeles
    item->configurarAnimacion(&texturas[texFlyweightId], 1, 1, 0, 0, 1.0,
                              false);
  } else if (esHeroe) {
    spriteHeroe = item;
    if (texturas[1].width() > 60) {
      item->configurarAnimacion(&texturas[1], 1, 17, 0, 16, 0.85, true);
    }
  } else if (esRey && tieneTextura(26)) {
    item->configurarAnimacion(&texturas[26], 1, 8, 0, 7, 0.85, true);
  } else if (esLlorente && texturas[15].width() > 90) {
    item->configurarAnimacion(&texturas[15], 1, 8, 0, 7, 0.80, true);
  } else if (obs && obs->getTipo() == Obstaculo::ENEMIGO &&
             texturas[5].width() > 60) {
    item->configurarAnimacion(&texturas[5], 1, 7, 0, 6, 0.70, true);
    item->setMirandoDerecha(obs->getVelX() > 0.0);
  }

  escena->addItem(item);
  spritesActivos.push_back(item);
}

void VistaJuego::entidadEliminada(Entidad *ent) {
  for (size_t i = 0; i < spritesActivos.size(); ++i) {
    ObjetoGrafico *item = spritesActivos[i];
    if (item && item->getEntidadAsociada() == ent) {
      if (item == spriteHeroe) {
        spriteHeroe = nullptr;
      }
      escena->removeItem(item);
      delete item;
      spritesActivos[i] = spritesActivos.back();
      spritesActivos.pop_back();
      return;
    }
  }
}

void VistaJuego::vidaCambiada(int vida) {
  setWindowTitle(QStringLiteral("Finn y el Florero de Llorente - Vidas: ") +
                 QString::number(vida));
  static const QPen penVida(Qt::black, 2);
  static const QBrush brushExtra(Qt::green);
  static const QBrush brushNormal(Qt::red);
  static const QBrush brushVacio(Qt::darkGray);

  while (static_cast<int>(hudVidas.size()) < vida) {
    QGraphicsRectItem *cuadroVida =
        escena->addRect(0, 0, 18, 18, penVida, brushExtra);
    cuadroVida->setZValue(100);
    hudVidas.push_back(cuadroVida);
  }
  for (int i = 0; i < static_cast<int>(hudVidas.size()); ++i) {
    if (i >= 4) {
      hudVidas[i]->setVisible(i < vida);
      if (i < vida)
        hudVidas[i]->setBrush(brushExtra);
    } else {
      hudVidas[i]->setVisible(true);
      hudVidas[i]->setBrush(i < vida ? brushNormal : brushVacio);
    }
  }
  if (escenario && escenario->getHeroe()) {
    double maxCamX =
        (tieneBandera(BANDERA_EN_PALACIO) || tieneBandera(BANDERA_EN_TIENDA) ||
         tieneBandera(BANDERA_EN_IGLESIA))
            ? (1800.0 - 800.0)
            : (10000.0 - 800.0);
    double camX = escenario->getHeroe()->getPosX() - 250.0;
    if (camX < 0.0)
      camX = 0.0;
    if (camX > maxCamX)
      camX = maxCamX;
    actualizarPosicionHUD(camX);
  }
}

void VistaJuego::jefeVidaCambiada(int vidaActual, int vidaMaxima) {
  if (!hudBarraJefeFondo || !hudBarraJefeRelleno)
    return;
  bool visible = (vidaActual > 0);
  hudBarraJefeFondo->setVisible(visible);
  hudBarraJefeRelleno->setVisible(visible);

  if (visible && vidaMaxima > 0) {
    double proporcion =
        static_cast<double>(vidaActual) / static_cast<double>(vidaMaxima);
    hudBarraJefeRelleno->setRect(0, 0, 220.0 * proporcion, 18);
  }
}

void VistaJuego::poderesCambiados(int totalPoderes) {
  static const QPen penPoder(Qt::black, 1);
  static const QBrush brushPoder(QColor(255, 85, 20));
  while (static_cast<int>(hudPoderes.size()) < totalPoderes) {
    QGraphicsRectItem *cuadroPoder =
        escena->addRect(0, 0, 14, 14, penPoder, brushPoder);
    cuadroPoder->setZValue(100);
    hudPoderes.push_back(cuadroPoder);
  }
  for (int i = 0; i < static_cast<int>(hudPoderes.size()); ++i) {
    hudPoderes[i]->setVisible(i < totalPoderes);
  }
  if (escenario && escenario->getHeroe()) {
    double maxCamX =
        tieneBandera(BANDERA_EN_IGLESIA) ? (1800.0 - 800.0) : (10000.0 - 800.0);
    double camX = escenario->getHeroe()->getPosX() - 250.0;
    if (camX < 0.0)
      camX = 0.0;
    if (camX > maxCamX)
      camX = maxCamX;
    actualizarPosicionHUD(camX);
  }
}

void VistaJuego::escudoUsosCambiados(int usosRestantes) {
  static const QPen penEscudo(Qt::black, 1);
  static const QBrush brushEscudo(QColor(255, 215, 0));
  while (static_cast<int>(hudEscudoJake.size()) < usosRestantes) {
    QGraphicsRectItem *cuadroEscudo =
        escena->addRect(0, 0, 14, 14, penEscudo, brushEscudo);
    cuadroEscudo->setZValue(100);
    hudEscudoJake.push_back(cuadroEscudo);
  }
  for (int i = 0; i < static_cast<int>(hudEscudoJake.size()); ++i) {
    hudEscudoJake[i]->setVisible(i < usosRestantes);
  }
  if (escenario && escenario->getHeroe()) {
    double maxCamX =
        tieneBandera(BANDERA_EN_IGLESIA) ? (1800.0 - 800.0) : (10000.0 - 800.0);
    double camX = escenario->getHeroe()->getPosX() - 250.0;
    if (camX < 0.0)
      camX = 0.0;
    if (camX > maxCamX)
      camX = maxCamX;
    actualizarPosicionHUD(camX);
  }
}

void VistaJuego::qteActualizado(int indiceLetra, double tiempoRestante,
                                bool activo) {
  if (!hudFondoQTE || !hudTextoQTE || !hudLetraQTE)
    return;

  if (activo && indiceLetra >= 0 && indiceLetra < 4) {
    // Actualizar el texto solo cuando cambia el segundo entero (1 Hz en vez de
    // 60 Hz)
    int segundos = static_cast<int>(tiempoRestante + 0.5);
    if (segundos != ultimaDecimaQTE) {
      ultimaDecimaQTE = segundos;
      hudTextoQTE->setPlainText(QString::number(segundos) +
                                QStringLiteral(" s"));
    }
    if (!hudFondoQTE->isVisible()) {
      hudFondoQTE->setVisible(true);
      actualizarPosicionHUD(sceneRect().left());
    }

    // Cambiar el frame solo cuando cambia el índice del sprite (0=G, 1=H, 2=J,
    // 3=K)
    if (indiceLetra != ultimoIndiceLetraQTE &&
        !letrasQTE[indiceLetra].isNull()) {
      hudLetraQTE->setPixmap(letrasQTE[indiceLetra]);
      ultimoIndiceLetraQTE = indiceLetra;
    }
    if (!hudLetraQTE->isVisible()) {
      hudLetraQTE->setVisible(true);
      actualizarPosicionHUD(sceneRect().left());
    }
  } else {
    if (hudFondoQTE->isVisible())
      hudFondoQTE->setVisible(false);
    if (hudLetraQTE->isVisible())
      hudLetraQTE->setVisible(false);
    ultimoIndiceLetraQTE = -1;
    ultimaDecimaQTE = -1;
  }
}

void VistaJuego::escenarioCambiado(bool enIglesia) {
  setBandera(BANDERA_EN_IGLESIA, enIglesia);

  // Ocultar obstáculos de la calle mientras Finn está dentro de la iglesia
  for (ObjetoGrafico *sprite : spritesActivos) {
    if (sprite && sprite->getEntidadAsociada() &&
        sprite->getEntidadAsociada()->getClaseEntidad() ==
            Entidad::CLASE_OBSTACULO) {
      sprite->setVisible(!enIglesia);
    }
  }

  escena->invalidate(escena->sceneRect(), QGraphicsScene::BackgroundLayer);
  viewport()->update();
}

void VistaJuego::zonaPuertaIniciada(double arenaX) {
  setBandera(BANDERA_EN_ZONA_PUERTA, true);
  arenaJefeX = arenaX;
  cargarTexturasJefe(nivelActual);

  if (hudFondoQTE)
    hudFondoQTE->setVisible(false);
  if (hudLetraQTE)
    hudLetraQTE->setVisible(false);
}

void VistaJuego::tiendaLlorenteIniciada() {
  setBandera(BANDERA_EN_ZONA_PUERTA, false);
  setBandera(BANDERA_EN_TIENDA, true);
  liberarTexturasCalle(1);

  if (gestorSonido) {
    gestorSonido->prepararEscenaJefe(1);
    gestorSonido->reproducirMusicaJefe(1);
  }

  static constexpr const char *const consejosLlorente[] = {
      "Consejo Jefe: El Escudo de Jake [P] te protege de los floreros y "
      "explosiones de Llorente."
      "Consejo jefe: El Buff de fuego hace mas daño  pero explota los floreros "
      "mas rapido y no te puedes defender"};
  mostrarConsejos(consejosLlorente, 1);

  ultimaCamX = 0.0;
  setSceneRect(0.0, 0.0, 800.0, 600.0);
  actualizarPosicionHUD(0.0);
  escena->invalidate(escena->sceneRect(), QGraphicsScene::BackgroundLayer);
  viewport()->update();
}

void VistaJuego::palacioReyIniciado() {
  setBandera(BANDERA_EN_ZONA_PUERTA, false);
  setBandera(BANDERA_EN_PALACIO, true);
  liberarTexturasCalle(2);

  if (gestorSonido) {
    gestorSonido->prepararEscenaJefe(2);
    gestorSonido->reproducirMusicaJefe(2);
  }

  static constexpr const char *const consejosRey[] = {
      "Consejo Jefe: El Escudo de Jake [P] te protege de la onda expansiva y "
      "los ataques dirigidos del Rey.",
      "Consejo Jefe: Tambien puedes cubrirte detras de los bloques para "
      "esquivar sus ataques dirigidos.",
      "Consejo Jefe: El Golpazo de Jake [O] devuelve los misiles del Rey; si "
      "uno choca contra el, le hara triple daño que un golpe de espada normal"};
  mostrarConsejos(consejosRey, 3);

  ultimaCamX = 0.0;
  setSceneRect(0.0, 0.0, 800.0, 600.0);
  actualizarPosicionHUD(0.0);
  escena->invalidate(escena->sceneRect(), QGraphicsScene::BackgroundLayer);
  viewport()->update();
}

void VistaJuego::ondaExpansivaActualizada(bool activa, double x, double y,
                                          double radio) {
  if (!efectoOndaRey)
    return;
  if (activa) {
    efectoOndaRey->setRect(x - radio, y - radio, radio * 2.0, radio * 2.0);
    efectoOndaRey->setVisible(true);
  } else {
    efectoOndaRey->setVisible(false);
  }
}

void VistaJuego::golpazoActivado(double x, double y, double radioMax) {
  if (!efectoGolpazo)
    return;
  golpazoX = x;
  golpazoY = y;
  golpazoRadio = 24.0;
  golpazoRadioMax = radioMax;
  efectoGolpazo->setRect(x - golpazoRadio, y - golpazoRadio, golpazoRadio * 2.0,
                         golpazoRadio * 2.0);
  efectoGolpazo->setVisible(true);
}

void VistaJuego::nivelCompletado(int nivel) {
  QString rutaBase = resolverRutaSprites();
  if (nivel == 1 && texturas[35].isNull()) {
    texturas[35] = QPixmap(rutaBase + "/normalizados/finn_ganar_llorente.png");
  } else if (nivel == 2 && texturas[36].isNull()) {
    texturas[36] = QPixmap(rutaBase + "/normalizados/finn_ganar_rey.png");
  }
  if (texturas[43].isNull()) {
    texturas[43] = QPixmap(rutaBase + "/normalizados/win.png");
  }
  if (!hudWin)
    return;
  hudWin->setPixmap(texturas[43]);
  hudWin->setVisible(true);
  actualizarPosicionHUD(sceneRect().left());
}

void VistaJuego::nivelIniciado(int nivel) {
  nivelActual = nivel;
  estadoBanderas &=
      static_cast<unsigned char>(BANDERA_TECLA_IZQ | BANDERA_TECLA_DER);
  ultimaCamX = -1.0;
  ultimaDecimaQTE = -1;

  cargarTexturasNivel(nivel);

  if (gestorSonido) {
    gestorSonido->prepararEscenaNivel(nivel);
    gestorSonido->reproducirMusicaNivel(nivel);
  }

  if (hudWin) {
    hudWin->setVisible(false);
    hudWin->setPixmap(QPixmap());
  }
  if (hudFondoQTE)
    hudFondoQTE->setVisible(false);
  if (hudLetraQTE)
    hudLetraQTE->setVisible(false);
  ultimoIndiceLetraQTE = -1;
  ultimaDecimaQTE = -1;

  if (nivel == 1) {
    static constexpr const char *const consejosNivel1[] = {
        "Consejo: Muevete con [A]/[D] o Flechas [Izq]/[Der]. Salta con "
        "[W]/[Arriba] y agachate con [S]/[Abajo].",
        "Consejo: Presiona [Espacio] para atacar con la espada a los enemigos.",
        "Consejo: Para entrar a las iglesias y conseguir buff acierta el combo "
        "de letras entre (GHJK).",
        "Consejo: El Escudo de Jake [P] te defiende de enemigos y proyectiles; "
        "el Buff de Fuego [O] destruye la mayoria de elementos a su paso."};
    mostrarConsejos(consejosNivel1, 4);
  } else if (nivel == 2) {
    static constexpr const char *const consejosNivel2[] = {
        "Consejo Nivel 2: Salta entre los castillos y manten [W] o en el aire "
        "para usar el Paracaidas de Jake. Si caes al suelo pierdes!",
        "Consejo Jefe: En el palacio, el Escudo de Jake [P] esquiva la onda "
        "expansiva y los ataques del Rey."};
    mostrarConsejos(consejosNivel2, 2);
  }

  setSceneRect(0.0, 0.0, 800.0, 600.0);
  actualizarPosicionHUD(0.0);
  escena->invalidate(escena->sceneRect(), QGraphicsScene::BackgroundLayer);
  viewport()->update();
}

#include "GestorSonido.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QUrl>

static QString resolverRutaAudios() {
  QString local = QCoreApplication::applicationDirPath() + "/Audios";
  return QDir(local).exists() ? local : QString(RUTA_AUDIOS);
}

GestorSonido::GestorSonido(QObject *parent)
    : QObject(parent), rutaBase(resolverRutaAudios()),
      reproductorMusica(new QMediaPlayer(this)),
      salidaMusica(new QAudioOutput(this)), indicePoolMP3(0) {
  // Música de fondo muy baja para no tapar los efectos (escala lineal en Qt6)
  salidaMusica->setVolume(0.03f);
  reproductorMusica->setAudioOutput(salidaMusica);
  reproductorMusica->setLoops(QMediaPlayer::Infinite);
  connect(reproductorMusica, &QMediaPlayer::playbackStateChanged, this,
          [this](QMediaPlayer::PlaybackState state) {
            if (state == QMediaPlayer::PlayingState) {
              salidaMusica->setVolume(0.03f);
            }
          });

  ajustarCanalesMP3(2);

  // Solo los efectos globales permanecen siempre en RAM
  configurarWav(sfxEspada, "8bit-Espada.wav", 0.70);
  configurarWav(sfxEscudo, "8bit-Giro_Escudo.wav", 0.75);
}

void GestorSonido::precargarSfxEnRAM(const QString &nombreArchivo) {
  if (cacheSfxRAM.contains(nombreArchivo))
    return;
  QFile archivo(rutaBase + "/" + nombreArchivo);
  if (archivo.open(QIODevice::ReadOnly)) {
    cacheSfxRAM.insert(nombreArchivo, archivo.readAll());
  }
}

void GestorSonido::liberarCanalesMP3() {
  for (size_t i = 0; i < poolMP3.size(); ++i) {
    poolMP3[i]->stop();
    poolMP3[i]->setSourceDevice(nullptr);
    buffersMP3[i]->close();
    fuenteActualMP3[i].clear();
  }
}

void GestorSonido::ajustarCanalesMP3(size_t cantidad) {
  while (poolMP3.size() < cantidad) {
    auto *salida = new QAudioOutput(this);
    salida->setVolume(0.80f);
    auto *player = new QMediaPlayer(this);
    auto *buffer = new QBuffer(this);
    player->setAudioOutput(salida);
    salidasMP3.push_back(salida);
    buffersMP3.push_back(buffer);
    fuenteActualMP3.emplace_back();
    poolMP3.push_back(player);
  }
  while (poolMP3.size() > cantidad) {
    QMediaPlayer *player = poolMP3.back();
    QAudioOutput *salida = salidasMP3.back();
    QBuffer *buffer = buffersMP3.back();
    poolMP3.pop_back();
    salidasMP3.pop_back();
    buffersMP3.pop_back();
    fuenteActualMP3.pop_back();
    player->stop();
    player->setSourceDevice(nullptr);
    buffer->close();
    player->deleteLater();
    salida->deleteLater();
    buffer->deleteLater();
  }
  if (!poolMP3.empty()) {
    indicePoolMP3 %= poolMP3.size();
  } else {
    indicePoolMP3 = 0;
  }
}

void GestorSonido::configurarWav(QSoundEffect &efecto,
                                 const QString &nombreArchivo, qreal volumen) {
  QString rutaCompleta = rutaBase + "/" + nombreArchivo;
  if (QFile::exists(rutaCompleta)) {
    efecto.setSource(QUrl::fromLocalFile(rutaCompleta));
    efecto.setVolume(volumen);
  }
}

void GestorSonido::liberarWav(QSoundEffect &efecto) {
  if (efecto.isPlaying()) {
    efecto.stop();
  }
  if (!efecto.source().isEmpty()) {
    efecto.setSource(QUrl());
  }
}

void GestorSonido::prepararEscenaNivel(int nivel) {
  // Nivel 2 habilita 7 canales SFX en RAM para 3 balines + 3 golpes + 1 poder
  liberarCanalesMP3();
  ajustarCanalesMP3(nivel == 2 ? 7 : 2);
  precargarSfxEnRAM("Herido.mp3");
  precargarSfxEnRAM("poder.mp3");
  precargarSfxEnRAM("Vida.mp3");
  if (nivel == 2) {
    cacheSfxRAM.remove("Explosion de florero.mp3");
    precargarSfxEnRAM("Canon.mp3");
    precargarSfxEnRAM("Golpazo.mp3");
  } else {
    cacheSfxRAM.remove("Canon.mp3");
    cacheSfxRAM.remove("Golpazo.mp3");
  }

  // Libera sonidos de jefe
  liberarWav(sfxSaltoRey);
  liberarWav(sfxExpansionRey);

  // Solo carga los efectos del nivel actual
  if (nivel == 1) {
    configurarWav(sfxEspadaFuego, "8bit-Espada de fuego.wav", 0.75);
    configurarWav(sfxPoof, "8bit-poof.wav", 0.70);
  } else {
    liberarWav(sfxEspadaFuego);
    liberarWav(sfxPoof);
  }

  // Efectos de iglesias (presentes en ambos niveles)
  configurarWav(sfxCombo2, "Combo2.wav", 0.85);
  configurarWav(sfxCombo3, "Combo3.wav", 0.85);
  configurarWav(sfxCombo4, "Combo4.wav", 0.85);
  configurarWav(sfxCombo5, "Combo5.wav", 0.85);
  configurarWav(sfxIglesia, "Iglesia.wav", 0.90);
}

void GestorSonido::prepararEscenaJefe(int nivel) {
  liberarCanalesMP3();
  ajustarCanalesMP3(nivel == 2 ? 7 : 2);
  precargarSfxEnRAM("Herido.mp3");
  if (nivel == 1) {
    cacheSfxRAM.remove("Canon.mp3");
    cacheSfxRAM.remove("Golpazo.mp3");
    precargarSfxEnRAM("Explosion de florero.mp3");
  } else {
    cacheSfxRAM.remove("Explosion de florero.mp3");
    cacheSfxRAM.remove("Canon.mp3");
    precargarSfxEnRAM("Golpazo.mp3");
  }

  // Libera los efectos de calle/iglesia que no se usan contra el jefe
  liberarWav(sfxPoof);
  liberarWav(sfxCombo2);
  liberarWav(sfxCombo3);
  liberarWav(sfxCombo4);
  liberarWav(sfxCombo5);
  liberarWav(sfxIglesia);

  if (nivel == 2) {
    liberarWav(sfxEspadaFuego);
    configurarWav(sfxSaltoRey, "8bit-Salto_rey.wav", 0.75);
    configurarWav(sfxExpansionRey, "8bit-Expansion de rey.wav", 0.80);
  } else {
    liberarWav(sfxSaltoRey);
    liberarWav(sfxExpansionRey);
  }
}

void GestorSonido::reproducirMP3(const QString &nombreArchivo, qreal volumen) {
  if (poolMP3.empty())
    return;

  auto it = cacheSfxRAM.constFind(nombreArchivo);
  if (it == cacheSfxRAM.constEnd()) {
    precargarSfxEnRAM(nombreArchivo);
    it = cacheSfxRAM.constFind(nombreArchivo);
    if (it == cacheSfxRAM.constEnd())
      return;
  }

  // Priorizar un canal libre que ya tenga precargada esta misma fuente (rebobinado sin reconstruir pipeline)
  size_t elegido = indicePoolMP3;
  bool encontradoLibre = false;
  for (size_t offset = 0; offset < poolMP3.size(); ++offset) {
    size_t idx = (indicePoolMP3 + offset) % poolMP3.size();
    if (poolMP3[idx]->playbackState() != QMediaPlayer::PlayingState) {
      if (fuenteActualMP3[idx] == nombreArchivo) {
        elegido = idx;
        encontradoLibre = true;
        break;
      }
      if (!encontradoLibre) {
        elegido = idx;
        encontradoLibre = true;
      }
    }
  }
  QMediaPlayer *player = poolMP3[elegido];
  QAudioOutput *salida = salidasMP3[elegido];
  QBuffer *buffer = buffersMP3[elegido];
  indicePoolMP3 = (elegido + 1) % poolMP3.size();

  salida->setVolume(static_cast<float>(volumen));
  if (fuenteActualMP3[elegido] == nombreArchivo && player->sourceDevice() == buffer) {
    player->setPosition(0);
    player->play();
    return;
  }

  player->stop();
  player->setSourceDevice(nullptr);
  buffer->close();
  buffer->setData(it.value());
  buffer->open(QIODevice::ReadOnly);
  fuenteActualMP3[elegido] = nombreArchivo;
  player->setSourceDevice(buffer, QUrl(nombreArchivo));
  player->play();
}

void GestorSonido::reproducirEspada(bool conFuego) {
  if (conFuego) {
    if (!sfxEspadaFuego.source().isEmpty() && !sfxEspadaFuego.isPlaying()) {
      sfxEspadaFuego.setLoopCount(1);
      sfxEspadaFuego.play();
    }
  } else {
    if (!sfxEspada.source().isEmpty()) {
      sfxEspada.play();
    }
  }
}

void GestorSonido::reproducirBuffFuego(int nivel) {
  if (nivel == 2) {
    reproducirMP3("Golpazo.mp3", 0.85);
  } else if (!sfxEspadaFuego.source().isEmpty()) {
    sfxEspadaFuego.setLoopCount(QSoundEffect::Infinite);
    sfxEspadaFuego.play();
  }
}

void GestorSonido::detenerBuffFuego() {
  if (!sfxEspadaFuego.isPlaying())
    return;
  sfxEspadaFuego.stop();
  sfxEspadaFuego.setLoopCount(1);
}

void GestorSonido::reproducirEscudo() {
  if (!sfxEscudo.source().isEmpty()) {
    sfxEscudo.play();
  }
}

void GestorSonido::reproducirPoof() {
  if (!sfxPoof.source().isEmpty()) {
    sfxPoof.play();
  }
}

void GestorSonido::reproducirSaltoRey() {
  if (!sfxSaltoRey.source().isEmpty()) {
    sfxSaltoRey.play();
  }
}

void GestorSonido::reproducirExpansionRey() {
  if (!sfxExpansionRey.source().isEmpty()) {
    sfxExpansionRey.play();
  }
}

void GestorSonido::reproducirHerido() { reproducirMP3("Herido.mp3", 0.85); }

void GestorSonido::reproducirMuerte() {
  reproducirMP3("Muerte heroes.mp3", 0.85);
}

void GestorSonido::reproducirExplosionFlorero() {
  reproducirMP3("Explosion de florero.mp3", 0.80);
}

void GestorSonido::reproducirCanon() {
  reproducirMP3("Canon.mp3", 0.80);
}

void GestorSonido::reproducirVictoria(int nivel) {
  if (nivel == 2) {
    reproducirMP3("8bit-victoriafinal.mp3", 0.85);
  } else {
    reproducirMP3("Ganar_final.mp3", 0.85);
  }
}

void GestorSonido::reproducirComboPaso(int paso) {
  // Reproduce un único fragmento WAV según el orden de aciertos del combo:
  // 1er acierto -> Combo2.wav
  // 2do acierto -> Combo3.wav
  // 3er acierto -> Combo4.wav
  // 4to acierto (si el combo tuviera más pasos) -> Combo5.wav
  switch (paso) {
  case 1:
    if (!sfxCombo2.source().isEmpty())
      sfxCombo2.play();
    break;
  case 2:
    if (!sfxCombo3.source().isEmpty())
      sfxCombo3.play();
    break;
  case 3:
    if (!sfxCombo4.source().isEmpty())
      sfxCombo4.play();
    break;
  case 4:
    if (!sfxCombo5.source().isEmpty())
      sfxCombo5.play();
    break;
  default:
    break;
  }
}

void GestorSonido::reproducirIglesia() {
  if (!sfxIglesia.source().isEmpty()) {
    sfxIglesia.play();
  }
}

void GestorSonido::reproducirPoderRecogido() {
  reproducirMP3("poder.mp3", 0.40);
}

void GestorSonido::reproducirVidaRecogida() { reproducirMP3("Vida.mp3", 0.40); }

void GestorSonido::reproducirMusicaArchivo(const QString &nombreArchivo) {
  QString rutaCompleta = rutaBase + "/" + nombreArchivo;
  if (!QFile::exists(rutaCompleta))
    return;

  QUrl nuevaFuente = QUrl::fromLocalFile(rutaCompleta);
  if (reproductorMusica->source() == nuevaFuente &&
      reproductorMusica->playbackState() == QMediaPlayer::PlayingState) {
    return;
  }

  reproductorMusica->stop();
  reproductorMusica->setSource(nuevaFuente);
  reproductorMusica->setLoops(QMediaPlayer::Infinite);
  salidaMusica->setVolume(0.03f);
  reproductorMusica->play();
}

void GestorSonido::reproducirMusicaMenu() {
  reproducirMusicaArchivo("Backgroung1.mp3");
}

void GestorSonido::reproducirMusicaNivel(int nivel) {
  if (nivel == 2) {
    reproducirMusicaArchivo("Nivel2.mp3");
  } else {
    reproducirMusicaArchivo("Nivel1.mp3");
  }
}

void GestorSonido::reproducirMusicaJefe(int nivel) {
  if (nivel == 2) {
    reproducirMusicaArchivo("Backgroundrey.mp3");
  } else {
    reproducirMusicaArchivo("Llorente.mp3");
  }
}

void GestorSonido::detenerMusica() {
  if (reproductorMusica->playbackState() != QMediaPlayer::StoppedState) {
    reproductorMusica->stop();
  }
}

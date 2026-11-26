#ifndef GESTORSONIDO_H
#define GESTORSONIDO_H

#include <QAudioOutput>
#include <QBuffer>
#include <QByteArray>
#include <QHash>
#include <QMediaPlayer>
#include <QObject>
#include <QSoundEffect>
#include <QString>
#include <vector>

using namespace std;

class GestorSonido : public QObject {
    Q_OBJECT

private:
    QString rutaBase;

    // Efectos WAV de baja latencia (QSoundEffect)
    QSoundEffect sfxEspada;
    QSoundEffect sfxEspadaFuego;
    QSoundEffect sfxEscudo;
    QSoundEffect sfxPoof;
    QSoundEffect sfxSaltoRey;
    QSoundEffect sfxExpansionRey;
    QSoundEffect sfxCombo2;
    QSoundEffect sfxCombo3;
    QSoundEffect sfxCombo4;
    QSoundEffect sfxCombo5;
    QSoundEffect sfxIglesia;

    // Reproductor de música de fondo en bucle (80% más baja que los SFX)
    QMediaPlayer* reproductorMusica;
    QAudioOutput* salidaMusica;

    // Pool de canales SFX cargados en RAM (QBuffer sobre QByteArray)
    vector<QMediaPlayer*> poolMP3;
    vector<QAudioOutput*> salidasMP3;
    vector<QBuffer*> buffersMP3;
    vector<QString> fuenteActualMP3;
    QHash<QString, QByteArray> cacheSfxRAM;
    size_t indicePoolMP3;

    void configurarWav(QSoundEffect& efecto, const QString& nombreArchivo, qreal volumen = 0.75);
    void liberarWav(QSoundEffect& efecto);
    void precargarSfxEnRAM(const QString& nombreArchivo);
    void liberarCanalesMP3();
    void ajustarCanalesMP3(size_t cantidad);
    void reproducirMP3(const QString& nombreArchivo, qreal volumen = 0.8);
    void reproducirMusicaArchivo(const QString& nombreArchivo);

public:
    explicit GestorSonido(QObject* parent = nullptr);
    ~GestorSonido() override = default;

public slots:
    void prepararEscenaNivel(int nivel);
    void prepararEscenaJefe(int nivel);
    void reproducirEspada(bool conFuego = false);
    void reproducirBuffFuego(int nivel = 1);
    void detenerBuffFuego();
    void reproducirEscudo();
    void reproducirPoof();
    void reproducirSaltoRey();
    void reproducirExpansionRey();
    void reproducirHerido();
    void reproducirMuerte();
    void reproducirExplosionFlorero();
    void reproducirCanon();
    void reproducirVictoria(int nivel);
    void reproducirComboPaso(int paso);
    void reproducirIglesia();
    void reproducirPoderRecogido();
    void reproducirVidaRecogida();
    void reproducirMusicaMenu();
    void reproducirMusicaNivel(int nivel);
    void reproducirMusicaJefe(int nivel);
    void detenerMusica();
};

#endif // GESTORSONIDO_H

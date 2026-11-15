#ifndef OBJETOGRAFICO_H
#define OBJETOGRAFICO_H

#include <QGraphicsPixmapItem>
#include <QPainter>
#include <QRect>
#include "Entidad.h"

class ObjetoGrafico : public QGraphicsPixmapItem {
private:
    const Entidad* entidadAsociada;

    // Sistema de animación Flyweight (sin duplicar píxeles en el Heap)
    const QPixmap* sheetMaestro;
    QRect rectFuente;
    int filas;
    int columnas;
    int frameInicio;
    int frameFin;
    int frameActual;
    enum BanderaSprite : unsigned char {
        BANDERA_EN_BUCLE       = 1u << 0,
        BANDERA_MIRANDO_DER    = 1u << 1
    };

    float duracionTotal;
    float tiempoAcumulado;
    unsigned char estadoBanderas;

    bool tieneBandera(BanderaSprite b) const { return (estadoBanderas & b) != 0; }
    void setBandera(BanderaSprite b, bool activo) {
        if (activo) {
            estadoBanderas |= b;
        } else {
            estadoBanderas &= static_cast<unsigned char>(~b);
        }
    }

    void actualizarRectFuente();

public:
    ObjetoGrafico(const Entidad* entidad, const QPixmap& tex, QGraphicsItem* parent = nullptr);

    void setTextura(const QPixmap& nuevaTextura);
    void sincronizar();

    // Configura una secuencia animada sobre una hoja maestra compartida
    void configurarAnimacion(const QPixmap* sheet, int filas, int columnas,
                             int frameInicio, int frameFin,
                             double duracionTotal, bool enBucle);
    void actualizarAnimacion(double dt);
    void reiniciarAnimacion();
    void setMirandoDerecha(bool derecha);
    int getFrameActual() const { return frameActual; }
    bool animacionTerminada() const { return !tieneBandera(BANDERA_EN_BUCLE) && frameActual >= frameFin; }

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

    const Entidad* getEntidadAsociada() const { return entidadAsociada; }
};

#endif // OBJETOGRAFICO_H

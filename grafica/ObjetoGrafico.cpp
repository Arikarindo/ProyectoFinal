#include "ObjetoGrafico.h"
#include "Heroe.h"

ObjetoGrafico::ObjetoGrafico(const Entidad* entidad, const QPixmap& tex, QGraphicsItem* parent)
    : QGraphicsPixmapItem(tex, parent),
      entidadAsociada(entidad),
      sheetMaestro(nullptr),
      filas(1),
      columnas(1),
      frameInicio(0),
      frameFin(0),
      frameActual(0),
      duracionTotal(1.0f),
      tiempoAcumulado(0.0f),
      estadoBanderas(BANDERA_EN_BUCLE | BANDERA_MIRANDO_DER) {
    sincronizar();
}

void ObjetoGrafico::setTextura(const QPixmap& nuevaTextura) {
    sheetMaestro = nullptr;
    setPixmap(nuevaTextura);
}

void ObjetoGrafico::sincronizar() {
    if (!entidadAsociada || !entidadAsociada->estaActiva()) return;
    const double nx = entidadAsociada->getPosX();
    const double ny = entidadAsociada->getPosY();
    if (x() != nx || y() != ny) {
        setPos(nx, ny);
    }
}

void ObjetoGrafico::configurarAnimacion(const QPixmap* sheet, int filas, int columnas,
                                        int frameInicio, int frameFin,
                                        double duracionTotal, bool enBucle) {
    if (!sheet || sheet->isNull() || filas <= 0 || columnas <= 0) return;

    // Si ya tiene exactamente esta misma animación configurada, no reinicia el ciclo
    if (this->sheetMaestro == sheet &&
        this->frameInicio == frameInicio &&
        this->frameFin == frameFin &&
        this->filas == filas &&
        this->columnas == columnas) {
        return;
    }

    this->sheetMaestro = sheet;
    this->filas = filas;
    this->columnas = columnas;
    this->frameInicio = frameInicio;
    this->frameFin = frameFin;
    this->duracionTotal = static_cast<float>((duracionTotal > 0.0) ? duracionTotal : 0.1);
    setBandera(BANDERA_EN_BUCLE, enBucle);
    this->frameActual = frameInicio;
    this->tiempoAcumulado = 0.0;

    actualizarRectFuente();
    update();
}

void ObjetoGrafico::actualizarAnimacion(double dt) {
    if (!sheetMaestro || frameFin <= frameInicio) return;

    int cantidadFrames = (frameFin - frameInicio) + 1;
    double dtFrame = duracionTotal / cantidadFrames;
    int framePrevio = frameActual;

    tiempoAcumulado += dt;
    while (tiempoAcumulado >= dtFrame) {
        tiempoAcumulado -= dtFrame;
        frameActual++;
        if (frameActual > frameFin) {
            if (tieneBandera(BANDERA_EN_BUCLE)) {
                frameActual = frameInicio;
            } else {
                frameActual = frameFin;
                tiempoAcumulado = 0.0;
                break;
            }
        }
    }

    if (frameActual != framePrevio) {
        actualizarRectFuente();
        update();
    }
}

void ObjetoGrafico::reiniciarAnimacion() {
    if (frameActual != frameInicio || tiempoAcumulado != 0.0) {
        frameActual = frameInicio;
        tiempoAcumulado = 0.0;
        actualizarRectFuente();
        update();
    }
}

void ObjetoGrafico::setMirandoDerecha(bool derecha) {
    if (tieneBandera(BANDERA_MIRANDO_DER) != derecha) {
        setBandera(BANDERA_MIRANDO_DER, derecha);
        update();
    }
}

void ObjetoGrafico::actualizarRectFuente() {
    if (!sheetMaestro || columnas <= 0 || filas <= 0) return;

    int anchoFrame = sheetMaestro->width() / columnas;
    int altoFrame = sheetMaestro->height() / filas;

    int col = frameActual % columnas;
    int fila = frameActual / columnas;

    prepareGeometryChange();
    rectFuente = QRect(col * anchoFrame, fila * altoFrame, anchoFrame, altoFrame);
}

QRectF ObjetoGrafico::boundingRect() const {
    if (sheetMaestro && entidadAsociada) {
        double w = entidadAsociada->getAncho();
        double h = entidadAsociada->getAlto();
        bool esHeroe = (entidadAsociada->getClaseEntidad() == Entidad::CLASE_HEROE);
        if (esHeroe && (rectFuente.width() > 48 || rectFuente.height() > 52)) {
            double anchoVisual = w * (static_cast<double>(rectFuente.width()) / 48.0);
            double altoVisual = h * (static_cast<double>(rectFuente.height()) / 52.0);
            double offsetX = (w - anchoVisual) * 0.5;
            double offsetY = h - altoVisual; // Pies anclados en el suelo
            return QRectF(offsetX, offsetY, anchoVisual, altoVisual);
        }
        return QRectF(0.0, 0.0, w, h);
    }
    return QGraphicsPixmapItem::boundingRect();
}

void ObjetoGrafico::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) {
    if (sheetMaestro && !sheetMaestro->isNull() && !rectFuente.isNull()) {
        QRectF destino = boundingRect();
        painter->save();
        // Pixel art nítido sin desenfoque al escalar al tamaño de la entidad
        painter->setRenderHint(QPainter::SmoothPixmapTransform, false);

        if (!tieneBandera(BANDERA_MIRANDO_DER)) {
            double centroX = destino.left() + destino.width() * 0.5;
            painter->translate(centroX * 2.0, 0.0);
            painter->scale(-1.0, 1.0);
        }

        painter->drawPixmap(destino, *sheetMaestro, QRectF(rectFuente));
        painter->restore();
        return;
    }

  QGraphicsPixmapItem::paint(painter, option, widget);
}

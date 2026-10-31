#ifndef ENTIDAD_H
#define ENTIDAD_H

class Entidad {
public:
    enum ClaseEntidad : unsigned char {
        CLASE_HEROE     = 0,
        CLASE_OBSTACULO = 1,
        CLASE_BUFF      = 2,
        CLASE_LLORENTE  = 3,
        CLASE_REY       = 4
    };

protected:
    double posX;
    double posY;
    double velX;
    double velY;
    int ancho;
    int alto;
    bool activa;
    ClaseEntidad claseEntidad;

public:
    Entidad(double x, double y, int w, int h, ClaseEntidad clase = CLASE_OBSTACULO)
        : posX(x), posY(y), velX(0.0), velY(0.0), ancho(w), alto(h),
          activa(true), claseEntidad(clase) {}

    virtual ~Entidad() = default;

    virtual void actualizar(double dt) = 0;

    double getPosX() const { return posX; }
    double getPosY() const { return posY; }
    double getVelX() const { return velX; }
    double getVelY() const { return velY; }
    int getAncho() const { return ancho; }
    int getAlto() const { return alto; }

    void setPos(double x, double y) {
        posX = x;
        posY = y;
    }

    void setVel(double vx, double vy) {
        velX = vx;
        velY = vy;
    }

    bool estaActiva() const { return activa; }
    void setActiva(bool estado) { activa = estado; }
    ClaseEntidad getClaseEntidad() const { return claseEntidad; }
};

#endif // ENTIDAD_H


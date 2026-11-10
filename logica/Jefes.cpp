#include "Jefes.h"
#include <cmath>

// ==================== LLORENTE (PRIMER JEFE) ====================

// Vida = 24: muere con 8 golpes de espada con E (3 daño c/u) o 4 activaciones de Buff Fuego con O (6 daño c/u)
Llorente::Llorente(double x, double y, bool dificil)
    : Villano(x, y, 24, 70, 90),
      objetivoX(x - 300.0),
      florerosCargados(3),
      contadorLanzamientos(0),
      tiempoAccion(0.0f),
      cooldownAtaque(dificil ? 1.0f : 1.5f),
      tiempoVulnerable(0.0f),
      modoDificil(dificil) {
    claseEntidad = CLASE_LLORENTE;
    ataquesPendientes.reserve(4);
    // Matriz de adyacencia 4x4 (Condición x Acción) con pesos y bitmasking
    configurarCelda(COND_LEJOS, ACC_ACERCARSE, 8, true);
    configurarCelda(COND_LEJOS, ACC_ATACAR, 6, true);
    configurarCelda(COND_LEJOS, ACC_ESPECIAL, 4, true);
    configurarCelda(COND_LEJOS, ACC_RETROCEDER, 2, true);

    configurarCelda(COND_CERCA, ACC_RETROCEDER, 8, true);
    configurarCelda(COND_CERCA, ACC_ATACAR, 6, true);
    configurarCelda(COND_CERCA, ACC_ESPECIAL, 5, true);
    configurarCelda(COND_CERCA, ACC_ACERCARSE, 1, false);

    configurarCelda(COND_ESCUDO, ACC_RETROCEDER, 7, true);
    configurarCelda(COND_ESCUDO, ACC_ESPECIAL, 7, true);
    configurarCelda(COND_ESCUDO, ACC_ATACAR, 4, true);
    configurarCelda(COND_ESCUDO, ACC_ACERCARSE, 1, false);

    configurarCelda(COND_GOLPEADO, ACC_RETROCEDER, 9, true);
    configurarCelda(COND_GOLPEADO, ACC_ESPECIAL, 6, true);
    configurarCelda(COND_GOLPEADO, ACC_ATACAR, 4, true);
    configurarCelda(COND_GOLPEADO, ACC_ACERCARSE, 1, false);
}

void Llorente::percibir(Heroe* h) {
    if (!h) return;
    objetivoX = h->getPosX();
    double absDist = abs(objetivoX - posX);
    if (h->tieneEscudoJake()) {
        condicionActual = COND_ESCUDO;
    } else if (absDist < 220.0) {
        condicionActual = COND_CERCA;
    } else if (absDist > 420.0) {
        condicionActual = COND_LEJOS;
    } else {
        condicionActual = COND_LEJOS;
    }
}

void Llorente::actuar(double dt) {
    tiempoAccion += dt;

    // Si está vulnerable (recargando), se detiene 3 segundos
    if (vulnerable) {
        velX = 0.0;
        tiempoVulnerable -= dt;
        if (tiempoVulnerable <= 0.0) {
            tiempoVulnerable = 0.0;
            vulnerable = false;
            florerosCargados = 3;
            cooldownAtaque = 1.2;
        }
        return;
    }

    // Decisión basada en la matriz de adyacencia (bitmasking)
    double distX = objetivoX - posX;
    double absDist = abs(distX);
    int accion = elegirMejorAccion(condicionActual);
    marcarUltimaAccion(condicionActual, accion);

    int pesoRetroceder = getPesoCelda(COND_CERCA, ACC_RETROCEDER);
    double distMinima = (pesoRetroceder >= 10) ? 240.0 : 180.0;

    if (accion == ACC_ACERCARSE || absDist > 420.0) {
        velX = (distX > 0.0) ? 160.0 : -160.0;
    } else if (accion == ACC_RETROCEDER || absDist < distMinima) {
        velX = (distX > 0.0) ? -190.0 : 190.0;
    } else {
        velX = (sin(tiempoAccion * 2.2) >= 0.0) ? 115.0 : -115.0;
    }

    // Limitar dentro de la Tienda de Llorente [60, 1740 - ancho] sin rebotar contra la pared
    if (posX <= 60.0 && velX < 0.0) {
        posX = 60.0;
        velX = 0.0;
    } else if (posX >= 1740.0 - ancho && velX > 0.0) {
        posX = 1740.0 - ancho;
        velX = 0.0;
    }

    // Ciclo de lanzamiento de floreros / bombas
    cooldownAtaque -= dt;
    if (cooldownAtaque <= 0.0) {
        if (florerosCargados > 0) {
            lanzarFlorero();
            if (accion == ACC_ESPECIAL && contadorLanzamientos % 2 == 0) {
                lanzarLluviaDelCielo();
            }
            cooldownAtaque = modoDificil ? 1.25f : 1.9f;
        } else {
            vulnerable = true;
            tiempoVulnerable = 3.0; // 3 segundos de debilidad
        }
    }
}

void Llorente::aprender(int ev) {
    if (ev == 1) {
        // Finn golpeó a Llorente: penaliza la última acción y refuerza retroceder
        registrarResultadoUltima(condicionActual, false);
        ajustarPesoCelda(COND_CERCA, ACC_RETROCEDER, 2);
        ajustarPesoCelda(COND_GOLPEADO, ACC_RETROCEDER, 2);
    } else if (ev == 3) {
        // Finn activó Escudo de Jake: prioriza ataque especial desde arriba y retroceso
        ajustarPesoCelda(COND_ESCUDO, ACC_ESPECIAL, 2);
        ajustarPesoCelda(COND_ESCUDO, ACC_RETROCEDER, 1);
    } else if (ev == 4) {
        // Ataque de Llorente impactó a Finn: refuerza esa arista en la matriz
        registrarResultadoUltima(condicionActual, true);
    }
}

void Llorente::actualizar(double dt) {
    actuar(dt);
}

void Llorente::lanzarFlorero() {
    if (florerosCargados <= 0) return;
    florerosCargados--;
    contadorLanzamientos++;

    double dir = (objetivoX >= posX) ? 1.0 : -1.0;
    double dist = abs(objetivoX - posX);
    // Mayor rango de disparo: hasta 620 px/s para cruzar toda la tienda
    double rapidezBase = min(620.0, max(180.0, dist * 0.90));

    double origenX = posX + ancho * 0.5 - 18.0;
    double origenY = posY + 15.0;

    // Lanza 3 bombas de florero al tiempo en abanico (corta, media y larga)
    ataquesPendientes.push_back({origenX, origenY, dir * (rapidezBase * 0.70), -300.0});
    ataquesPendientes.push_back({origenX, origenY, dir * rapidezBase, -410.0});
    ataquesPendientes.push_back({origenX, origenY, dir * min(680.0, rapidezBase * 1.30), -490.0});

    // Cada 4 lanzamientos hace caer floreros del cielo
    if (contadorLanzamientos % 4 == 0) {
        lanzarLluviaDelCielo();
    }
}

void Llorente::lanzarLluviaDelCielo() {
    // 1 florero cayendo desde el cielo sobre la posición de Finn
    double xCielo = objetivoX + 12.0;
    if (xCielo < 60.0) xCielo = 60.0;
    if (xCielo > 1700.0) xCielo = 1700.0;
    ataquesPendientes.push_back({xCielo, -30.0, 0.0, 110.0});
}

// ==================== REY DE ESPAÑA (SEGUNDO JEFE) ====================

ReyDeEspana::ReyDeEspana(double x, double y)
    : Villano(x, y, 24, 80, 100),
      objetivoX(x - 300.0),
      objetivoY(y),
      contadorDisparos(0),
      tiempoAccion(0.0f),
      cooldownDisparo(0.35f),
      tiempoRecargaTrono(0.0f),
      cooldownSaltoProximidad(0.0f),
      estadoBanderas(0) {
    claseEntidad = CLASE_REY;
    disparosPendientes.reserve(3);
    // Matriz de adyacencia 4x4 (Condición x Acción) con bitmasking
    configurarCelda(COND_LEJOS, ACC_ATACAR, 8, true);
    configurarCelda(COND_LEJOS, ACC_ACERCARSE, 7, true);
    configurarCelda(COND_LEJOS, ACC_ESPECIAL, 4, true);
    configurarCelda(COND_LEJOS, ACC_RETROCEDER, 2, true);

    configurarCelda(COND_CERCA, ACC_ESPECIAL, 8, true);
    configurarCelda(COND_CERCA, ACC_RETROCEDER, 7, true);
    configurarCelda(COND_CERCA, ACC_ATACAR, 5, true);
    configurarCelda(COND_CERCA, ACC_ACERCARSE, 1, false);

    configurarCelda(COND_ESCUDO, ACC_ATACAR, 9, true);
    configurarCelda(COND_ESCUDO, ACC_RETROCEDER, 6, true);
    configurarCelda(COND_ESCUDO, ACC_ESPECIAL, 3, true);
    configurarCelda(COND_ESCUDO, ACC_ACERCARSE, 1, false);

    configurarCelda(COND_GOLPEADO, ACC_ESPECIAL, 8, true);
    configurarCelda(COND_GOLPEADO, ACC_RETROCEDER, 8, true);
    configurarCelda(COND_GOLPEADO, ACC_ATACAR, 5, true);
    configurarCelda(COND_GOLPEADO, ACC_ACERCARSE, 1, false);
}

void ReyDeEspana::percibir(Heroe* h) {
    if (!h) return;
    objetivoX = h->getPosX();
    objetivoY = h->getPosY();
    setBandera(BANDERA_OBJETIVO_CON_ESCUDO, h->tieneEscudoJake());

    double absDist = abs(objetivoX - posX);
    if (h->tieneEscudoJake()) {
        condicionActual = COND_ESCUDO;
    } else if (absDist <= 230.0) {
        condicionActual = COND_CERCA;
    } else {
        condicionActual = COND_LEJOS;
    }
}

void ReyDeEspana::actuar(double dt) {
    float fdt = static_cast<float>(dt);
    tiempoAccion += fdt;
    if (cooldownSaltoProximidad > 0.0f) {
        cooldownSaltoProximidad -= fdt;
        if (cooldownSaltoProximidad < 0.0f) cooldownSaltoProximidad = 0.0f;
    }

    // 1. Si acaba de aterrizar tras el salto fuerte: genera onda expansiva y recarga 4s en el trono
    if (tieneBandera(BANDERA_SALTO_PENDIENTE_ONDA) && enSuelo) {
        setBandera(BANDERA_SALTO_PENDIENTE_ONDA, false);
        setBandera(BANDERA_ONDA_GENERADA, true);
        velX = 0.0;
        vulnerable = true;
        setBandera(BANDERA_EN_TRONO, true);
        tiempoRecargaTrono = 4.0f;
        return;
    }

    // 2. Estado de recarga en el trono (4 segundos vulnerables)
    if (vulnerable) {
        velX = 0.0;
        tiempoRecargaTrono -= fdt;
        if (tiempoRecargaTrono <= 0.0f) {
            tiempoRecargaTrono = 0.0f;
            vulnerable = false;
            setBandera(BANDERA_EN_TRONO, false);
            contadorDisparos = 0;
            cooldownDisparo = 0.32f;
        }
        return;
    }

    // 3. Mientras está en el aire por el salto fuerte, avanza hacia su zona de caída
    if (tieneBandera(BANDERA_SALTO_PENDIENTE_ONDA)) {
        if (posX <= 80.0 && velX < 0.0) velX = 180.0;
        if (posX >= 1720.0 - ancho && velX > 0.0) velX = -180.0;
        return;
    }

    // 4. Movimiento táctico y salto reactivo evaluando la matriz de adyacencia
    double distX = objetivoX - posX;
    double absDist = abs(distX);
    int accion = elegirMejorAccion(condicionActual);
    marcarUltimaAccion(condicionActual, accion);

    int pesoSaltoCerca = getPesoCelda(COND_CERCA, ACC_ESPECIAL);
    double rangoAcercamiento = 210.0 + max(0, pesoSaltoCerca - 8) * 20.0;
    bool debeSaltarPorCercania =
        (absDist <= rangoAcercamiento && accion == ACC_ESPECIAL && !tieneBandera(BANDERA_OBJETIVO_CON_ESCUDO)) ||
        (absDist <= 135.0);

    if (debeSaltarPorCercania && cooldownSaltoProximidad <= 0.0f) {
        aprender(2);
        cooldownSaltoProximidad = 2.0f;
        ejecutarSaltoExpansivo();
        return;
    }

    if (absDist > 480.0 || accion == ACC_ACERCARSE) {
        velX = (distX > 0.0) ? 150.0 : -150.0;
    } else if (absDist < 220.0 || accion == ACC_RETROCEDER) {
        velX = (distX > 0.0) ? -170.0 : 170.0;
    } else {
        velX = (sin(tiempoAccion * 2.0) >= 0.0) ? 100.0 : -100.0;
    }

    if (posX <= 80.0 && velX < 0.0) {
        posX = 80.0;
        velX = 140.0;
    } else if (posX >= 1720.0 - ancho && velX > 0.0) {
        posX = 1720.0 - ancho;
        velX = -140.0;
    }

    // 5. Ciclo de 3 impactos dirigidos seguidos hacia Finn y luego salto fuerte
    cooldownDisparo -= fdt;
    if (cooldownDisparo <= 0.0f) {
        if (contadorDisparos < 3) {
            double origenX = posX + ancho * 0.5 - 40.0;
            double origenY = posY + 24.0;
            double dx = (objetivoX + 24.0) - origenX;
            double dy = (objetivoY + 32.0) - origenY;
            double mag = sqrt(dx * dx + dy * dy);
            double rapidez = 308.0; // +10% respecto a 280.0
            double vx = (mag > 1e-5) ? (dx / mag) * rapidez : -rapidez;
            double vy = (mag > 1e-5) ? (dy / mag) * rapidez : 0.0;

            disparosPendientes.push_back({origenX, origenY, vx, vy});
            contadorDisparos++;
            // Acelera según el peso aprendido en COND_ESCUDO -> ACC_ATACAR
            int pesoAtaqueEscudo = getPesoCelda(COND_ESCUDO, ACC_ATACAR);
            cooldownDisparo = max(0.24f, 0.36f - 0.03f * static_cast<float>(max(0, pesoAtaqueEscudo - 9)));
        } else {
            ejecutarSaltoExpansivo();
        }
    }
}

void ReyDeEspana::aprender(int ev) {
    if (ev == 1) {
        // Finn golpeó al Rey: penaliza la última acción y prioriza salto/retroceso
        registrarResultadoUltima(condicionActual, false);
        ajustarPesoCelda(COND_GOLPEADO, ACC_ESPECIAL, 1);
        ajustarPesoCelda(COND_GOLPEADO, ACC_RETROCEDER, 2);
    } else if (ev == 2) {
        // Finn se acercó demasiado: refuerza salto expansivo en cercanía
        ajustarPesoCelda(COND_CERCA, ACC_ESPECIAL, 1);
    } else if (ev == 3) {
        // Finn activó Escudo de Jake: prioriza ráfaga de disparos sobre salto
        ajustarPesoCelda(COND_ESCUDO, ACC_ATACAR, 2);
        ajustarPesoCelda(COND_ESCUDO, ACC_ESPECIAL, -1);
    } else if (ev == 4) {
        // Un ataque del Rey impactó a Finn: refuerza la última transición exitosa
        registrarResultadoUltima(condicionActual, true);
    }
}

void ReyDeEspana::actualizar(double dt) {
    actuar(dt);
}

void ReyDeEspana::ejecutarSaltoExpansivo() {
    setBandera(BANDERA_EN_TRONO, false);
    setBandera(BANDERA_SALTO_PENDIENTE_ONDA, true);
    double dir = (objetivoX >= posX) ? 1.0 : -1.0;
    velX = dir * 180.0;
    velY = -520.0;
    enSuelo = false;
}

bool ReyDeEspana::consumirOndaExpansiva() {
    if (tieneBandera(BANDERA_ONDA_GENERADA)) {
        setBandera(BANDERA_ONDA_GENERADA, false);
        return true;
    }
    return false;
}

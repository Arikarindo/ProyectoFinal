QT       += core gui widgets multimedia

CONFIG += c++17

TARGET = FinnFlorero
TEMPLATE = app

# Ruta absoluta automática a tus carpetas Sprites y Audios (evita problemas con carpetas de compilación de Qt)
DEFINES += RUTA_SPRITES='\\"$${PWD}/Sprites\\"' \
           RUTA_AUDIOS='\\"$${PWD}/Audios\\"'

INCLUDEPATH += $$PWD/logica $$PWD/grafica

SOURCES += \
    main.cpp \
    logica/Heroe.cpp \
    logica/Obstaculo.cpp \
    logica/MotorFisico.cpp \
    logica/Iglesia.cpp \
    logica/Jefes.cpp \
    logica/Escenario.cpp \
    grafica/ObjetoGrafico.cpp \
    grafica/GestorSonido.cpp \
    grafica/VistaJuego.cpp

HEADERS += \
    logica/Entidad.h \
    logica/Personaje.h \
    logica/Heroe.h \
    logica/Obstaculo.h \
    logica/MotorFisico.h \
    logica/PuntoMuerto.h \
    logica/Buff.h \
    logica/Iglesia.h \
    logica/Villano.h \
    logica/Jefes.h \
    logica/Escenario.h \
    grafica/ObjetoGrafico.h \
    grafica/GestorSonido.h \
    grafica/VistaJuego.h


cmake_minimum_required(VERSION 3.16)

project(FinnFlorero VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Multimedia)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Multimedia)

set(PROJECT_SOURCES
    main.cpp
    logica/Entidad.h
    logica/Personaje.h
    logica/Heroe.h
    logica/Heroe.cpp
    logica/Obstaculo.h
    logica/Obstaculo.cpp
    logica/MotorFisico.h
    logica/MotorFisico.cpp
    logica/PuntoMuerto.h
    logica/Buff.h
    logica/Iglesia.h
    logica/Iglesia.cpp
    logica/Villano.h
    logica/Jefes.h
    logica/Jefes.cpp
    logica/Escenario.h
    logica/Escenario.cpp
    grafica/ObjetoGrafico.h
    grafica/ObjetoGrafico.cpp
    grafica/GestorSonido.h
    grafica/GestorSonido.cpp
    grafica/VistaJuego.h
    grafica/VistaJuego.cpp
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(FinnFlorero
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
    )
else()
    add_executable(FinnFlorero
        ${PROJECT_SOURCES}
    )
endif()

target_include_directories(FinnFlorero PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/logica
    ${CMAKE_CURRENT_SOURCE_DIR}/grafica
)

target_compile_definitions(FinnFlorero PRIVATE
    RUTA_SPRITES="${CMAKE_CURRENT_SOURCE_DIR}/Sprites"
    RUTA_AUDIOS="${CMAKE_CURRENT_SOURCE_DIR}/Audios"
)

target_link_libraries(FinnFlorero PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Multimedia
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(FinnFlorero)
endif()


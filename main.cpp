#include <QApplication>
#include <QMessageBox>
#include <exception>
#include "Escenario.h"
#include "VistaJuego.h"

using namespace std;

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    try {
        Escenario escenario;
        VistaJuego vista(&escenario);
        vista.setWindowTitle("Finn y el Florero de Llorente");
        vista.show();

        return app.exec();
    } catch (const bad_alloc &) {
        QMessageBox::critical(
            nullptr, "Error de memoria",
            "No hay memoria RAM suficiente para continuar ejecutando el juego.");
        return 1;
    } catch (const exception &e) {
        QMessageBox::critical(
            nullptr, "Error inesperado",
            QString("Ocurrió un error fatal durante la ejecución:\n%1")
                .arg(e.what()));
        return 1;
    } catch (...) {
        QMessageBox::critical(
            nullptr, "Error desconocido",
            "Ocurrió un error fatal no identificado.");
        return 1;
    }
}

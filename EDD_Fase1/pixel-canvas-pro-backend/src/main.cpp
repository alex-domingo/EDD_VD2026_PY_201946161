#include <iostream>

#include "api/ServidorApi.h"
#include "graphviz/GeneradorGraphviz.h"
#include "servicios/SistemaPixelCanvas.h"

#ifdef _WIN32
#include <windows.h>
#endif

namespace {
    // Escuchamos solo en la máquina local: el frontend de Angular corre en el mismo equipo.
    const char *const HOST = "127.0.0.1";
    const int PUERTO = 8080;
}

int main() {
#ifdef _WIN32
    // Pedimos a la consola de Windows que muestre UTF-8 para que se vean bien las tildes y la ñ.
    SetConsoleOutputCP(CP_UTF8);
#endif

    ServidorApi servidor(HOST, PUERTO);

    std::cout << "PixelCanvas Pro: backend escuchando en http://" << HOST << ":" << PUERTO << std::endl;
    std::cout << "Prueba de salud: http://localhost:" << PUERTO << "/api/salud" << std::endl;
    std::cout << "Administrador: " << SistemaPixelCanvas::CORREO_ADMINISTRADOR << " / "
              << SistemaPixelCanvas::CONTRASENA_ADMINISTRADOR << std::endl;
    std::cout << "Peticiones de ejemplo: peticiones/pixel-canvas-pro.http (cliente HTTP de CLion)" << std::endl;
    if (!GeneradorGraphviz::graphvizDisponible()) {
        std::cout << "Aviso: no encontramos Graphviz (dot) en el PATH; los reportes responderán con error." << std::endl;
    }
    std::cout << "Detenemos el servidor con Ctrl+C o con el botón Stop de CLion." << std::endl;

    // iniciar() bloquea hasta que el servidor se detiene; si devuelve false es que no pudimos abrir el puerto.
    if (!servidor.iniciar()) {
        std::cerr << "No pudimos iniciar el servidor en el puerto " << PUERTO
                  << ". Revisamos que no haya otra instancia del backend abierta." << std::endl;
        return 1;
    }
    return 0;
}

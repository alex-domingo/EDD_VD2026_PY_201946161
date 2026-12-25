#include <exception>
#include <iostream>
#include <sstream>
#include <string>

#include "api/ServidorApi.h"
#include "graphviz/GeneradorGraphviz.h"
#include "servicios/EscenarioPrueba.h"
#include "servicios/SistemaPixelCanvas.h"

#ifdef _WIN32
#include <windows.h>
#endif

namespace {
    // Escuchamos solo en la máquina local: el frontend de Angular corre en el mismo equipo.
    const char *const HOST = "127.0.0.1";
    const int PUERTO = 8080;

    // Precargamos el escenario de datos-prueba/ y mostramos lo que quedó. Devolvemos false si falló.
    bool precargarEscenario(ServidorApi &servidor, const std::string &directorio) {
        try {
            const ResumenEscenario resumen = EscenarioPrueba::cargar(servidor.sistemaParaPrecarga(), directorio);
            std::cout << "Datos de prueba cargados desde " << directorio << std::endl;
            std::cout << "  Usuarios: " << resumen.usuarios.insertados << " insertados y "
                      << resumen.usuarios.rechazados << " rechazados a propósito" << std::endl;
            std::cout << "  Obras: " << resumen.obrasCreadas << " creadas, " << resumen.obrasEvaluadas
                      << " evaluadas, " << resumen.obrasEnRevision << " en revisión y " << resumen.obrasEnBorrador
                      << " en borrador" << std::endl;
            std::cout << "  Evaluaciones (bitácora AVL):" << std::endl;
            std::istringstream lineas(resumen.bitacora);
            for (std::string linea; std::getline(lineas, linea);) {
                std::cout << "    " << linea << std::endl;
            }
            std::cout << "  Clientes (Tabla Hash): " << resumen.clientes.insertados << " insertados y "
                      << resumen.clientes.rechazados << " rechazados a propósito" << std::endl;
            std::cout << "  Red vial (Grafo): " << resumen.rutas.insertados << " rutas y "
                      << resumen.rutas.rechazados << " rechazada(s) a propósito" << std::endl;
            std::cout << "  Marketplace (Árbol B): " << resumen.obrasEnVenta << " obras en venta" << std::endl;
            return true;
        } catch (const std::exception &error) {
            std::cerr << "No pudimos cargar los datos de prueba: " << error.what() << std::endl;
            return false;
        }
    }
}

// Uso: pixel_canvas_pro_backend [--datos-prueba [carpeta]]
// Con --datos-prueba el servidor arranca con el escenario de prueba ya cargado (usuarios,
// obras, semáforos, bitácora, clientes, red vial y Marketplace). Sin carpeta usamos EDD_Fase2/datos-prueba.
int main(int argc, char *argv[]) {
#ifdef _WIN32
    // Pedimos a la consola de Windows que muestre UTF-8 para que se vean bien las tildes y la ñ.
    SetConsoleOutputCP(CP_UTF8);
#endif

    bool conDatosPrueba = false;
    std::string directorioDatos = EscenarioPrueba::directorioPredeterminado();
    for (int i = 1; i < argc; ++i) {
        const std::string argumento = argv[i];
        if (argumento == "--datos-prueba") {
            conDatosPrueba = true;
            // Si lo siguiente no es otra opción, es la carpeta del escenario.
            if (i + 1 < argc && std::string(argv[i + 1]).rfind("--", 0) != 0) {
                directorioDatos = argv[++i];
            }
        } else {
            std::cerr << "Opción desconocida: " << argumento << std::endl;
            std::cerr << "Uso: pixel_canvas_pro_backend [--datos-prueba [carpeta]]" << std::endl;
            return 2;
        }
    }

    ServidorApi servidor(HOST, PUERTO);
    if (conDatosPrueba && !precargarEscenario(servidor, directorioDatos)) {
        return 1;
    }

    std::cout << "PixelCanvas Pro: backend escuchando en http://" << HOST << ":" << PUERTO << std::endl;
    std::cout << "Prueba de salud: http://localhost:" << PUERTO << "/api/salud" << std::endl;
    std::cout << "Administrador: " << SistemaPixelCanvas::CORREO_ADMINISTRADOR << " / "
              << SistemaPixelCanvas::CONTRASENA_ADMINISTRADOR << std::endl;
    std::cout << "Peticiones de ejemplo: peticiones/pixel-canvas-pro.http (cliente HTTP de CLion)" << std::endl;
    if (!conDatosPrueba) {
        std::cout << "Para arrancar con datos de ejemplo usamos el argumento --datos-prueba" << std::endl;
    }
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

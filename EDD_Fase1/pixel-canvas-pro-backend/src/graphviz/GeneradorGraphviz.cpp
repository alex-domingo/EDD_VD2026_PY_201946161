#include "graphviz/GeneradorGraphviz.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

#ifndef PIXEL_CANVAS_DIRECTORIO_REPORTES
#define PIXEL_CANVAS_DIRECTORIO_REPORTES "reportes"
#endif

namespace {
    // En Windows mandamos la salida descartada a NUL y en Linux/macOS a /dev/null.
#ifdef _WIN32
    const char *const SALIDA_NULA = "NUL";
#else
    const char *const SALIDA_NULA = "/dev/null";
#endif

    std::filesystem::path carpetaReportes() {
        std::filesystem::path carpeta(PIXEL_CANVAS_DIRECTORIO_REPORTES);
        std::filesystem::create_directories(carpeta);
        return carpeta;
    }
}

std::string GeneradorGraphviz::directorioReportes() {
    return carpetaReportes().string();
}

bool GeneradorGraphviz::graphvizDisponible() {
    const std::string comando = std::string("dot -V > ") + SALIDA_NULA + " 2>&1";
    return std::system(comando.c_str()) == 0;
}

std::string GeneradorGraphviz::guardarTexto(const std::string &contenido, const std::string &nombreArchivo) {
    const std::filesystem::path ruta = carpetaReportes() / nombreArchivo;
    // Abrimos en binario para que Windows no cambie los saltos de línea ni la codificación UTF-8.
    std::ofstream archivo(ruta, std::ios::binary);
    if (!archivo) {
        throw std::runtime_error("No pudimos escribir el archivo " + ruta.string());
    }
    archivo << contenido;
    return ruta.string();
}

std::string GeneradorGraphviz::guardarDot(const std::string &codigoDot, const std::string &nombreBase) {
    return guardarTexto(codigoDot, nombreBase + ".dot");
}

std::string GeneradorGraphviz::generarSvg(const std::string &codigoDot, const std::string &nombreBase) {
    const std::string rutaDot = guardarDot(codigoDot, nombreBase);
    const std::string rutaSvg = (carpetaReportes() / (nombreBase + ".svg")).string();

    if (!graphvizDisponible()) {
        throw std::runtime_error("No encontramos Graphviz: instalamos Graphviz y agregamos su carpeta bin al PATH "
                                 "(verificamos con \"dot -V\" en una terminal nueva).");
    }

    // Ejecutamos Graphviz. Ponemos las rutas entre comillas por si tienen espacios.
    const std::string comando = "dot -Tsvg \"" + rutaDot + "\" -o \"" + rutaSvg + "\"";
    if (std::system(comando.c_str()) != 0) {
        throw std::runtime_error("Graphviz no pudo generar el SVG a partir de " + rutaDot);
    }
    return rutaSvg;
}

ReporteGraphviz GeneradorGraphviz::generarReporte(const std::string &codigoDot, const std::string &nombreBase) {
    ReporteGraphviz reporte;
    // generarSvg ya guarda el .dot en reportes/<nombreBase>.dot antes de llamar a Graphviz.
    reporte.rutaSvg = generarSvg(codigoDot, nombreBase);
    reporte.rutaDot = (carpetaReportes() / (nombreBase + ".dot")).string();
    reporte.svg = leerArchivo(reporte.rutaSvg);
    return reporte;
}

std::string GeneradorGraphviz::leerArchivo(const std::string &ruta) {
    std::ifstream archivo(std::filesystem::path(ruta), std::ios::binary);
    if (!archivo) {
        throw std::runtime_error("No pudimos leer el archivo " + ruta);
    }
    std::ostringstream contenido;
    contenido << archivo.rdbuf();
    return contenido.str();
}

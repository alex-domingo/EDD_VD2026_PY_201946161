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

    std::string aBase64(const std::string &datos) {
        static const char *const ALFABETO = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        std::string resultado;
        resultado.reserve((datos.size() + 2) / 3 * 4);
        std::size_t i = 0;
        for (; i + 2 < datos.size(); i += 3) {
            const unsigned int bloque = (static_cast<unsigned char>(datos[i]) << 16) |
                                        (static_cast<unsigned char>(datos[i + 1]) << 8) |
                                        static_cast<unsigned char>(datos[i + 2]);
            resultado += ALFABETO[(bloque >> 18) & 63];
            resultado += ALFABETO[(bloque >> 12) & 63];
            resultado += ALFABETO[(bloque >> 6) & 63];
            resultado += ALFABETO[bloque & 63];
        }
        if (i < datos.size()) {
            unsigned int bloque = static_cast<unsigned char>(datos[i]) << 16;
            if (i + 1 < datos.size()) {
                bloque |= static_cast<unsigned char>(datos[i + 1]) << 8;
            }
            resultado += ALFABETO[(bloque >> 18) & 63];
            resultado += ALFABETO[(bloque >> 12) & 63];
            resultado += i + 1 < datos.size() ? ALFABETO[(bloque >> 6) & 63] : '=';
            resultado += '=';
        }
        return resultado;
    }

    // El ancho y el alto de un PNG están en la cabecera IHDR (bytes 16 a 23, big endian).
    bool medidasPng(const std::string &png, unsigned int &ancho, unsigned int &alto) {
        if (png.size() < 24 || png.compare(1, 3, "PNG") != 0) {
            return false;
        }
        auto leer = [&png](std::size_t desde) {
            return (static_cast<unsigned int>(static_cast<unsigned char>(png[desde])) << 24) |
                   (static_cast<unsigned int>(static_cast<unsigned char>(png[desde + 1])) << 16) |
                   (static_cast<unsigned int>(static_cast<unsigned char>(png[desde + 2])) << 8) |
                   static_cast<unsigned int>(static_cast<unsigned char>(png[desde + 3]));
        };
        ancho = leer(16);
        alto = leer(20);
        return true;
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

ReporteGraphviz GeneradorGraphviz::generarReporteImagen(const std::string &codigoDot, const std::string &nombreBase) {
    ReporteGraphviz reporte;
    reporte.rutaDot = guardarDot(codigoDot, nombreBase);
    const std::string rutaPng = (carpetaReportes() / (nombreBase + ".png")).string();

    if (!graphvizDisponible()) {
        throw std::runtime_error("No encontramos Graphviz: instalamos Graphviz y agregamos su carpeta bin al PATH "
                                 "(verificamos con \"dot -V\" en una terminal nueva).");
    }
    // "neato -n" usa las posiciones del DOT tal cual: con cientos de miles de nodos es la diferencia
    // entre unos segundos y que Graphviz no termine (o se caiga).
    const std::string comando = "neato -n -Tpng \"" + reporte.rutaDot + "\" -o \"" + rutaPng + "\"";
    if (std::system(comando.c_str()) != 0) {
        throw std::runtime_error("Graphviz no pudo generar la imagen a partir de " + reporte.rutaDot);
    }

    const std::string png = leerArchivo(rutaPng);
    unsigned int ancho = 0;
    unsigned int alto = 0;
    if (!medidasPng(png, ancho, alto)) {
        throw std::runtime_error("Graphviz generó un PNG que no pudimos leer: " + rutaPng);
    }
    std::ostringstream svg;
    svg << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        << "<svg xmlns=\"http://www.w3.org/2000/svg\" xmlns:xlink=\"http://www.w3.org/1999/xlink\" width=\""
        << ancho << "pt\" height=\"" << alto << "pt\" viewBox=\"0 0 " << ancho << " " << alto << "\">\n"
        << "<image width=\"" << ancho << "\" height=\"" << alto << "\" xlink:href=\"data:image/png;base64,"
        << aBase64(png) << "\"/>\n</svg>\n";
    reporte.svg = svg.str();
    reporte.rutaSvg = guardarTexto(reporte.svg, nombreBase + ".svg");
    return reporte;
}

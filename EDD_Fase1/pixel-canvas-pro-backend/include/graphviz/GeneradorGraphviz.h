#ifndef PIXEL_CANVAS_PRO_GENERADOR_GRAPHVIZ_H
#define PIXEL_CANVAS_PRO_GENERADOR_GRAPHVIZ_H

#include <string>

// Resultado de generar un reporte: dónde quedaron los archivos y el SVG listo para la API.
struct ReporteGraphviz {
    std::string rutaDot;
    std::string rutaSvg;
    // Contenido completo del .svg, para devolverlo al frontend sin que tenga que leer archivos.
    std::string svg;
};

// Convertimos el código DOT que generan las estructuras en archivos .dot y .svg dentro de reportes/.
class GeneradorGraphviz {
public:
    // Carpeta donde guardamos los reportes. CMake la fija en <backend>/reportes para que no dependa
    // de la carpeta desde la que CLion ejecute el programa.
    static std::string directorioReportes();

    // Revisamos si el comando "dot" de Graphviz responde (está instalado y en el PATH).
    static bool graphvizDisponible();

    // Guardamos el DOT en reportes/<nombreBase>.dot y devolvemos la ruta del archivo.
    static std::string guardarDot(const std::string &codigoDot, const std::string &nombreBase);

    // Guardamos el DOT, ejecutamos "dot -Tsvg" y devolvemos la ruta del .svg generado.
    // Lanzamos std::runtime_error con un mensaje claro si Graphviz no está instalado o falla.
    static std::string generarSvg(const std::string &codigoDot, const std::string &nombreBase);

    // Igual que generarSvg, pero además leemos el SVG y devolvemos las dos rutas y su contenido.
    // Es lo que usa SistemaPixelCanvas para los botones "Generar Gráfico".
    static ReporteGraphviz generarReporte(const std::string &codigoDot, const std::string &nombreBase);

    // Para lienzos grandes: el DOT ya trae las posiciones en puntos y lo dibujamos con "neato -n"
    // (no calcula acomodo) como PNG. Devolvemos un SVG que solo envuelve ese PNG, así el frontend lo
    // muestra igual que los demás reportes; un SVG con cientos de miles de nodos pesaría decenas de MB
    // y el navegador se trabaría al dibujarlo.
    static ReporteGraphviz generarReporteImagen(const std::string &codigoDot, const std::string &nombreBase);

    // Leemos un archivo de texto completo (lo usamos para devolver el SVG por la API).
    static std::string leerArchivo(const std::string &ruta);

    // Guardamos un texto cualquiera en reportes/<nombreArchivo> y devolvemos la ruta.
    static std::string guardarTexto(const std::string &contenido, const std::string &nombreArchivo);
};

#endif // PIXEL_CANVAS_PRO_GENERADOR_GRAPHVIZ_H

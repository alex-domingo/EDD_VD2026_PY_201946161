#ifndef PIXEL_CANVAS_PRO_PIXEL_H
#define PIXEL_CANVAS_PRO_PIXEL_H

#include <string>
#include <utility>

// Representamos un píxel coloreado del lienzo: su posición (fila = Y, columna = X) y su color.
// Es un dato simple que usamos para entrar y salir de la Matriz Dispersa sin exponer sus nodos.
struct Pixel {
    int fila = 0;
    int columna = 0;
    // Guardamos el color en formato hexadecimal "#RRGGBB", siempre en mayúsculas.
    std::string color;

    Pixel() = default;

    Pixel(int fila, int columna, std::string color)
        : fila(fila), columna(columna), color(std::move(color)) {
    }
};

#endif // PIXEL_CANVAS_PRO_PIXEL_H

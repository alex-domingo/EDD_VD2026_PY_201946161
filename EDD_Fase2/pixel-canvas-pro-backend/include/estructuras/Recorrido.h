#ifndef PIXEL_CANVAS_PRO_RECORRIDO_H
#define PIXEL_CANVAS_PRO_RECORRIDO_H

#include <string>

// Los tres recorridos en profundidad que pide el enunciado. Los comparten el BST de usuarios y
// el AVL de la bitácora, por eso viven en su propio encabezado.
enum class Recorrido {
    Preorden,
    Inorden,
    Postorden
};

// "pre", "in" o "post" (sin importar mayúsculas), como vendrán en la ruta de la API.
// Lanzamos std::invalid_argument si el texto no corresponde a ningún recorrido.
Recorrido recorridoDesdeTexto(const std::string &texto);
std::string recorridoATexto(Recorrido recorrido);

#endif // PIXEL_CANVAS_PRO_RECORRIDO_H

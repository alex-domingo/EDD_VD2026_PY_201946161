#ifndef PIXEL_CANVAS_PRO_PUBLICACION_H
#define PIXEL_CANVAS_PRO_PUBLICACION_H

#include <string>

#include "modelos/Obra.h"

// ---------------------------------------------------------------------------------------------
// Una obra puesta a la venta en el Marketplace. Es lo que guarda cada clave del Árbol B.
//
// Guardamos el precio en centavos de quetzal: con decimales, 0.10 + 0.20 no da exactamente 0.30.
//
// No es dueña de la obra, solo apunta a ella (vive en la Lista de Listas). Por eso hay que quitar
// la publicación del Árbol B antes de liberar la obra.
// ---------------------------------------------------------------------------------------------
struct Publicacion {
    long long precioCentavos = 0;
    // Copiamos el id porque es parte de la clave.
    int idObra = 0;
    const Obra *obra = nullptr;
};

// Precio para mostrar: 2500 -> "Q25.00", 125050 -> "Q1,250.50".
std::string formatearQuetzales(long long centavos);

#endif // PIXEL_CANVAS_PRO_PUBLICACION_H

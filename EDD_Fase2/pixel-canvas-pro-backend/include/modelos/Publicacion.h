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

// Precio más alto que aceptamos (Q100,000,000.00). Evita que un número mal escrito desborde la cuenta.
constexpr long long PRECIO_MAXIMO_CENTAVOS = 10000000000;

// Leemos un precio escrito en quetzales, con punto decimal opcional: "25" -> 2500, "25.5" -> 2550.
// Aceptamos el cero porque también sirve para el filtro del catálogo. Lanzamos std::invalid_argument
// (con el motivo) si no es un número, si es negativo, si tiene más de 2 decimales o si pasa de
// PRECIO_MAXIMO_CENTAVOS.
long long leerQuetzales(const std::string &texto);

#endif // PIXEL_CANVAS_PRO_PUBLICACION_H

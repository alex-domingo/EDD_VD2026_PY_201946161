#ifndef PIXEL_CANVAS_PRO_COMPRA_H
#define PIXEL_CANVAS_PRO_COMPRA_H

#include <string>

#include "estructuras/RutaMinima.h"

// ---------------------------------------------------------------------------------------------
// Una compra del Marketplace, con la ruta de envío que calculó Dijkstra en ese momento.
//
// Guardamos copias y no punteros: la compra sigue completa aunque después se elimine al artista o
// cambie la red vial.
// ---------------------------------------------------------------------------------------------
struct Compra {
    // Lo asigna la Lista de Compras: 1 para la primera, 2 para la segunda...
    int id = 0;
    std::string dpiComprador;
    std::string nombreComprador;
    int idObra = 0;
    std::string nombreObra;
    std::string nombreArtista;
    long long precioCentavos = 0;
    // Del departamento de la obra al del comprador.
    RutaMinima ruta;
};

#endif // PIXEL_CANVAS_PRO_COMPRA_H

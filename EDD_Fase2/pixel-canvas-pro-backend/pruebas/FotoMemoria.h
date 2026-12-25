#ifndef PIXEL_CANVAS_PRO_FOTO_MEMORIA_H
#define PIXEL_CANVAS_PRO_FOTO_MEMORIA_H

#include "api/GestorSesiones.h"
#include "estructuras/ArbolB.h"
#include "estructuras/GrafoDirigido.h"
#include "estructuras/ListaCompras.h"
#include "estructuras/TablaHash.h"
#include "servicios/SistemaPixelCanvas.h"

// Foto de los contadores de instancias de cada tipo de nodo. Comparamos una foto de antes y otra de
// después para revisar qué se liberó. La comparten las pruebas integrales de las dos fases.
struct FotoMemoria {
    int celdas = NodoCelda::instanciasVivas();
    int cabeceras = NodoCabecera::instanciasVivas();
    int matrices = MatrizDispersa::instanciasVivas();
    int obras = Obra::instanciasVivas();
    int nodosObra = NodoObra::instanciasVivas();
    int artistas = NodoArtista::instanciasVivas();
    int usuarios = NodoUsuario::instanciasVivas();
    int nodosAvl = NodoAVL::instanciasVivas();
    int eventos = NodoEvento::instanciasVivas();
    int sesiones = NodoSesion::instanciasVivas();
    int clientes = NodoCliente::instanciasVivas();
    int nodosB = NodoB::instanciasVivas();
    int departamentos = NodoDepartamento::instanciasVivas();
    int rutas = NodoRuta::instanciasVivas();
    int paradas = ParadaRuta::instanciasVivas();
    int compras = NodoCompra::instanciasVivas();

    bool operator==(const FotoMemoria &) const = default;

    int total() const {
        return celdas + cabeceras + matrices + obras + nodosObra + artistas + usuarios + nodosAvl + eventos +
               sesiones + clientes + nodosB + departamentos + rutas + paradas + compras;
    }
};

#endif // PIXEL_CANVAS_PRO_FOTO_MEMORIA_H

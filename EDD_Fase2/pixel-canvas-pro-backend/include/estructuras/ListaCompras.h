#ifndef PIXEL_CANVAS_PRO_LISTA_COMPRAS_H
#define PIXEL_CANVAS_PRO_LISTA_COMPRAS_H

#include <functional>

#include "estructuras/ContadorInstancias.h"
#include "modelos/Compra.h"

// ---------------------------------------------------------------------------------------------
// Lista simplemente enlazada con todas las compras, de la más antigua a la más reciente.
//
//   primera -> [compra 1] -> [compra 2] -> [compra 3] -> nullptr
//                                              ^
//                                           ultima
//
// Guardamos el último nodo para agregar en O(1). Igual que en las otras estructuras, solo usamos
// punteros propios.
// ---------------------------------------------------------------------------------------------

// Nodo de la lista. Es dueño de su compra (la guarda por valor).
struct NodoCompra : ContadorInstancias<NodoCompra> {
    Compra compra;
    NodoCompra *siguiente = nullptr;

    explicit NodoCompra(Compra compra);
};

class ListaCompras {
public:
    ListaCompras() = default;
    ~ListaCompras();

    // La lista es dueña de sus nodos: no permitimos copias superficiales.
    ListaCompras(const ListaCompras &) = delete;
    ListaCompras &operator=(const ListaCompras &) = delete;

    // Agregamos la compra al final, le asignamos el siguiente id y la devolvemos.
    const Compra &agregar(Compra compra);

    // Devolvemos nullptr si no existe.
    const Compra *buscar(int idCompra) const;
    // Una obra se vende una sola vez, así que tiene como máximo una compra.
    const Compra *buscarPorObra(int idObra) const;

    void recorrer(const std::function<void(const Compra &)> &visitar) const;
    int cantidad() const;

private:
    NodoCompra *primera = nullptr;
    NodoCompra *ultima = nullptr;
    int totalCompras = 0;
};

#endif // PIXEL_CANVAS_PRO_LISTA_COMPRAS_H

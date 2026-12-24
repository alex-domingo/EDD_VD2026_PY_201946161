#include "estructuras/ListaCompras.h"

#include <utility>

NodoCompra::NodoCompra(Compra compra) : compra(std::move(compra)) {
}

ListaCompras::~ListaCompras() {
    while (primera != nullptr) {
        NodoCompra *siguiente = primera->siguiente;
        delete primera;
        primera = siguiente;
    }
}

const Compra &ListaCompras::agregar(Compra compra) {
    auto *nuevo = new NodoCompra(std::move(compra));
    nuevo->compra.id = ++totalCompras;
    if (ultima == nullptr) {
        primera = nuevo;
    } else {
        ultima->siguiente = nuevo;
    }
    ultima = nuevo;
    return nuevo->compra;
}

const Compra *ListaCompras::buscar(int idCompra) const {
    const NodoCompra *actual = primera;
    while (actual != nullptr && actual->compra.id != idCompra) actual = actual->siguiente;
    return actual == nullptr ? nullptr : &actual->compra;
}

const Compra *ListaCompras::buscarPorObra(int idObra) const {
    const NodoCompra *actual = primera;
    while (actual != nullptr && actual->compra.idObra != idObra) actual = actual->siguiente;
    return actual == nullptr ? nullptr : &actual->compra;
}

void ListaCompras::recorrer(const std::function<void(const Compra &)> &visitar) const {
    for (const NodoCompra *actual = primera; actual != nullptr; actual = actual->siguiente) {
        visitar(actual->compra);
    }
}

int ListaCompras::cantidad() const {
    return totalCompras;
}

#include "estructuras/ListaDeListas.h"

#include <sstream>
#include <stdexcept>
#include <utility>

#include <json.hpp>

// =============================================================================================
// Nodos
// =============================================================================================

NodoObra::NodoObra(Obra *obra)
    : obra(obra) {
}

NodoObra::~NodoObra() {
    // El nodo es dueño de la obra; al liberarla, la obra libera su lienzo.
    delete obra;
    obra = nullptr;
}

NodoArtista::NodoArtista(int idArtista, std::string nombre)
    : idArtista(idArtista), nombre(std::move(nombre)) {
}

int NodoArtista::contarObras(EstadoObra estado) const {
    int cantidad = 0;
    for (const NodoObra *nodo = primeraObra; nodo != nullptr; nodo = nodo->siguiente) {
        if (nodo->obra->estado == estado) {
            ++cantidad;
        }
    }
    return cantidad;
}

// =============================================================================================
// Construcción y destrucción
// =============================================================================================

ListaDeListas::~ListaDeListas() {
    limpiar();
}

void ListaDeListas::liberarCartera(NodoArtista *artista) {
    NodoObra *actual = artista->primeraObra;
    while (actual != nullptr) {
        NodoObra *siguiente = actual->siguiente;
        delete actual;
        actual = siguiente;
    }
    totalObras -= artista->cantidadObras;
    artista->primeraObra = nullptr;
    artista->ultimaObra = nullptr;
    artista->cantidadObras = 0;
}

void ListaDeListas::limpiar() {
    if (cabeza == nullptr) {
        return;
    }
    // Rompemos el círculo antes de recorrer: así el último artista apunta a nullptr y el ciclo
    // "while" termina sin tener que comparar contra la cabeza.
    cabeza->anterior->siguiente = nullptr;
    NodoArtista *actual = cabeza;
    while (actual != nullptr) {
        NodoArtista *siguiente = actual->siguiente;
        liberarCartera(actual);
        delete actual;
        actual = siguiente;
    }
    cabeza = nullptr;
    totalArtistas = 0;
    totalObras = 0;
}

// =============================================================================================
// Artistas (cabecera circular doblemente enlazada y ordenada por id)
// =============================================================================================

NodoArtista *ListaDeListas::agregarArtista(int idArtista, const std::string &nombre) {
    if (nombre.empty()) {
        throw std::invalid_argument("El nombre del artista no puede estar vacío");
    }
    if (buscarArtista(idArtista) != nullptr) {
        throw std::invalid_argument("Ya existe un artista con id " + std::to_string(idArtista));
    }

    auto *nuevo = new NodoArtista(idArtista, nombre);
    ++totalArtistas;

    // Caso 1: la lista está vacía. El único nodo se apunta a sí mismo en ambas direcciones.
    if (cabeza == nullptr) {
        nuevo->siguiente = nuevo;
        nuevo->anterior = nuevo;
        cabeza = nuevo;
        return nuevo;
    }

    // Caso 2: buscamos el primer artista con id mayor; el nuevo va justo antes de él.
    // Si no hay ninguno mayor, "posterior" vuelve a ser la cabeza y el nuevo queda al final.
    NodoArtista *posterior = cabeza;
    do {
        if (posterior->idArtista > idArtista) {
            break;
        }
        posterior = posterior->siguiente;
    } while (posterior != cabeza);

    NodoArtista *previo = posterior->anterior;
    nuevo->anterior = previo;
    nuevo->siguiente = posterior;
    previo->siguiente = nuevo;
    posterior->anterior = nuevo;

    // Si el nuevo tiene el id más pequeño, pasa a ser la cabeza.
    if (idArtista < cabeza->idArtista) {
        cabeza = nuevo;
    }
    return nuevo;
}

NodoArtista *ListaDeListas::buscarArtista(int idArtista) {
    // Reutilizamos la versión const y quitamos el const del resultado: el nodo es nuestro.
    return const_cast<NodoArtista *>(static_cast<const ListaDeListas *>(this)->buscarArtista(idArtista));
}

const NodoArtista *ListaDeListas::buscarArtista(int idArtista) const {
    if (cabeza == nullptr) {
        return nullptr;
    }
    // Recorremos el círculo una sola vez. Como está ordenado, paramos al pasar el id buscado.
    const NodoArtista *actual = cabeza;
    do {
        if (actual->idArtista == idArtista) {
            return actual;
        }
        if (actual->idArtista > idArtista) {
            return nullptr;
        }
        actual = actual->siguiente;
    } while (actual != cabeza);
    return nullptr;
}

bool ListaDeListas::eliminarArtista(int idArtista) {
    NodoArtista *artista = buscarArtista(idArtista);
    if (artista == nullptr) {
        return false;
    }

    liberarCartera(artista);

    if (artista->siguiente == artista) {
        // Era el único artista: la lista queda vacía.
        cabeza = nullptr;
    } else {
        // Lo saltamos en ambas direcciones; si era la cabeza, la cabeza pasa al siguiente.
        artista->anterior->siguiente = artista->siguiente;
        artista->siguiente->anterior = artista->anterior;
        if (artista == cabeza) {
            cabeza = artista->siguiente;
        }
    }
    delete artista;
    --totalArtistas;
    return true;
}

// =============================================================================================
// Obras (lista interna doblemente enlazada de cada artista)
// =============================================================================================

Obra *ListaDeListas::agregarObra(int idArtista, const std::string &nombre, const std::string &lienzoJson) {
    NodoArtista *artista = buscarArtista(idArtista);
    if (artista == nullptr) {
        throw std::invalid_argument("No existe un artista con id " + std::to_string(idArtista));
    }
    if (nombre.empty()) {
        throw std::invalid_argument("El nombre de la obra no puede estar vacío");
    }

    // Creamos la obra fuera de la lista. Si el JSON falla, la liberamos y la lista no cambia.
    auto *obra = new Obra(proximoIdObra, nombre, idArtista);
    if (!lienzoJson.empty()) {
        try {
            obra->lienzo->cargarDesdeJson(lienzoJson);
        } catch (...) {
            delete obra;
            throw;
        }
    }
    ++proximoIdObra;

    // Enlazamos el nodo al final de la lista doble del artista.
    auto *nodo = new NodoObra(obra);
    if (artista->ultimaObra == nullptr) {
        artista->primeraObra = nodo;
    } else {
        nodo->anterior = artista->ultimaObra;
        artista->ultimaObra->siguiente = nodo;
    }
    artista->ultimaObra = nodo;
    ++artista->cantidadObras;
    ++totalObras;
    return obra;
}

NodoObra *ListaDeListas::buscarNodoObra(int idObra, NodoArtista **artistaEncontrado) const {
    if (cabeza == nullptr) {
        return nullptr;
    }
    // Recorremos cada artista de la cabecera y, dentro de él, su lista de obras.
    NodoArtista *artista = cabeza;
    do {
        for (NodoObra *nodo = artista->primeraObra; nodo != nullptr; nodo = nodo->siguiente) {
            if (nodo->obra->id == idObra) {
                if (artistaEncontrado != nullptr) {
                    *artistaEncontrado = artista;
                }
                return nodo;
            }
        }
        artista = artista->siguiente;
    } while (artista != cabeza);
    return nullptr;
}

Obra *ListaDeListas::buscarObra(int idObra) {
    NodoObra *nodo = buscarNodoObra(idObra);
    return nodo != nullptr ? nodo->obra : nullptr;
}

const Obra *ListaDeListas::buscarObra(int idObra) const {
    const NodoObra *nodo = buscarNodoObra(idObra);
    return nodo != nullptr ? nodo->obra : nullptr;
}

Obra *ListaDeListas::buscarObraDeArtista(int idArtista, int idObra) {
    NodoArtista *artista = buscarArtista(idArtista);
    if (artista == nullptr) {
        return nullptr;
    }
    for (NodoObra *nodo = artista->primeraObra; nodo != nullptr; nodo = nodo->siguiente) {
        if (nodo->obra->id == idObra) {
            return nodo->obra;
        }
    }
    return nullptr;
}

void ListaDeListas::cambiarEstado(int idObra, EstadoObra nuevoEstado) {
    Obra *obra = buscarObra(idObra);
    if (obra == nullptr) {
        throw std::invalid_argument("No existe una obra con id " + Obra::formatearCodigo(idObra));
    }
    if (!transicionValida(obra->estado, nuevoEstado)) {
        throw std::logic_error("La obra " + obra->codigo() + " no puede pasar de " + estadoATexto(obra->estado) +
                               " a " + estadoATexto(nuevoEstado));
    }
    // La obra no se mueve ni se elimina: solo cambia su atributo de estado.
    obra->estado = nuevoEstado;
}

bool ListaDeListas::eliminarObra(int idObra) {
    NodoArtista *artista = nullptr;
    NodoObra *nodo = buscarNodoObra(idObra, &artista);
    if (nodo == nullptr) {
        return false;
    }

    // Reenlazamos a los vecinos; si el nodo era un extremo, actualizamos el extremo del artista.
    if (nodo->anterior != nullptr) {
        nodo->anterior->siguiente = nodo->siguiente;
    } else {
        artista->primeraObra = nodo->siguiente;
    }
    if (nodo->siguiente != nullptr) {
        nodo->siguiente->anterior = nodo->anterior;
    } else {
        artista->ultimaObra = nodo->anterior;
    }
    delete nodo;
    --artista->cantidadObras;
    --totalObras;
    return true;
}

// =============================================================================================
// Recorridos y consultas
// =============================================================================================

void ListaDeListas::recorrerObras(const std::function<void(const NodoArtista &, const Obra &)> &visitar) const {
    if (cabeza == nullptr) {
        return;
    }
    const NodoArtista *artista = cabeza;
    do {
        for (const NodoObra *nodo = artista->primeraObra; nodo != nullptr; nodo = nodo->siguiente) {
            visitar(*artista, *nodo->obra);
        }
        artista = artista->siguiente;
    } while (artista != cabeza);
}

void ListaDeListas::recorrerObras(EstadoObra estado,
                                  const std::function<void(const NodoArtista &, const Obra &)> &visitar) const {
    recorrerObras([&](const NodoArtista &artista, const Obra &obra) {
        if (obra.estado == estado) {
            visitar(artista, obra);
        }
    });
}

bool ListaDeListas::estaVacia() const {
    return cabeza == nullptr;
}

int ListaDeListas::cantidadArtistas() const {
    return totalArtistas;
}

int ListaDeListas::cantidadObras() const {
    return totalObras;
}

int ListaDeListas::contarObras(int idArtista, EstadoObra estado) const {
    const NodoArtista *artista = buscarArtista(idArtista);
    return artista == nullptr ? 0 : artista->contarObras(estado);
}

const NodoArtista *ListaDeListas::primerArtista() const {
    return cabeza;
}

int ListaDeListas::siguienteIdObra() const {
    return proximoIdObra;
}

// =============================================================================================
// JSON
// =============================================================================================

namespace {
    using json_ordenado = nlohmann::ordered_json;

    // Resumen de una obra para la API (sin los píxeles; esos salen de exportarJson del lienzo).
    json_ordenado obraAJson(const NodoArtista &artista, const Obra &obra) {
        return {
            {"id", obra.id},
            {"codigo", obra.codigo()},
            {"nombre", obra.nombre},
            {"estado", estadoAClave(obra.estado)},
            {"estadoTexto", estadoATexto(obra.estado)},
            {"idArtista", artista.idArtista},
            {"nombreArtista", artista.nombre},
            {"pixeles", obra.lienzo->cantidadPixeles()},
            {"alto", obra.lienzo->alto()},
            {"ancho", obra.lienzo->ancho()},
        };
    }
}

std::string ListaDeListas::obrasDeArtistaJson(int idArtista, int sangria) const {
    const NodoArtista *artista = buscarArtista(idArtista);
    if (artista == nullptr) {
        throw std::invalid_argument("No existe un artista con id " + std::to_string(idArtista));
    }
    json_ordenado obras = json_ordenado::array();
    for (const NodoObra *nodo = artista->primeraObra; nodo != nullptr; nodo = nodo->siguiente) {
        obras.push_back(obraAJson(*artista, *nodo->obra));
    }
    return obras.dump(sangria);
}

std::string ListaDeListas::obrasPorEstadoJson(EstadoObra estado, int sangria) const {
    json_ordenado obras = json_ordenado::array();
    recorrerObras(estado, [&](const NodoArtista &artista, const Obra &obra) {
        obras.push_back(obraAJson(artista, obra));
    });
    return obras.dump(sangria);
}

// =============================================================================================
// Graphviz
// =============================================================================================

namespace {
    std::string escaparDot(const std::string &texto) {
        std::string resultado;
        for (char c : texto) {
            if (c == '"' || c == '\\') {
                resultado += '\\';
            }
            resultado += c;
        }
        return resultado;
    }

    std::string idNodoArtista(const NodoArtista *artista) {
        return "A" + std::to_string(artista->idArtista);
    }

    std::string idNodoObra(const Obra *obra) {
        return "O" + std::to_string(obra->id);
    }

    // Color de relleno según el estado; coincide con los colores que usará el frontend.
    const char *colorEstado(EstadoObra estado) {
        switch (estado) {
            case EstadoObra::Borrador: return "#E7E6E6";
            case EstadoObra::EnRevision: return "#FFE699";
            case EstadoObra::Aceptado: return "#A9D08E";
            case EstadoObra::Rechazado: return "#F4B183";
        }
        return "#FFFFFF";
    }
}

std::string ListaDeListas::generarDot(const std::string &titulo) const {
    std::ostringstream dot;
    dot << "digraph ListaDeListas {\n";
    dot << "  graph [rankdir=TB, nodesep=0.7, ranksep=0.55, bgcolor=\"white\", labelloc=t,\n"
        << "         fontname=\"Helvetica\", fontsize=16,\n"
        << "         label=\"" << escaparDot(titulo) << "\\nArtistas: " << totalArtistas
        << " | Obras: " << totalObras << "\"];\n";
    dot << "  node [shape=box, style=\"rounded,filled\", fontname=\"Helvetica\", fontsize=10];\n";
    dot << "  edge [arrowsize=0.6, penwidth=1.1, color=\"#3C6E9F\", fontname=\"Helvetica\", fontsize=9];\n\n";

    if (cabeza == nullptr) {
        dot << "  VACIA [shape=note, style=filled, fillcolor=\"#F2F2F2\", label=\"La lista no tiene artistas\"];\n";
        dot << "}\n";
        return dot.str();
    }

    // Nodos de la cabecera, todos en la misma fila del dibujo.
    dot << "  // Cabecera circular de artistas\n";
    dot << "  { rank=same;";
    const NodoArtista *artista = cabeza;
    do {
        dot << " " << idNodoArtista(artista) << ";";
        artista = artista->siguiente;
    } while (artista != cabeza);
    dot << " }\n";

    artista = cabeza;
    do {
        dot << "  " << idNodoArtista(artista) << " [fillcolor=\"#FFD580\", color=\"#C9A227\", label=\"Artista: "
            << escaparDot(artista->nombre) << "\\nID: " << artista->idArtista << "\\nObras: "
            << artista->cantidadObras << "\"];\n";
        artista = artista->siguiente;
    } while (artista != cabeza);

    // Enlaces de la cabecera: dibujamos los punteros reales "siguiente" y "anterior".
    // Los que cierran el círculo (último -> primero y primero -> último) van punteados y no
    // afectan el acomodo, para que Graphviz los dibuje como un arco por encima de la fila.
    dot << "\n  // Enlaces de la cabecera (siguiente y anterior)\n";
    artista = cabeza;
    do {
        const bool cierraSiguiente = artista->siguiente == cabeza;
        dot << "  " << idNodoArtista(artista) << " -> " << idNodoArtista(artista->siguiente)
            << " [color=\"#3C6E9F\"" << (cierraSiguiente ? ", style=dashed, constraint=false, xlabel=\"sig\"" : "")
            << "];\n";
        const bool cierraAnterior = artista == cabeza;
        dot << "  " << idNodoArtista(artista) << " -> " << idNodoArtista(artista->anterior)
            << " [color=\"#8E8E8E\"" << (cierraAnterior ? ", style=dashed, constraint=false, xlabel=\"ant\"" : "")
            << "];\n";
        artista = artista->siguiente;
    } while (artista != cabeza);

    // Listas internas: cada obra debajo de su artista, enlazadas en ambos sentidos.
    dot << "\n  // Listas dobles de obras\n";
    artista = cabeza;
    do {
        for (const NodoObra *nodo = artista->primeraObra; nodo != nullptr; nodo = nodo->siguiente) {
            const Obra *obra = nodo->obra;
            dot << "  " << idNodoObra(obra) << " [fillcolor=\"" << colorEstado(obra->estado)
                << "\", color=\"#5B7DB1\", label=\"" << obra->codigo() << "\\nObra: " << escaparDot(obra->nombre)
                << "\\nEstado: " << estadoATexto(obra->estado) << "\\nPíxeles: " << obra->lienzo->cantidadPixeles()
                << " (" << obra->lienzo->alto() << " x " << obra->lienzo->ancho() << ")\"];\n";
        }
        if (artista->primeraObra != nullptr) {
            dot << "  " << idNodoArtista(artista) << " -> " << idNodoObra(artista->primeraObra->obra) << ";\n";
        }
        for (const NodoObra *nodo = artista->primeraObra; nodo != nullptr && nodo->siguiente != nullptr;
             nodo = nodo->siguiente) {
            dot << "  " << idNodoObra(nodo->obra) << " -> " << idNodoObra(nodo->siguiente->obra)
                << " [dir=both];\n";
        }
        artista = artista->siguiente;
    } while (artista != cabeza);

    dot << "}\n";
    return dot.str();
}

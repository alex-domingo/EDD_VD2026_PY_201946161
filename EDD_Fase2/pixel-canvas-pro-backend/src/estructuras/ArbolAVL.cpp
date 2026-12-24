#include "estructuras/ArbolAVL.h"

#include <cctype>
#include <sstream>
#include <stdexcept>
#include <utility>

#include <json.hpp>

// =============================================================================================
// Nodos y conteo de rotaciones
// =============================================================================================

std::string eventoAClave(TipoEvento tipo) {
    switch (tipo) {
        case TipoEvento::Aprobada: return "APROBADA";
        case TipoEvento::Rechazada: return "RECHAZADA";
        case TipoEvento::Vendida: return "VENDIDA";
        case TipoEvento::Eliminada: return "ELIMINADA";
    }
    return "DESCONOCIDO";
}

NodoEvento::NodoEvento(TipoEvento tipo, std::string texto)
    : tipo(tipo), texto(std::move(texto)) {
}

NodoAVL::NodoAVL(int idObra, std::string nombre, EstadoObra estado, int idArtista, int ordenEvaluacion)
    : idObra(idObra), nombre(std::move(nombre)), estado(estado), idArtista(idArtista),
      ordenEvaluacion(ordenEvaluacion) {
    if (estado == EstadoObra::Aceptado) {
        agregarEvento(TipoEvento::Aprobada, "Aprobada");
    } else {
        agregarEvento(TipoEvento::Rechazada, "Rechazada");
    }
}

NodoAVL::~NodoAVL() {
    while (primerEvento != nullptr) {
        NodoEvento *siguiente = primerEvento->siguiente;
        delete primerEvento;
        primerEvento = siguiente;
    }
    ultimoEvento = nullptr;
}

void NodoAVL::agregarEvento(TipoEvento tipo, const std::string &texto) {
    auto *nuevo = new NodoEvento(tipo, texto);
    if (ultimoEvento == nullptr) {
        primerEvento = nuevo;
    } else {
        ultimoEvento->siguiente = nuevo;
    }
    ultimoEvento = nuevo;
}

std::string NodoAVL::codigo() const {
    return Obra::formatearCodigo(idObra);
}

int ConteoRotaciones::total() const {
    return simpleIzquierda + simpleDerecha + dobleIzquierdaDerecha + dobleDerechaIzquierda;
}

std::string colorEstadoBitacora(EstadoObra estado) {
    switch (estado) {
        case EstadoObra::Aceptado: return "#8FD694";
        case EstadoObra::Rechazado: return "#F28B82";
        default: return "#D9D9D9";
    }
}

std::string colorEvento(TipoEvento tipo) {
    switch (tipo) {
        case TipoEvento::Aprobada: return colorEstadoBitacora(EstadoObra::Aceptado);
        case TipoEvento::Rechazada: return colorEstadoBitacora(EstadoObra::Rechazado);
        case TipoEvento::Vendida: return "#8AB4F8";
        case TipoEvento::Eliminada: return "#D9D9D9";
    }
    return "#D9D9D9";
}

// Funciones que trabajan sobre un subárbol. Las dejamos fuera de la clase porque solo las
// necesitamos aquí.
namespace {
    int alturaDe(const NodoAVL *nodo) {
        return nodo == nullptr ? 0 : nodo->altura;
    }

    // Recalculamos la altura de un nodo a partir de la de sus hijos (que ya deben estar al día).
    void actualizarAltura(NodoAVL *nodo) {
        const int izquierda = alturaDe(nodo->izquierdo);
        const int derecha = alturaDe(nodo->derecho);
        nodo->altura = 1 + (izquierda > derecha ? izquierda : derecha);
    }
}

int NodoAVL::factorEquilibrio() const {
    return alturaDe(derecho) - alturaDe(izquierdo);
}

namespace {
    // -----------------------------------------------------------------------------------------
    // Rotaciones simples. Cada una devuelve la nueva raíz del subárbol para que el padre la
    // enganche en su lugar.
    // -----------------------------------------------------------------------------------------

    // El hijo derecho sube a la raíz del subárbol y el nodo baja a su izquierda. El subárbol B
    // (los menores del hijo) cambia de dueño: pasa a ser el derecho del nodo.
    //
    //      nodo                      hijo
    //     /    \  .                /    \  .
    //    A     hijo      ==>     nodo     C
    //         /    \  .         /    \  .
    //        B      C          A      B
    NodoAVL *rotarIzquierda(NodoAVL *nodo) {
        NodoAVL *hijo = nodo->derecho;
        nodo->derecho = hijo->izquierdo;
        hijo->izquierdo = nodo;
        // Primero el nodo, que quedó abajo, y luego el hijo, que ahora es su padre.
        actualizarAltura(nodo);
        actualizarAltura(hijo);
        return hijo;
    }

    // Es el espejo de rotarIzquierda: el hijo izquierdo sube y el subárbol B pasa a ser el
    // izquierdo del nodo.
    //
    //         nodo                hijo
    //        /    \  .           /    \  .
    //      hijo    C    ==>     A     nodo
    //     /    \  .                   /    \  .
    //    A      B                   B      C
    NodoAVL *rotarDerecha(NodoAVL *nodo) {
        NodoAVL *hijo = nodo->izquierdo;
        nodo->izquierdo = hijo->derecho;
        hijo->derecho = nodo;
        actualizarAltura(nodo);
        actualizarAltura(hijo);
        return hijo;
    }

    // Revisamos el FE del nodo (con FE = der - izq) y aplicamos la rotación que corresponda.
    // Devolvemos la nueva raíz del subárbol.
    NodoAVL *balancear(NodoAVL *nodo, ConteoRotaciones &conteo) {
        actualizarAltura(nodo);
        const int fe = nodo->factorEquilibrio();

        if (fe < -1) {
            // Pesa a la izquierda.
            if (nodo->izquierdo->factorEquilibrio() > 0) {
                // El hijo izquierdo pesa a la derecha (zigzag): rotación doble izquierda-derecha.
                nodo->izquierdo = rotarIzquierda(nodo->izquierdo);
                ++conteo.dobleIzquierdaDerecha;
            } else {
                ++conteo.simpleDerecha;
            }
            return rotarDerecha(nodo);
        }
        if (fe > 1) {
            // Pesa a la derecha.
            if (nodo->derecho->factorEquilibrio() < 0) {
                // El hijo derecho pesa a la izquierda (zigzag): rotación doble derecha-izquierda.
                nodo->derecho = rotarDerecha(nodo->derecho);
                ++conteo.dobleDerechaIzquierda;
            } else {
                ++conteo.simpleIzquierda;
            }
            return rotarIzquierda(nodo);
        }
        return nodo;
    }

    // Bajamos como en un BST, colgamos el nodo nuevo y, al regresar de la recursión, balanceamos
    // cada ancestro. Ya sabemos que el id no se repite porque lo revisó motivoRechazo.
    NodoAVL *insertarEn(NodoAVL *nodo, NodoAVL *nuevo, ConteoRotaciones &conteo) {
        if (nodo == nullptr) return nuevo;
        if (nuevo->idObra < nodo->idObra) {
            nodo->izquierdo = insertarEn(nodo->izquierdo, nuevo, conteo);
        } else {
            nodo->derecho = insertarEn(nodo->derecho, nuevo, conteo);
        }
        return balancear(nodo, conteo);
    }

    void liberar(NodoAVL *nodo) {
        if (nodo == nullptr) return;
        // Postorden: primero los hijos y al final el nodo.
        liberar(nodo->izquierdo);
        liberar(nodo->derecho);
        delete nodo;
    }

    void recorrerNodo(const NodoAVL *nodo, Recorrido recorrido, const std::function<void(const NodoAVL &)> &visitar) {
        if (nodo == nullptr) return;
        if (recorrido == Recorrido::Preorden) visitar(*nodo);
        recorrerNodo(nodo->izquierdo, recorrido, visitar);
        if (recorrido == Recorrido::Inorden) visitar(*nodo);
        recorrerNodo(nodo->derecho, recorrido, visitar);
        if (recorrido == Recorrido::Postorden) visitar(*nodo);
    }

    bool soloEspacios(const std::string &texto) {
        for (char c : texto) {
            if (!std::isspace(static_cast<unsigned char>(c))) return false;
        }
        return true;
    }
}

// =============================================================================================
// Construcción y destrucción
// =============================================================================================

ArbolAVL::~ArbolAVL() {
    limpiar();
}

void ArbolAVL::limpiar() {
    liberar(raizArbol);
    raizArbol = nullptr;
    totalObras = 0;
    ultimoOrden = 0;
    conteoRotaciones = ConteoRotaciones();
}

// =============================================================================================
// Inserción
// =============================================================================================

std::string ArbolAVL::motivoRechazo(int idObra, const std::string &nombre, EstadoObra estado) const {
    if (idObra <= 0) return "El id de la obra debe ser un número entero positivo";
    if (soloEspacios(nombre)) return "El nombre de la obra no puede estar vacío";
    if (estado != EstadoObra::Aceptado && estado != EstadoObra::Rechazado) {
        return "Solo entran a la bitácora obras evaluadas (Aceptado o Rechazado); " +
               Obra::formatearCodigo(idObra) + " está en " + estadoATexto(estado);
    }
    if (contiene(idObra)) return "La obra " + Obra::formatearCodigo(idObra) + " ya está en la bitácora";
    return "";
}

const NodoAVL *ArbolAVL::insertar(int idObra, const std::string &nombre, EstadoObra estado, int idArtista) {
    const std::string motivo = motivoRechazo(idObra, nombre, estado);
    if (!motivo.empty()) {
        throw std::invalid_argument(motivo);
    }

    auto *nuevo = new NodoAVL(idObra, nombre, estado, idArtista, ultimoOrden + 1);
    raizArbol = insertarEn(raizArbol, nuevo, conteoRotaciones);
    ++ultimoOrden;
    ++totalObras;
    // Las rotaciones mueven nodos completos (no copian datos), así que el puntero sigue válido.
    return nuevo;
}

const NodoAVL *ArbolAVL::registrarEvaluacion(const Obra &obra) {
    return insertar(obra.id, obra.nombre, obra.estado, obra.idArtista);
}

// =============================================================================================
// Eventos del Marketplace
// =============================================================================================

std::string ArbolAVL::motivoRechazoEvento(int idObra) const {
    const NodoAVL *nodo = buscar(idObra);
    if (nodo == nullptr) return "La obra " + Obra::formatearCodigo(idObra) + " no está en la bitácora";
    switch (nodo->ultimoEvento->tipo) {
        case TipoEvento::Aprobada: return "";
        case TipoEvento::Rechazada: return "La obra " + nodo->codigo() + " fue rechazada";
        case TipoEvento::Vendida: return "La obra " + nodo->codigo() + " ya se vendió";
        case TipoEvento::Eliminada: return "El administrador ya eliminó la obra " + nodo->codigo();
    }
    return "La obra " + nodo->codigo() + " tiene un evento desconocido";
}

const NodoAVL *ArbolAVL::registrarEvento(int idObra, TipoEvento tipo, const std::string &texto) {
    const std::string motivo = motivoRechazoEvento(idObra);
    if (!motivo.empty()) {
        throw std::invalid_argument(motivo);
    }
    // El nodo es nuestro; buscar lo devuelve const solo para proteger a quien consulta desde fuera.
    auto *nodo = const_cast<NodoAVL *>(buscar(idObra));
    nodo->agregarEvento(tipo, texto);
    return nodo;
}

const NodoAVL *ArbolAVL::registrarVenta(int idObra, const std::string &artista, const std::string &comprador) {
    if (soloEspacios(artista) || soloEspacios(comprador)) {
        throw std::invalid_argument("La venta necesita el nombre del artista y el del comprador");
    }
    return registrarEvento(idObra, TipoEvento::Vendida, "vendida de " + artista + " a " + comprador);
}

const NodoAVL *ArbolAVL::registrarRetiro(int idObra) {
    return registrarEvento(idObra, TipoEvento::Eliminada, "El admin ha eliminado la obra");
}

// =============================================================================================
// Búsqueda
// =============================================================================================

const NodoAVL *ArbolAVL::buscar(int idObra) const {
    const NodoAVL *actual = raizArbol;
    while (actual != nullptr) {
        if (idObra == actual->idObra) return actual;
        actual = idObra < actual->idObra ? actual->izquierdo : actual->derecho;
    }
    return nullptr;
}

bool ArbolAVL::contiene(int idObra) const {
    return buscar(idObra) != nullptr;
}

// =============================================================================================
// Recorridos y consultas
// =============================================================================================

void ArbolAVL::recorrer(Recorrido recorrido, const std::function<void(const NodoAVL &)> &visitar) const {
    recorrerNodo(raizArbol, recorrido, visitar);
}

void ArbolAVL::preorden(const std::function<void(const NodoAVL &)> &visitar) const {
    recorrer(Recorrido::Preorden, visitar);
}

void ArbolAVL::inorden(const std::function<void(const NodoAVL &)> &visitar) const {
    recorrer(Recorrido::Inorden, visitar);
}

void ArbolAVL::postorden(const std::function<void(const NodoAVL &)> &visitar) const {
    recorrer(Recorrido::Postorden, visitar);
}

bool ArbolAVL::estaVacio() const {
    return raizArbol == nullptr;
}

int ArbolAVL::cantidad() const {
    return totalObras;
}

int ArbolAVL::contarPorEstado(EstadoObra estado) const {
    int total = 0;
    recorrer(Recorrido::Inorden, [&](const NodoAVL &nodo) {
        if (nodo.estado == estado) ++total;
    });
    return total;
}

int ArbolAVL::contarPorUltimoEvento(TipoEvento tipo) const {
    int total = 0;
    recorrer(Recorrido::Inorden, [&](const NodoAVL &nodo) {
        if (nodo.ultimoEvento->tipo == tipo) ++total;
    });
    return total;
}

int ArbolAVL::altura() const {
    return alturaDe(raizArbol);
}

const NodoAVL *ArbolAVL::raiz() const {
    return raizArbol;
}

const ConteoRotaciones &ArbolAVL::rotaciones() const {
    return conteoRotaciones;
}

// =============================================================================================
// JSON
// =============================================================================================

std::string ArbolAVL::recorridoJson(Recorrido recorrido, int sangria) const {
    using json_ordenado = nlohmann::ordered_json;
    json_ordenado obras = json_ordenado::array();
    int posicion = 0;
    recorrer(recorrido, [&](const NodoAVL &nodo) {
        json_ordenado eventos = json_ordenado::array();
        for (const NodoEvento *evento = nodo.primerEvento; evento != nullptr; evento = evento->siguiente) {
            eventos.push_back({{"tipo", eventoAClave(evento->tipo)}, {"texto", evento->texto}});
        }
        obras.push_back({
            {"posicion", ++posicion},
            {"id", nodo.idObra},
            {"codigo", nodo.codigo()},
            {"nombre", nodo.nombre},
            {"estado", estadoAClave(nodo.estado)},
            {"estadoTexto", estadoATexto(nodo.estado)},
            {"idArtista", nodo.idArtista},
            {"ordenEvaluacion", nodo.ordenEvaluacion},
            {"altura", nodo.altura},
            {"factorEquilibrio", nodo.factorEquilibrio()},
            {"eventos", eventos},
        });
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

    std::string idNodo(const NodoAVL *nodo) {
        return "A" + std::to_string(nodo->idObra);
    }

    // Escribimos el nodo y sus aristas, y seguimos con los hijos (preorden).
    // Igual que en el BST, cuando falta un hijo agregamos un nodo invisible en ese lado para que
    // Graphviz respete cuál es el izquierdo y cuál el derecho.
    void escribirNodo(std::ostringstream &dot, const NodoAVL *nodo) {
        const NodoEvento *ultimo = nodo->ultimoEvento;
        dot << "  " << idNodo(nodo) << " [fillcolor=\"" << colorEvento(ultimo->tipo) << "\", label=\""
            << nodo->codigo() << "\\n" << escaparDot(nodo->nombre) << "\\n" << estadoATexto(nodo->estado);
        // Si el último evento es la evaluación no lo repetimos: ya lo dice el estado.
        if (ultimo != nodo->primerEvento) {
            dot << "\\n" << escaparDot(ultimo->texto);
        }
        dot << "\\nFE: " << nodo->factorEquilibrio() << "\"];\n";

        if (nodo->izquierdo == nullptr && nodo->derecho == nullptr) return;

        if (nodo->izquierdo != nullptr) {
            dot << "  " << idNodo(nodo) << " -> " << idNodo(nodo->izquierdo) << ";\n";
        } else {
            dot << "  " << idNodo(nodo) << "_izq [style=invis, label=\"\", width=0.3];\n";
            dot << "  " << idNodo(nodo) << " -> " << idNodo(nodo) << "_izq [style=invis];\n";
        }
        if (nodo->derecho != nullptr) {
            dot << "  " << idNodo(nodo) << " -> " << idNodo(nodo->derecho) << ";\n";
        } else {
            dot << "  " << idNodo(nodo) << "_der [style=invis, label=\"\", width=0.3];\n";
            dot << "  " << idNodo(nodo) << " -> " << idNodo(nodo) << "_der [style=invis];\n";
        }

        if (nodo->izquierdo != nullptr) escribirNodo(dot, nodo->izquierdo);
        if (nodo->derecho != nullptr) escribirNodo(dot, nodo->derecho);
    }
}

std::string ArbolAVL::generarDot(const std::string &titulo) const {
    std::ostringstream dot;
    dot << "digraph ArbolAVL {\n";
    dot << "  graph [rankdir=TB, nodesep=0.4, ranksep=0.6, bgcolor=\"white\", labelloc=t,\n"
        << "         fontname=\"Helvetica\", fontsize=16,\n"
        << "         label=\"" << escaparDot(titulo) << "\\nObras evaluadas: " << totalObras
        << " (aceptadas: " << contarPorEstado(EstadoObra::Aceptado)
        << ", rechazadas: " << contarPorEstado(EstadoObra::Rechazado) << ") | Altura: " << altura()
        << "\\nVendidas: " << contarPorUltimoEvento(TipoEvento::Vendida)
        << " | Eliminadas por el admin: " << contarPorUltimoEvento(TipoEvento::Eliminada)
        << "\\nFE = altura(der) - altura(izq) | Rotaciones: " << conteoRotaciones.total() << "\"];\n";
    dot << "  node [shape=box, style=\"rounded,filled\", fontname=\"Helvetica\", fontsize=10, color=\"#555555\"];\n";
    dot << "  edge [arrowsize=0.6, penwidth=1.1, color=\"#3C6E9F\"];\n\n";

    // Leyenda de colores, en una caja aparte.
    dot << "  subgraph cluster_leyenda {\n";
    dot << "    label=\"Estado de la obra\"; fontsize=11; style=\"rounded\"; color=\"#AAAAAA\";\n";
    dot << "    L_aceptado [fillcolor=\"" << colorEstadoBitacora(EstadoObra::Aceptado) << "\", label=\"Aceptado\"];\n";
    dot << "    L_rechazado [fillcolor=\"" << colorEstadoBitacora(EstadoObra::Rechazado) << "\", label=\"Rechazado\"];\n";
    dot << "    L_vendida [fillcolor=\"" << colorEvento(TipoEvento::Vendida) << "\", label=\"Vendida\"];\n";
    dot << "    L_eliminada [fillcolor=\"" << colorEvento(TipoEvento::Eliminada)
        << "\", label=\"Eliminada por el admin\"];\n";
    dot << "    { rank=same; L_aceptado; L_rechazado; L_vendida; L_eliminada; }\n";
    dot << "    L_aceptado -> L_rechazado -> L_vendida -> L_eliminada [style=invis];\n";
    dot << "  }\n\n";

    if (raizArbol == nullptr) {
        dot << "  VACIO [shape=note, fillcolor=\"#F2F2F2\", label=\"La bitácora no tiene obras evaluadas\"];\n";
    } else {
        escribirNodo(dot, raizArbol);
    }

    dot << "}\n";
    return dot.str();
}

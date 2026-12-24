#include "estructuras/ArbolB.h"

#include <sstream>
#include <stdexcept>

// =============================================================================================
// Nodo y funciones de apoyo
// =============================================================================================

bool NodoB::esHoja() const {
    return hijos[0] == nullptr;
}

namespace {
    // Orden de las claves: primero el precio y, si empatan, el id de la obra.
    bool esMenor(const Publicacion &a, const Publicacion &b) {
        if (a.precioCentavos != b.precioCentavos) return a.precioCentavos < b.precioCentavos;
        return a.idObra < b.idObra;
    }

    // Posición de la primera clave que no es menor que la buscada. Si la clave está en este nodo,
    // está ahí; si no, ese es también el número del hijo por el que hay que bajar.
    int posicionDe(const NodoB *nodo, const Publicacion &buscada) {
        int i = 0;
        while (i < nodo->cantidadClaves && esMenor(nodo->claves[i], buscada)) ++i;
        return i;
    }

    bool estaEn(const NodoB *nodo, int posicion, const Publicacion &buscada) {
        return posicion < nodo->cantidadClaves && !esMenor(buscada, nodo->claves[posicion]);
    }

    // Abrimos espacio en "posicion" y ponemos la clave con el hijo que va a su derecha.
    void insertarClave(NodoB *nodo, int posicion, const Publicacion &clave, NodoB *hijoDerecho) {
        for (int i = nodo->cantidadClaves; i > posicion; --i) {
            nodo->claves[i] = nodo->claves[i - 1];
            nodo->hijos[i + 1] = nodo->hijos[i];
        }
        nodo->claves[posicion] = clave;
        nodo->hijos[posicion + 1] = hijoDerecho;
        ++nodo->cantidadClaves;
    }

    // Quitamos la clave de "posicion" y el enlace al hijo de su derecha, y cerramos el espacio.
    void quitarClave(NodoB *nodo, int posicion) {
        for (int i = posicion; i < nodo->cantidadClaves - 1; ++i) {
            nodo->claves[i] = nodo->claves[i + 1];
            nodo->hijos[i + 1] = nodo->hijos[i + 2];
        }
        nodo->hijos[nodo->cantidadClaves] = nullptr;
        --nodo->cantidadClaves;
        nodo->claves[nodo->cantidadClaves] = Publicacion();
    }

    void liberar(NodoB *nodo) {
        if (nodo == nullptr) return;
        // Postorden: primero los hijos y al final el nodo.
        for (int i = 0; i <= nodo->cantidadClaves; ++i) liberar(nodo->hijos[i]);
        delete nodo;
    }

    int contarNodos(const NodoB *nodo) {
        if (nodo == nullptr) return 0;
        int total = 1;
        for (int i = 0; i <= nodo->cantidadClaves; ++i) total += contarNodos(nodo->hijos[i]);
        return total;
    }
}

// =============================================================================================
// Destrucción
// =============================================================================================

ArbolB::~ArbolB() {
    limpiar();
}

void ArbolB::limpiar() {
    liberar(raizArbol);
    raizArbol = nullptr;
    totalPublicaciones = 0;
    conteoOperaciones = ConteoArbolB();
}

// =============================================================================================
// Inserción
// =============================================================================================

namespace {
    // Partimos un nodo que llegó a 5 claves. La del medio sube al padre, las dos menores se quedan
    // en el nodo y las dos mayores pasan a uno nuevo, que devolvemos.
    //
    //                                        [ C ]          <- sube al padre
    //   [ A | B | C | D | E ]     ==>       /     \  .
    //                                 [ A | B ]  [ D | E ]
    NodoB *dividir(NodoB *nodo, Publicacion &claveQueSube) {
        const int medio = nodo->cantidadClaves / 2;
        const int total = nodo->cantidadClaves;
        auto *derecho = new NodoB;

        claveQueSube = nodo->claves[medio];
        derecho->hijos[0] = nodo->hijos[medio + 1];
        for (int i = medio + 1; i < total; ++i) {
            insertarClave(derecho, derecho->cantidadClaves, nodo->claves[i], nodo->hijos[i + 1]);
        }

        // Limpiamos lo que se movió para no dejar dos nodos apuntando al mismo hijo.
        for (int i = medio; i < total; ++i) {
            nodo->claves[i] = Publicacion();
            nodo->hijos[i + 1] = nullptr;
        }
        nodo->cantidadClaves = medio;
        return derecho;
    }

    // Bajamos hasta la hoja que corresponde y, al regresar de la recursión, dividimos los nodos que
    // se pasaron de 4 claves. Si este nodo se dividió devolvemos su nueva mitad derecha y dejamos en
    // claveQueSube la clave para el padre; si no, devolvemos nullptr.
    NodoB *insertarEn(NodoB *nodo, const Publicacion &nueva, Publicacion &claveQueSube, ConteoArbolB &conteo) {
        const int posicion = posicionDe(nodo, nueva);
        if (nodo->esHoja()) {
            insertarClave(nodo, posicion, nueva, nullptr);
        } else {
            Publicacion claveDelHijo;
            NodoB *mitad = insertarEn(nodo->hijos[posicion], nueva, claveDelHijo, conteo);
            if (mitad == nullptr) return nullptr;
            insertarClave(nodo, posicion, claveDelHijo, mitad);
        }

        if (nodo->cantidadClaves <= NodoB::MAXIMO_CLAVES) return nullptr;
        ++conteo.divisiones;
        return dividir(nodo, claveQueSube);
    }
}

std::string ArbolB::motivoRechazo(const Obra &obra, long long precioCentavos) const {
    if (precioCentavos <= 0) return "El precio debe ser mayor que cero";
    if (buscar(precioCentavos, obra.id) != nullptr) {
        return "La obra " + obra.codigo() + " ya está publicada en " + formatearQuetzales(precioCentavos);
    }
    return "";
}

void ArbolB::insertar(const Obra &obra, long long precioCentavos) {
    const std::string motivo = motivoRechazo(obra, precioCentavos);
    if (!motivo.empty()) {
        throw std::invalid_argument(motivo);
    }

    if (raizArbol == nullptr) raizArbol = new NodoB;
    Publicacion claveQueSube;
    NodoB *mitad = insertarEn(raizArbol, Publicacion{precioCentavos, obra.id, &obra}, claveQueSube, conteoOperaciones);
    if (mitad != nullptr) {
        // Se dividió la raíz: creamos una nueva encima. Es la única forma en que el árbol crece.
        auto *nuevaRaiz = new NodoB;
        nuevaRaiz->hijos[0] = raizArbol;
        insertarClave(nuevaRaiz, 0, claveQueSube, mitad);
        raizArbol = nuevaRaiz;
    }
    ++totalPublicaciones;
}

// =============================================================================================
// Eliminación
// =============================================================================================

namespace {
    // El hermano izquierdo presta su clave mayor. No pasa directo: sube al padre, y la que estaba
    // en el padre baja al hijo, para no romper el orden.
    //
    //         [ D ]                        [ C ]
    //        /     \  .         ==>       /     \  .
    //   [ A | B | C ]  [ E ]        [ A | B ]  [ D | E ]
    void pedirAlIzquierdo(NodoB *padre, int indice) {
        NodoB *hijo = padre->hijos[indice];
        NodoB *hermano = padre->hijos[indice - 1];
        const int ultima = hermano->cantidadClaves - 1;

        // El último hijo del hermano pasa a ser el primero del hijo.
        NodoB *subarbol = hermano->hijos[ultima + 1];
        insertarClave(hijo, 0, padre->claves[indice - 1], hijo->hijos[0]);
        hijo->hijos[0] = subarbol;
        padre->claves[indice - 1] = hermano->claves[ultima];
        quitarClave(hermano, ultima);
    }

    // Es el espejo de pedirAlIzquierdo: el hermano derecho presta su clave menor.
    void pedirAlDerecho(NodoB *padre, int indice) {
        NodoB *hijo = padre->hijos[indice];
        NodoB *hermano = padre->hijos[indice + 1];

        // El primer hijo del hermano pasa a ser el último del hijo.
        insertarClave(hijo, hijo->cantidadClaves, padre->claves[indice], hermano->hijos[0]);
        padre->claves[indice] = hermano->claves[0];
        hermano->hijos[0] = hermano->hijos[1];
        quitarClave(hermano, 0);
    }

    // Unimos hijos[indice], la clave del padre que los separa y hijos[indice + 1] en un solo nodo.
    // El padre pierde una clave, así que después también hay que revisarlo a él.
    //
    //          [ C | F ]                          [ F ]
    //         /    |    \  .          ==>        /     \  .
    //   [ A | B ] [ D ] [ G | H ]     [ A | B | C | D ] [ G | H ]
    void fusionar(NodoB *padre, int indice) {
        NodoB *izquierdo = padre->hijos[indice];
        NodoB *derecho = padre->hijos[indice + 1];

        insertarClave(izquierdo, izquierdo->cantidadClaves, padre->claves[indice], derecho->hijos[0]);
        for (int i = 0; i < derecho->cantidadClaves; ++i) {
            insertarClave(izquierdo, izquierdo->cantidadClaves, derecho->claves[i], derecho->hijos[i + 1]);
        }
        quitarClave(padre, indice);
        delete derecho;
    }

    // Si el hijo quedó con menos de 2 claves, primero intentamos el préstamo, que no cambia la
    // cantidad de nodos. Solo fusionamos si ningún hermano vecino tiene claves de sobra.
    void repararHijo(NodoB *padre, int indice, ConteoArbolB &conteo) {
        if (padre->hijos[indice]->cantidadClaves >= NodoB::MINIMO_CLAVES) return;

        const bool hayIzquierdo = indice > 0;
        const bool hayDerecho = indice < padre->cantidadClaves;
        if (hayIzquierdo && padre->hijos[indice - 1]->cantidadClaves > NodoB::MINIMO_CLAVES) {
            pedirAlIzquierdo(padre, indice);
            ++conteo.prestamos;
        } else if (hayDerecho && padre->hijos[indice + 1]->cantidadClaves > NodoB::MINIMO_CLAVES) {
            pedirAlDerecho(padre, indice);
            ++conteo.prestamos;
        } else {
            fusionar(padre, hayIzquierdo ? indice - 1 : indice);
            ++conteo.fusiones;
        }
    }

    // Bajamos hasta la clave y, al regresar de la recursión, reparamos cada hijo que quedó corto.
    bool eliminarEn(NodoB *nodo, const Publicacion &buscada, ConteoArbolB &conteo) {
        const int posicion = posicionDe(nodo, buscada);
        const bool encontrada = estaEn(nodo, posicion, buscada);
        if (nodo->esHoja()) {
            if (encontrada) quitarClave(nodo, posicion);
            return encontrada;
        }

        bool eliminada = true;
        if (encontrada) {
            // En un nodo interno la clave separa dos hijos y no podemos quitarla sin más. La
            // reemplazamos por su predecesora (la mayor del hijo izquierdo), que siempre está en una
            // hoja, y eliminamos la predecesora de ahí.
            const NodoB *hoja = nodo->hijos[posicion];
            while (!hoja->esHoja()) hoja = hoja->hijos[hoja->cantidadClaves];
            const Publicacion predecesora = hoja->claves[hoja->cantidadClaves - 1];
            nodo->claves[posicion] = predecesora;
            eliminarEn(nodo->hijos[posicion], predecesora, conteo);
        } else {
            eliminada = eliminarEn(nodo->hijos[posicion], buscada, conteo);
        }
        repararHijo(nodo, posicion, conteo);
        return eliminada;
    }
}

bool ArbolB::eliminar(long long precioCentavos, int idObra) {
    if (raizArbol == nullptr) return false;
    if (!eliminarEn(raizArbol, Publicacion{precioCentavos, idObra, nullptr}, conteoOperaciones)) return false;
    --totalPublicaciones;

    if (raizArbol->cantidadClaves == 0) {
        // La raíz se quedó sin claves: su único hijo (o nullptr, si era hoja) toma su lugar.
        // Es la única forma en que el árbol pierde altura.
        NodoB *anterior = raizArbol;
        raizArbol = raizArbol->hijos[0];
        delete anterior;
    }
    return true;
}

// =============================================================================================
// Búsqueda
// =============================================================================================

const Publicacion *ArbolB::buscar(long long precioCentavos, int idObra) const {
    const Publicacion buscada{precioCentavos, idObra, nullptr};
    const NodoB *nodo = raizArbol;
    while (nodo != nullptr) {
        const int posicion = posicionDe(nodo, buscada);
        if (estaEn(nodo, posicion, buscada)) return &nodo->claves[posicion];
        nodo = nodo->hijos[posicion];
    }
    return nullptr;
}

namespace {
    int recorrerRango(const NodoB *nodo, long long minimo, long long maximo,
                      const std::function<void(const Publicacion &)> &visitar) {
        if (nodo == nullptr) return 0;
        int revisados = 1;

        // Saltamos las claves más baratas que el mínimo, junto con los hijos a su izquierda.
        int i = 0;
        while (i < nodo->cantidadClaves && nodo->claves[i].precioCentavos < minimo) ++i;

        // Desde ahí vamos en inorden hasta la primera clave más cara que el máximo.
        for (; i < nodo->cantidadClaves; ++i) {
            revisados += recorrerRango(nodo->hijos[i], minimo, maximo, visitar);
            if (nodo->claves[i].precioCentavos > maximo) return revisados;
            visitar(nodo->claves[i]);
        }
        return revisados + recorrerRango(nodo->hijos[i], minimo, maximo, visitar);
    }
}

int ArbolB::buscarPorRango(long long precioMinimo, long long precioMaximo,
                           const std::function<void(const Publicacion &)> &visitar) const {
    if (precioMinimo > precioMaximo) {
        throw std::invalid_argument("El precio mínimo no puede ser mayor que el máximo");
    }
    return recorrerRango(raizArbol, precioMinimo, precioMaximo, visitar);
}

// =============================================================================================
// Recorrido y consultas
// =============================================================================================

void ArbolB::recorrer(const std::function<void(const Publicacion &)> &visitar) const {
    // Todos los precios son mayores que cero, así que este rango los incluye a todos.
    recorrerRango(raizArbol, 0, SIN_PRECIO_MAXIMO, visitar);
}

bool ArbolB::estaVacio() const {
    return raizArbol == nullptr;
}

int ArbolB::cantidad() const {
    return totalPublicaciones;
}

int ArbolB::cantidadNodos() const {
    return contarNodos(raizArbol);
}

int ArbolB::altura() const {
    // Todas las hojas están al mismo nivel: basta con bajar por el primer hijo.
    int niveles = 0;
    for (const NodoB *nodo = raizArbol; nodo != nullptr; nodo = nodo->hijos[0]) ++niveles;
    return niveles;
}

const NodoB *ArbolB::raiz() const {
    return raizArbol;
}

const ConteoArbolB &ArbolB::conteo() const {
    return conteoOperaciones;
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

    // Las etiquetas de los nodos son tablas HTML, así que se escapan distinto que un texto normal.
    std::string escaparHtml(const std::string &texto) {
        std::string resultado;
        for (char c : texto) {
            switch (c) {
                case '&': resultado += "&amp;"; break;
                case '<': resultado += "&lt;"; break;
                case '>': resultado += "&gt;"; break;
                case '"': resultado += "&quot;"; break;
                default: resultado += c;
            }
        }
        return resultado;
    }

    // Cada nodo se llama como su primera clave, que no se repite en el árbol.
    std::string idNodo(const NodoB *nodo) {
        return "B" + std::to_string(nodo->claves[0].precioCentavos) + "_" + std::to_string(nodo->claves[0].idObra);
    }

    // Escribimos el nodo como una tabla de dos filas (claves arriba y punteros abajo), luego sus
    // aristas y después los hijos.
    void escribirNodo(std::ostringstream &dot, const NodoB *nodo) {
        dot << "  " << idNodo(nodo) << " [label=<<TABLE STYLE=\"ROUNDED\" BORDER=\"1\" CELLBORDER=\"0\" CELLSPACING=\"0\" "
            << "CELLPADDING=\"0\" COLOR=\"#2F6B3A\" BGCOLOR=\"#BFE5BF\">\n";

        dot << "    <TR><TD><TABLE BORDER=\"0\" CELLBORDER=\"0\" CELLSPACING=\"0\" CELLPADDING=\"6\"><TR>";
        for (int i = 0; i < nodo->cantidadClaves; ++i) {
            const Publicacion &clave = nodo->claves[i];
            if (i > 0) dot << "<VR/>";
            dot << "\n      <TD><B>K" << i + 1 << ": " << clave.obra->codigo() << "</B><BR/>Obra: '"
                << escaparHtml(clave.obra->nombre) << "'<BR/>Precio: " << formatearQuetzales(clave.precioCentavos)
                << "</TD>";
        }
        dot << "\n    </TR></TABLE></TD></TR>\n    <HR/>\n";

        dot << "    <TR><TD><TABLE BORDER=\"0\" CELLBORDER=\"0\" CELLSPACING=\"0\" CELLPADDING=\"4\"><TR>";
        for (int i = 0; i < NodoB::ORDEN; ++i) {
            if (i > 0) dot << "<VR/>";
            dot << "\n      <TD PORT=\"p" << i << "\">";
            if (nodo->hijos[i] != nullptr) {
                dot << "<B>P" << i << "</B>";
            } else {
                dot << "<FONT COLOR=\"#7F9C82\">P" << i << "</FONT>";
            }
            dot << "</TD>";
        }
        dot << "\n    </TR></TABLE></TD></TR></TABLE>>];\n";

        if (nodo->esHoja()) return;
        for (int i = 0; i <= nodo->cantidadClaves; ++i) {
            dot << "  " << idNodo(nodo) << ":p" << i << ":s -> " << idNodo(nodo->hijos[i]) << ":n;\n";
        }
        for (int i = 0; i <= nodo->cantidadClaves; ++i) escribirNodo(dot, nodo->hijos[i]);
    }
}

std::string ArbolB::generarDot(const std::string &titulo) const {
    std::ostringstream dot;
    dot << "digraph ArbolB {\n";
    dot << "  graph [rankdir=TB, nodesep=0.3, ranksep=1.0, splines=line, ordering=out, bgcolor=\"white\", labelloc=t,\n"
        << "         fontname=\"Helvetica\", fontsize=16,\n"
        << "         label=\"" << escaparDot(titulo) << "\\nOrden: " << NodoB::ORDEN << " | Obras en venta: "
        << totalPublicaciones << " | Nodos: " << cantidadNodos() << " | Altura: " << altura()
        << "\\nDivisiones: " << conteoOperaciones.divisiones << " | Préstamos: " << conteoOperaciones.prestamos
        << " | Fusiones: " << conteoOperaciones.fusiones << "\"];\n";
    dot << "  node [shape=plain, fontname=\"Helvetica\", fontsize=10];\n";
    dot << "  edge [arrowsize=0.7, penwidth=1.3, color=\"#4A7BA6\"];\n\n";

    if (raizArbol == nullptr) {
        dot << "  VACIO [shape=note, style=filled, fillcolor=\"#F2F2F2\", label=\"No hay obras en venta\"];\n";
    } else {
        escribirNodo(dot, raizArbol);
    }

    dot << "}\n";
    return dot.str();
}

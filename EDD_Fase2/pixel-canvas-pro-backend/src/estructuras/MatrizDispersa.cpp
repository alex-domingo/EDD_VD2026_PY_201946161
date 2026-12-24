#include "estructuras/MatrizDispersa.h"

#include <climits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <utility>

#include <json.hpp>

using json = nlohmann::json;

// =============================================================================================
// Nodos
// =============================================================================================

NodoCelda::NodoCelda(int fila, int columna, std::string color)
    : fila(fila), columna(columna), color(std::move(color)) {
}

NodoCabecera::NodoCabecera(int indice)
    : indice(indice) {
}

// =============================================================================================
// Construcción, movimiento y destrucción
// =============================================================================================

MatrizDispersa::~MatrizDispersa() {
    limpiar();
}

MatrizDispersa::MatrizDispersa(MatrizDispersa &&otra) noexcept {
    // Empezamos vacíos y nos quedamos con los nodos de la otra matriz; ella queda vacía.
    intercambiar(otra);
}

MatrizDispersa &MatrizDispersa::operator=(MatrizDispersa &&otra) noexcept {
    if (this != &otra) {
        limpiar();
        altoMinimo = 0;
        anchoMinimo = 0;
        intercambiar(otra);
    }
    return *this;
}

void MatrizDispersa::intercambiar(MatrizDispersa &otra) noexcept {
    std::swap(filas, otra.filas);
    std::swap(columnas, otra.columnas);
    std::swap(totalPixeles, otra.totalPixeles);
    std::swap(altoMinimo, otra.altoMinimo);
    std::swap(anchoMinimo, otra.anchoMinimo);
}

void MatrizDispersa::limpiar() {
    // Recorremos fila por fila y liberamos cada celda siguiendo los punteros "derecha".
    // Cada celda pertenece a exactamente una fila, así que no liberamos ninguna dos veces.
    for (NodoCabecera *fila = filas; fila != nullptr; fila = fila->siguiente) {
        NodoCelda *celda = fila->primero;
        while (celda != nullptr) {
            NodoCelda *siguiente = celda->derecha;
            delete celda;
            celda = siguiente;
        }
        fila->primero = nullptr;
    }
    // Ahora liberamos las cabeceras de filas y de columnas.
    liberarCabeceras(filas);
    liberarCabeceras(columnas);
    totalPixeles = 0;
}

// =============================================================================================
// Cabeceras (listas doblemente enlazadas y ordenadas por índice)
// =============================================================================================

NodoCabecera *MatrizDispersa::buscarCabecera(NodoCabecera *lista, int indice) {
    // Como la lista está ordenada, nos detenemos en cuanto pasamos el índice buscado.
    NodoCabecera *actual = lista;
    while (actual != nullptr && actual->indice < indice) {
        actual = actual->siguiente;
    }
    if (actual != nullptr && actual->indice == indice) {
        return actual;
    }
    return nullptr;
}

NodoCabecera *MatrizDispersa::obtenerOCrearCabecera(NodoCabecera *&lista, int indice) {
    // Buscamos la posición: "anterior" queda en la última cabecera con índice menor.
    NodoCabecera *anterior = nullptr;
    NodoCabecera *actual = lista;
    while (actual != nullptr && actual->indice < indice) {
        anterior = actual;
        actual = actual->siguiente;
    }
    if (actual != nullptr && actual->indice == indice) {
        return actual;
    }

    // No existe: creamos la cabecera y la enlazamos entre "anterior" y "actual".
    auto *nueva = new NodoCabecera(indice);
    nueva->anterior = anterior;
    nueva->siguiente = actual;
    if (anterior != nullptr) {
        anterior->siguiente = nueva;
    } else {
        lista = nueva; // La nueva cabecera es la primera de la lista.
    }
    if (actual != nullptr) {
        actual->anterior = nueva;
    }
    return nueva;
}

void MatrizDispersa::eliminarCabecera(NodoCabecera *&lista, NodoCabecera *cabecera) {
    if (cabecera->anterior != nullptr) {
        cabecera->anterior->siguiente = cabecera->siguiente;
    } else {
        lista = cabecera->siguiente;
    }
    if (cabecera->siguiente != nullptr) {
        cabecera->siguiente->anterior = cabecera->anterior;
    }
    delete cabecera;
}

void MatrizDispersa::liberarCabeceras(NodoCabecera *&lista) {
    while (lista != nullptr) {
        NodoCabecera *siguiente = lista->siguiente;
        delete lista;
        lista = siguiente;
    }
}

// =============================================================================================
// Insertar, buscar y eliminar
// =============================================================================================

std::string MatrizDispersa::normalizarColor(const std::string &color) {
    auto esHex = [](char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
    };
    auto mayuscula = [](char c) {
        return (c >= 'a' && c <= 'f') ? static_cast<char>(c - 'a' + 'A') : c;
    };

    const bool formatoLargo = color.size() == 7;
    const bool formatoCorto = color.size() == 4;
    if ((!formatoLargo && !formatoCorto) || color[0] != '#') {
        throw std::invalid_argument("El color \"" + color + "\" no tiene el formato #RRGGBB");
    }
    for (std::size_t i = 1; i < color.size(); ++i) {
        if (!esHex(color[i])) {
            throw std::invalid_argument("El color \"" + color + "\" tiene caracteres que no son hexadecimales");
        }
    }

    std::string normalizado = "#";
    if (formatoLargo) {
        for (std::size_t i = 1; i < 7; ++i) {
            normalizado += mayuscula(color[i]);
        }
    } else {
        // Expandimos #RGB a #RRGGBB duplicando cada dígito, como hace CSS.
        for (std::size_t i = 1; i < 4; ++i) {
            normalizado += mayuscula(color[i]);
            normalizado += mayuscula(color[i]);
        }
    }
    return normalizado;
}

bool MatrizDispersa::insertar(int fila, int columna, const std::string &color) {
    if (fila < 0 || columna < 0) {
        throw std::invalid_argument("La coordenada (" + std::to_string(fila) + ", " + std::to_string(columna) +
                                    ") no es válida: fila y columna deben ser mayores o iguales a 0");
    }
    // Validamos el color antes de tocar la estructura, así un error no la deja a medias.
    std::string colorNormalizado = normalizarColor(color);

    // Si la celda ya tiene color, solo lo actualizamos.
    if (NodoCelda *existente = buscarNodo(fila, columna)) {
        existente->color = std::move(colorNormalizado);
        return false;
    }

    NodoCabecera *cabeceraFila = obtenerOCrearCabecera(filas, fila);
    NodoCabecera *cabeceraColumna = obtenerOCrearCabecera(columnas, columna);
    auto *nuevo = new NodoCelda(fila, columna, std::move(colorNormalizado));

    // Enlazamos en la fila, ordenado por columna: buscamos el vecino de la izquierda y el de la derecha.
    NodoCelda *izquierda = nullptr;
    NodoCelda *derecha = cabeceraFila->primero;
    while (derecha != nullptr && derecha->columna < columna) {
        izquierda = derecha;
        derecha = derecha->derecha;
    }
    nuevo->izquierda = izquierda;
    nuevo->derecha = derecha;
    if (izquierda != nullptr) {
        izquierda->derecha = nuevo;
    } else {
        cabeceraFila->primero = nuevo;
    }
    if (derecha != nullptr) {
        derecha->izquierda = nuevo;
    }

    // Enlazamos en la columna, ordenado por fila: buscamos el vecino de arriba y el de abajo.
    NodoCelda *arriba = nullptr;
    NodoCelda *abajo = cabeceraColumna->primero;
    while (abajo != nullptr && abajo->fila < fila) {
        arriba = abajo;
        abajo = abajo->abajo;
    }
    nuevo->arriba = arriba;
    nuevo->abajo = abajo;
    if (arriba != nullptr) {
        arriba->abajo = nuevo;
    } else {
        cabeceraColumna->primero = nuevo;
    }
    if (abajo != nullptr) {
        abajo->arriba = nuevo;
    }

    ++totalPixeles;
    return true;
}

bool MatrizDispersa::insertar(const Pixel &pixel) {
    return insertar(pixel.fila, pixel.columna, pixel.color);
}

NodoCelda *MatrizDispersa::buscarNodo(int fila, int columna) const {
    NodoCabecera *cabeceraFila = buscarCabecera(filas, fila);
    if (cabeceraFila == nullptr) {
        return nullptr;
    }
    // Recorremos la fila hacia la derecha; está ordenada, así que paramos al pasar la columna.
    NodoCelda *actual = cabeceraFila->primero;
    while (actual != nullptr && actual->columna < columna) {
        actual = actual->derecha;
    }
    if (actual != nullptr && actual->columna == columna) {
        return actual;
    }
    return nullptr;
}

const NodoCelda *MatrizDispersa::buscar(int fila, int columna) const {
    return buscarNodo(fila, columna);
}

std::string MatrizDispersa::obtenerColor(int fila, int columna) const {
    const NodoCelda *celda = buscarNodo(fila, columna);
    return celda != nullptr ? celda->color : std::string();
}

bool MatrizDispersa::eliminar(int fila, int columna) {
    NodoCelda *celda = buscarNodo(fila, columna);
    if (celda == nullptr) {
        return false;
    }
    NodoCabecera *cabeceraFila = buscarCabecera(filas, fila);
    NodoCabecera *cabeceraColumna = buscarCabecera(columnas, columna);

    // Desenlazamos la celda de su fila.
    if (celda->izquierda != nullptr) {
        celda->izquierda->derecha = celda->derecha;
    } else {
        cabeceraFila->primero = celda->derecha;
    }
    if (celda->derecha != nullptr) {
        celda->derecha->izquierda = celda->izquierda;
    }

    // Desenlazamos la celda de su columna.
    if (celda->arriba != nullptr) {
        celda->arriba->abajo = celda->abajo;
    } else {
        cabeceraColumna->primero = celda->abajo;
    }
    if (celda->abajo != nullptr) {
        celda->abajo->arriba = celda->arriba;
    }

    delete celda;
    --totalPixeles;

    // Si la fila o la columna se quedaron sin píxeles, su cabecera ya no tiene razón de existir.
    if (cabeceraFila->primero == nullptr) {
        eliminarCabecera(filas, cabeceraFila);
    }
    if (cabeceraColumna->primero == nullptr) {
        eliminarCabecera(columnas, cabeceraColumna);
    }
    return true;
}

// =============================================================================================
// Consultas
// =============================================================================================

bool MatrizDispersa::estaVacia() const {
    return totalPixeles == 0;
}

int MatrizDispersa::cantidadPixeles() const {
    return totalPixeles;
}

namespace {
    int contarCabeceras(const NodoCabecera *lista) {
        int total = 0;
        for (const NodoCabecera *actual = lista; actual != nullptr; actual = actual->siguiente) {
            ++total;
        }
        return total;
    }

    // Como las cabeceras están ordenadas, la última tiene el índice mayor.
    int indiceMayor(const NodoCabecera *lista) {
        if (lista == nullptr) {
            return -1;
        }
        const NodoCabecera *actual = lista;
        while (actual->siguiente != nullptr) {
            actual = actual->siguiente;
        }
        return actual->indice;
    }
}

int MatrizDispersa::cantidadFilasConPixeles() const {
    return contarCabeceras(filas);
}

int MatrizDispersa::cantidadColumnasConPixeles() const {
    return contarCabeceras(columnas);
}

int MatrizDispersa::alto() const {
    const int ocupado = indiceMayor(filas) + 1;
    return ocupado > altoMinimo ? ocupado : altoMinimo;
}

int MatrizDispersa::ancho() const {
    const int ocupado = indiceMayor(columnas) + 1;
    return ocupado > anchoMinimo ? ocupado : anchoMinimo;
}

void MatrizDispersa::establecerTamanoMinimo(int filasMinimas, int columnasMinimas) {
    if (filasMinimas < 0 || columnasMinimas < 0) {
        throw std::invalid_argument("El tamaño del lienzo no puede ser negativo");
    }
    altoMinimo = filasMinimas;
    anchoMinimo = columnasMinimas;
}

const NodoCabecera *MatrizDispersa::primeraFila() const {
    return filas;
}

const NodoCabecera *MatrizDispersa::primeraColumna() const {
    return columnas;
}

// =============================================================================================
// JSON
// =============================================================================================

namespace {
    // Leemos un entero obligatorio de un objeto JSON y armamos un mensaje claro si falta o no es entero.
    int leerEntero(const json &objeto, const char *campo, const std::string &contexto) {
        if (!objeto.contains(campo)) {
            throw std::invalid_argument(contexto + ": falta el campo \"" + campo + "\"");
        }
        const json &valor = objeto.at(campo);
        if (!valor.is_number_integer()) {
            throw std::invalid_argument(contexto + ": el campo \"" + campo + "\" debe ser un número entero");
        }
        return valor.get<int>();
    }
}

// Un píxel leído del JSON que todavía no está en la matriz. "orden" es su posición en el orden en
// que se aplican las capas: entre dos píxeles en la misma celda gana el de mayor orden.
struct MatrizDispersa::PixelPendiente {
    int fila = 0;
    int columna = 0;
    std::string color;
};

namespace {
    // Ordenamiento por mezcla (merge sort) de un arreglo de posiciones. Es estable: si dos posiciones
    // tienen la misma clave conservan su orden relativo. Lo usamos para ordenar los píxeles por
    // (fila, columna) en O(n log n) en vez de insertar uno por uno recorriendo las listas.
    template <typename Menor>
    void ordenarPorMezcla(int *posiciones, int *auxiliar, int inicio, int fin, Menor menor) {
        if (fin - inicio < 2) {
            return;
        }
        const int mitad = inicio + (fin - inicio) / 2;
        ordenarPorMezcla(posiciones, auxiliar, inicio, mitad, menor);
        ordenarPorMezcla(posiciones, auxiliar, mitad, fin, menor);
        int i = inicio;
        int j = mitad;
        int k = inicio;
        while (i < mitad && j < fin) {
            // Solo tomamos de la derecha si es estrictamente menor: así la mezcla es estable.
            if (menor(posiciones[j], posiciones[i])) {
                auxiliar[k++] = posiciones[j++];
            } else {
                auxiliar[k++] = posiciones[i++];
            }
        }
        while (i < mitad) {
            auxiliar[k++] = posiciones[i++];
        }
        while (j < fin) {
            auxiliar[k++] = posiciones[j++];
        }
        for (k = inicio; k < fin; ++k) {
            posiciones[k] = auxiliar[k];
        }
    }

    // Mensaje de error de un píxel. Lo armamos solo cuando hace falta: con cientos de miles de
    // píxeles, construir este texto para cada uno costaba más que leerlos.
    std::string contextoPixel(int idCapa, std::size_t posicion) {
        return "Capa " + std::to_string(idCapa) + ", píxel en la posición " + std::to_string(posicion);
    }
}

void MatrizDispersa::cargarDesdeJson(const std::string &textoJson, bool reemplazar) {
    json raiz;
    try {
        raiz = json::parse(textoJson);
    } catch (const json::parse_error &error) {
        throw std::invalid_argument(std::string("El lienzo no es un JSON válido: ") + error.what());
    }
    if (!raiz.is_array()) {
        throw std::invalid_argument("El lienzo debe ser un arreglo de capas: [ { \"id_capa\": 1, \"pixeles\": [...] } ]");
    }

    // Leemos el id de cada capa y validamos su forma antes de pintar nada.
    const int totalCapas = static_cast<int>(raiz.size());
    std::unique_ptr<int[]> ordenCapas(new int[totalCapas > 0 ? totalCapas : 1]);
    std::unique_ptr<int[]> idsCapas(new int[totalCapas > 0 ? totalCapas : 1]);
    std::size_t totalLeidos = reemplazar ? 0 : static_cast<std::size_t>(totalPixeles);
    for (int i = 0; i < totalCapas; ++i) {
        const json &capa = raiz[i];
        const std::string contexto = "Capa en la posición " + std::to_string(i);
        if (!capa.is_object()) {
            throw std::invalid_argument(contexto + ": cada capa debe ser un objeto");
        }
        idsCapas[i] = leerEntero(capa, "id_capa", contexto);
        if (!capa.contains("pixeles") || !capa.at("pixeles").is_array()) {
            throw std::invalid_argument(contexto + ": falta el arreglo \"pixeles\"");
        }
        ordenCapas[i] = i;
        totalLeidos += capa.at("pixeles").size();
    }
    if (totalLeidos > static_cast<std::size_t>(INT_MAX / 2)) {
        throw std::invalid_argument("El lienzo tiene demasiados píxeles");
    }

    // Ordenamos las posiciones por id_capa con inserción (es estable: si dos capas tienen el
    // mismo id, respetamos el orden en que vienen en el archivo).
    for (int i = 1; i < totalCapas; ++i) {
        const int posicion = ordenCapas[i];
        int j = i - 1;
        while (j >= 0 && idsCapas[ordenCapas[j]] > idsCapas[posicion]) {
            ordenCapas[j + 1] = ordenCapas[j];
            --j;
        }
        ordenCapas[j + 1] = posicion;
    }

    // Juntamos todos los píxeles en el orden en que se aplican: primero los del lienzo actual (si
    // pintamos encima) y luego las capas de menor a mayor id_capa. Validamos cada uno aquí, así
    // un error no deja nada a medias.
    const int cantidad = static_cast<int>(totalLeidos);
    std::unique_ptr<PixelPendiente[]> pendientes(new PixelPendiente[cantidad > 0 ? cantidad : 1]);
    int leidos = 0;
    if (!reemplazar) {
        for (const NodoCabecera *fila = filas; fila != nullptr; fila = fila->siguiente) {
            for (const NodoCelda *celda = fila->primero; celda != nullptr; celda = celda->derecha) {
                pendientes[leidos].fila = celda->fila;
                pendientes[leidos].columna = celda->columna;
                pendientes[leidos].color = celda->color;
                ++leidos;
            }
        }
    }
    for (int k = 0; k < totalCapas; ++k) {
        const int idCapa = idsCapas[ordenCapas[k]];
        const json &pixeles = raiz[ordenCapas[k]].at("pixeles");
        for (std::size_t p = 0; p < pixeles.size(); ++p) {
            const json &pixel = pixeles[p];
            if (!pixel.is_object()) {
                throw std::invalid_argument(contextoPixel(idCapa, p) + ": cada píxel debe ser un objeto");
            }
            const auto campoFila = pixel.find("fila");
            const auto campoColumna = pixel.find("columna");
            const auto campoColor = pixel.find("color");
            // Camino rápido: si los tres campos tienen el tipo correcto no armamos ningún texto.
            if (campoFila == pixel.end() || !campoFila->is_number_integer() || campoColumna == pixel.end() ||
                !campoColumna->is_number_integer()) {
                leerEntero(pixel, "fila", contextoPixel(idCapa, p));
                leerEntero(pixel, "columna", contextoPixel(idCapa, p));
            }
            if (campoColor == pixel.end() || !campoColor->is_string()) {
                throw std::invalid_argument(contextoPixel(idCapa, p) +
                                            ": falta el campo \"color\" (texto \"#RRGGBB\")");
            }
            const int fila = campoFila->get<int>();
            const int columna = campoColumna->get<int>();
            try {
                if (fila < 0 || columna < 0) {
                    throw std::invalid_argument("La coordenada (" + std::to_string(fila) + ", " +
                                                std::to_string(columna) +
                                                ") no es válida: fila y columna deben ser mayores o iguales a 0");
                }
                pendientes[leidos].color = normalizarColor(campoColor->get_ref<const std::string &>());
            } catch (const std::invalid_argument &error) {
                throw std::invalid_argument(contextoPixel(idCapa, p) + ": " + error.what());
            }
            pendientes[leidos].fila = fila;
            pendientes[leidos].columna = columna;
            ++leidos;
        }
    }
    // Ya no necesitamos el árbol JSON: lo liberamos antes de crear los nodos de la matriz.
    raiz = json();

    // Armamos la matriz en una temporal: si algo falla, la matriz real no cambia.
    MatrizDispersa temporal;
    temporal.construirDesdePendientes(pendientes.get(), leidos);

    // Todo salió bien: nos quedamos con los nodos de la temporal y conservamos el tamaño mínimo.
    const int altoAnterior = altoMinimo;
    const int anchoAnterior = anchoMinimo;
    *this = std::move(temporal);
    altoMinimo = altoAnterior;
    anchoMinimo = anchoAnterior;
}

void MatrizDispersa::construirDesdePendientes(PixelPendiente *pendientes, int cantidad) {
    limpiar();
    if (cantidad <= 0) {
        return;
    }
    std::unique_ptr<int[]> orden(new int[cantidad]);
    std::unique_ptr<int[]> auxiliar(new int[cantidad]);
    for (int i = 0; i < cantidad; ++i) {
        orden[i] = i;
    }

    // 1) Ordenamos por (fila, columna). Como el orden es estable, dentro de una misma celda los
    //    píxeles quedan en el orden en que se aplican y el último es el que gana.
    ordenarPorMezcla(orden.get(), auxiliar.get(), 0, cantidad, [pendientes](int a, int b) {
        if (pendientes[a].fila != pendientes[b].fila) {
            return pendientes[a].fila < pendientes[b].fila;
        }
        return pendientes[a].columna < pendientes[b].columna;
    });

    // 2) Recorremos por filas: creamos las cabeceras de filas y enlazamos izquierda/derecha. Cada
    //    celda nueva va al final de su fila, así que nunca recorremos la lista para insertarla.
    std::unique_ptr<NodoCelda *[]> celdas(new NodoCelda *[cantidad]);
    int totalCeldas = 0;
    NodoCabecera *ultimaFila = nullptr;
    NodoCelda *ultimaCelda = nullptr;
    for (int i = 0; i < cantidad; ++i) {
        const PixelPendiente &pixel = pendientes[orden[i]];
        // Si la siguiente posición pinta la misma celda, esta queda tapada: la saltamos.
        if (i + 1 < cantidad && pendientes[orden[i + 1]].fila == pixel.fila &&
            pendientes[orden[i + 1]].columna == pixel.columna) {
            continue;
        }
        if (ultimaFila == nullptr || ultimaFila->indice != pixel.fila) {
            auto *cabecera = new NodoCabecera(pixel.fila);
            cabecera->anterior = ultimaFila;
            if (ultimaFila != nullptr) {
                ultimaFila->siguiente = cabecera;
            } else {
                filas = cabecera;
            }
            ultimaFila = cabecera;
            ultimaCelda = nullptr;
        }
        auto *nueva = new NodoCelda(pixel.fila, pixel.columna, std::move(pendientes[orden[i]].color));
        nueva->izquierda = ultimaCelda;
        if (ultimaCelda != nullptr) {
            ultimaCelda->derecha = nueva;
        } else {
            ultimaFila->primero = nueva;
        }
        ultimaCelda = nueva;
        celdas[totalCeldas++] = nueva;
    }
    totalPixeles = totalCeldas;

    // 3) Ordenamos las celdas por columna (estable: dentro de una columna siguen de arriba hacia
    //    abajo) y enlazamos las cabeceras de columnas y arriba/abajo, también siempre al final.
    for (int i = 0; i < totalCeldas; ++i) {
        orden[i] = i;
    }
    NodoCelda **lista = celdas.get();
    ordenarPorMezcla(orden.get(), auxiliar.get(), 0, totalCeldas,
                     [lista](int a, int b) { return lista[a]->columna < lista[b]->columna; });
    NodoCabecera *ultimaColumna = nullptr;
    NodoCelda *celdaArriba = nullptr;
    for (int i = 0; i < totalCeldas; ++i) {
        NodoCelda *celda = celdas[orden[i]];
        if (ultimaColumna == nullptr || ultimaColumna->indice != celda->columna) {
            auto *cabecera = new NodoCabecera(celda->columna);
            cabecera->anterior = ultimaColumna;
            if (ultimaColumna != nullptr) {
                ultimaColumna->siguiente = cabecera;
            } else {
                columnas = cabecera;
            }
            ultimaColumna = cabecera;
            celdaArriba = nullptr;
        }
        celda->arriba = celdaArriba;
        if (celdaArriba != nullptr) {
            celdaArriba->abajo = celda;
        } else {
            ultimaColumna->primero = celda;
        }
        celdaArriba = celda;
    }
}

std::string MatrizDispersa::exportarJson(int sangria) const {
    // Usamos ordered_json para que las claves salgan en el mismo orden que el enunciado
    // (fila, columna, color) y no en orden alfabético.
    using json_ordenado = nlohmann::ordered_json;
    json_ordenado pixeles = json_ordenado::array();
    // Recorremos por filas (de arriba hacia abajo) y dentro de cada fila de izquierda a derecha.
    for (const NodoCabecera *fila = filas; fila != nullptr; fila = fila->siguiente) {
        for (const NodoCelda *celda = fila->primero; celda != nullptr; celda = celda->derecha) {
            pixeles.push_back({
                {"fila", celda->fila},
                {"columna", celda->columna},
                {"color", celda->color},
            });
        }
    }
    json_ordenado capa = {
        {"id_capa", 1},
        {"pixeles", pixeles},
    };
    return json_ordenado::array({capa}).dump(sangria);
}

// =============================================================================================
// Graphviz
// =============================================================================================

namespace {
    // Separación entre celdas en el dibujo, en pulgadas (unidad de Graphviz).
    const double PASO = 0.5;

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

    // Escribimos la posición fija de un nodo. La columna -1 y la fila -1 son las de las cabeceras.
    std::string posicion(int fila, int columna) {
        std::ostringstream texto;
        texto << "pos=\"" << (columna + 1) * PASO << "," << -(fila + 1) * PASO << "!\"";
        return texto.str();
    }

    std::string idCelda(int fila, int columna) {
        return "N" + std::to_string(fila) + "_" + std::to_string(columna);
    }
}

std::string MatrizDispersa::generarDot(const std::string &titulo) const {
    if (requiereDibujoCompacto()) {
        return generarDotCompacto(titulo);
    }
    const int totalFilas = alto();
    const int totalColumnas = ancho();

    std::ostringstream dot;
    dot << "digraph MatrizDispersa {\n";
    // Fijamos cada nodo en su coordenada con el motor neato (lo elegimos con "layout", así que
    // basta con ejecutar "dot -Tsvg"). Con cientos de celdas esto es mucho más rápido y estable
    // que dejar que Graphviz acomode la cuadrícula por su cuenta.
    dot << "  graph [layout=neato, splines=false, outputorder=edgesfirst, bgcolor=\"white\",\n"
        << "         labelloc=t, fontname=\"Helvetica\", fontsize=16,\n"
        << "         label=\"" << escaparDot(titulo) << "\\nPíxeles coloreados: " << totalPixeles
        << " de " << totalFilas * totalColumnas << " celdas (" << totalFilas << " filas x "
        << totalColumnas << " columnas)\"];\n";
    dot << "  node [shape=box, fixedsize=true, width=0.4, height=0.4, fontname=\"Helvetica\", fontsize=9];\n";
    dot << "  edge [arrowsize=0.4, penwidth=0.7, color=\"#555555\"];\n\n";

    // Raíz de la matriz.
    dot << "  RAIZ [label=\"RAIZ\", style=filled, fillcolor=\"#FFD966\", fontsize=7, "
        << posicion(-1, -1) << "];\n";

    // Cabeceras de columnas: dibujamos todas las del lienzo. Las que existen en memoria van sólidas;
    // las que no tienen píxeles (y por eso no existen) van punteadas.
    dot << "\n  // Cabeceras de columnas\n";
    const NodoCabecera *columnaReal = columnas;
    for (int c = 0; c < totalColumnas; ++c) {
        const bool existe = columnaReal != nullptr && columnaReal->indice == c;
        dot << "  C" << c << " [label=\"" << c << "\", "
            << (existe ? "style=filled, fillcolor=\"#CFE2F3\"" : "style=dashed, color=\"#BBBBBB\", fontcolor=\"#999999\"")
            << ", " << posicion(-1, c) << "];\n";
        if (existe) {
            columnaReal = columnaReal->siguiente;
        }
    }

    // Recorremos el lienzo fila por fila. Avanzamos en paralelo por la lista de cabeceras y por las
    // celdas de cada fila, así sabemos qué celdas existen sin buscar cada una desde cero.
    dot << "\n  // Cabeceras de filas y celdas (las vacías solo existen en este dibujo)\n";
    const NodoCabecera *filaReal = filas;
    for (int f = 0; f < totalFilas; ++f) {
        const bool existeFila = filaReal != nullptr && filaReal->indice == f;
        dot << "  F" << f << " [label=\"" << f << "\", "
            << (existeFila ? "style=filled, fillcolor=\"#CFE2F3\"" : "style=dashed, color=\"#BBBBBB\", fontcolor=\"#999999\"")
            << ", " << posicion(f, -1) << "];\n";

        const NodoCelda *celda = existeFila ? filaReal->primero : nullptr;
        for (int c = 0; c < totalColumnas; ++c) {
            if (celda != nullptr && celda->columna == c) {
                dot << "  " << idCelda(f, c) << " [label=\"\", style=filled, fillcolor=\"" << celda->color
                    << "\", color=\"#333333\", tooltip=\"(" << f << ", " << c << ") " << celda->color << "\", "
                    << posicion(f, c) << "];\n";
                celda = celda->derecha;
            } else {
                dot << "  " << idCelda(f, c) << " [label=\"\", style=dashed, color=\"#DDDDDD\", tooltip=\"("
                    << f << ", " << c << ") vacía\", " << posicion(f, c) << "];\n";
            }
        }
        if (existeFila) {
            filaReal = filaReal->siguiente;
        }
    }

    // Flechas: solo dibujamos los punteros que existen en memoria.
    dot << "\n  // Enlaces reales de la estructura\n";
    if (filas != nullptr) {
        dot << "  RAIZ -> F" << filas->indice << ";\n";
    }
    if (columnas != nullptr) {
        dot << "  RAIZ -> C" << columnas->indice << ";\n";
    }
    // Cabeceras de filas: lista doble (anterior/siguiente) y enlace a la primera celda de la fila.
    for (const NodoCabecera *fila = filas; fila != nullptr; fila = fila->siguiente) {
        if (fila->siguiente != nullptr) {
            dot << "  F" << fila->indice << " -> F" << fila->siguiente->indice << " [dir=both];\n";
        }
        dot << "  F" << fila->indice << " -> " << idCelda(fila->indice, fila->primero->columna) << ";\n";
        // Celdas de la fila: izquierda/derecha.
        for (const NodoCelda *celda = fila->primero; celda->derecha != nullptr; celda = celda->derecha) {
            dot << "  " << idCelda(celda->fila, celda->columna) << " -> "
                << idCelda(celda->derecha->fila, celda->derecha->columna) << " [dir=both];\n";
        }
    }
    // Cabeceras de columnas: lista doble y enlace a la primera celda; celdas de la columna: arriba/abajo.
    for (const NodoCabecera *columna = columnas; columna != nullptr; columna = columna->siguiente) {
        if (columna->siguiente != nullptr) {
            dot << "  C" << columna->indice << " -> C" << columna->siguiente->indice << " [dir=both];\n";
        }
        dot << "  C" << columna->indice << " -> " << idCelda(columna->primero->fila, columna->indice) << ";\n";
        for (const NodoCelda *celda = columna->primero; celda->abajo != nullptr; celda = celda->abajo) {
            dot << "  " << idCelda(celda->fila, celda->columna) << " -> "
                << idCelda(celda->abajo->fila, celda->abajo->columna) << " [dir=both];\n";
        }
    }

    dot << "}\n";
    return dot.str();
}

bool MatrizDispersa::requiereDibujoCompacto() const {
    return static_cast<long long>(alto()) * static_cast<long long>(ancho()) > CELDAS_MAXIMAS_DIBUJO_DETALLADO;
}

std::string MatrizDispersa::generarDotCompacto(const std::string &titulo) const {
    // Vista para lienzos grandes (por ejemplo 700 x 700 desde un JSON de ~30 MB). Dibujamos solo lo
    // que existe en memoria: raíz, cabeceras, celdas coloreadas y todos sus punteros. Las posiciones
    // van en puntos (36 pt = 0.5 pulgadas, el mismo PASO) porque este DOT se dibuja con "neato -n",
    // que respeta las posiciones tal cual y no calcula ningún acomodo.
    const int pasoPuntos = static_cast<int>(PASO * 72);
    const int totalFilas = alto();
    const int totalColumnas = ancho();
    // Limitamos la imagen a ~4000 px de lado; escalamos los textos para que el título se lea.
    const double ladoPuntos = (static_cast<double>(totalFilas > totalColumnas ? totalFilas : totalColumnas) + 2) *
                              pasoPuntos;
    const double ladoMaximo = 4000.0;
    const double escala = ladoPuntos > ladoMaximo ? ladoMaximo / ladoPuntos : 1.0;
    const int tamanoTitulo = static_cast<int>(18 / escala);

    auto pos = [pasoPuntos](int fila, int columna) {
        return "pos=\"" + std::to_string((columna + 1) * pasoPuntos) + "," +
               std::to_string(-(fila + 1) * pasoPuntos) + "\"";
    };

    std::ostringstream dot;
    dot << "digraph MatrizDispersa {\n";
    dot << "  graph [splines=false, outputorder=edgesfirst, bgcolor=\"white\", dpi=72, size=\""
        << ladoMaximo / 72 << "," << ladoMaximo / 72 << "\",\n"
        << "         labelloc=t, fontname=\"Helvetica\", fontsize=" << tamanoTitulo << ",\n"
        << "         label=\"" << escaparDot(titulo) << "\\nPíxeles coloreados: " << totalPixeles << " de "
        << static_cast<long long>(totalFilas) * totalColumnas << " celdas (" << totalFilas << " filas x "
        << totalColumnas << " columnas)\\nVista compacta: solo los nodos que existen en memoria\"];\n";
    dot << "  node [shape=box, fixedsize=true, width=0.4, height=0.4, label=\"\", style=filled, "
           "fontname=\"Helvetica\", fontsize=9, color=\"#333333\", penwidth=0.5];\n";
    dot << "  edge [arrowsize=0.3, penwidth=0.5, color=\"#555555\"];\n\n";

    dot << "  RAIZ [label=\"RAIZ\", fillcolor=\"#FFD966\", fontsize=7, " << pos(-1, -1) << "];\n";
    for (const NodoCabecera *columna = columnas; columna != nullptr; columna = columna->siguiente) {
        dot << "  C" << columna->indice << " [label=\"" << columna->indice << "\", fillcolor=\"#CFE2F3\", "
            << pos(-1, columna->indice) << "];\n";
    }
    for (const NodoCabecera *fila = filas; fila != nullptr; fila = fila->siguiente) {
        dot << "  F" << fila->indice << " [label=\"" << fila->indice << "\", fillcolor=\"#CFE2F3\", "
            << pos(fila->indice, -1) << "];\n";
        for (const NodoCelda *celda = fila->primero; celda != nullptr; celda = celda->derecha) {
            dot << "  " << idCelda(celda->fila, celda->columna) << " [fillcolor=\"" << celda->color << "\", "
                << pos(celda->fila, celda->columna) << "];\n";
        }
    }

    // Mismos enlaces que en la vista detallada.
    dot << "\n";
    if (filas != nullptr) {
        dot << "  RAIZ -> F" << filas->indice << ";\n";
    }
    if (columnas != nullptr) {
        dot << "  RAIZ -> C" << columnas->indice << ";\n";
    }
    for (const NodoCabecera *fila = filas; fila != nullptr; fila = fila->siguiente) {
        if (fila->siguiente != nullptr) {
            dot << "  F" << fila->indice << " -> F" << fila->siguiente->indice << " [dir=both];\n";
        }
        dot << "  F" << fila->indice << " -> " << idCelda(fila->indice, fila->primero->columna) << ";\n";
        for (const NodoCelda *celda = fila->primero; celda->derecha != nullptr; celda = celda->derecha) {
            dot << "  " << idCelda(celda->fila, celda->columna) << " -> "
                << idCelda(celda->derecha->fila, celda->derecha->columna) << " [dir=both];\n";
        }
    }
    for (const NodoCabecera *columna = columnas; columna != nullptr; columna = columna->siguiente) {
        if (columna->siguiente != nullptr) {
            dot << "  C" << columna->indice << " -> C" << columna->siguiente->indice << " [dir=both];\n";
        }
        dot << "  C" << columna->indice << " -> " << idCelda(columna->primero->fila, columna->indice) << ";\n";
        for (const NodoCelda *celda = columna->primero; celda->abajo != nullptr; celda = celda->abajo) {
            dot << "  " << idCelda(celda->fila, celda->columna) << " -> "
                << idCelda(celda->abajo->fila, celda->abajo->columna) << " [dir=both];\n";
        }
    }
    dot << "}\n";
    return dot.str();
}

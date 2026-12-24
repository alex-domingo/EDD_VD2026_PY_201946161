#include "estructuras/TablaHash.h"

#include <cctype>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>

#include <json.hpp>

// =============================================================================================
// Nodo y funciones de apoyo
// =============================================================================================

NodoCliente::NodoCliente(Cliente cliente)
    : cliente(std::move(cliente)) {
}

namespace {
    // DPI mod M. Avanzamos dígito por dígito, como en una división a mano, para no convertir el
    // texto a número. Recibimos un DPI ya validado.
    int calcularCasilla(const std::string &dpi, int capacidad) {
        long long residuo = 0;
        for (char digito : dpi) {
            residuo = (residuo * 10 + (digito - '0')) % capacidad;
        }
        return static_cast<int>(residuo);
    }

    bool esPrimo(int numero) {
        if (numero < 2) return false;
        for (int divisor = 2; divisor <= numero / divisor; ++divisor) {
            if (numero % divisor == 0) return false;
        }
        return true;
    }

    int primoDesde(int numero) {
        while (!esPrimo(numero)) ++numero;
        return numero;
    }

    // Enganchamos el nodo al final de la lista de una casilla.
    void agregarAlFinal(NodoCliente *&primero, NodoCliente *nodo) {
        nodo->siguiente = nullptr;
        NodoCliente **enlace = &primero;
        while (*enlace != nullptr) {
            enlace = &(*enlace)->siguiente;
        }
        *enlace = nodo;
    }

    std::string recortar(const std::string &texto) {
        std::size_t inicio = 0;
        std::size_t fin = texto.size();
        while (inicio < fin && std::isspace(static_cast<unsigned char>(texto[inicio]))) ++inicio;
        while (fin > inicio && std::isspace(static_cast<unsigned char>(texto[fin - 1]))) --fin;
        return texto.substr(inicio, fin - inicio);
    }
}

// =============================================================================================
// Construcción y destrucción
// =============================================================================================

// Los paréntesis vacíos dejan todas las casillas en nullptr.
TablaHash::TablaHash()
    : casillas(new NodoCliente *[CAPACIDAD_INICIAL]()), totalCasillas(CAPACIDAD_INICIAL) {
}

TablaHash::~TablaHash() {
    limpiar();
    delete[] casillas;
}

void TablaHash::limpiar() {
    for (int i = 0; i < totalCasillas; ++i) {
        while (casillas[i] != nullptr) {
            NodoCliente *siguiente = casillas[i]->siguiente;
            delete casillas[i];
            casillas[i] = siguiente;
        }
    }
    totalClientes = 0;
    // Todas las casillas quedaron en nullptr: volvemos a usar solo las primeras del mismo arreglo.
    totalCasillas = CAPACIDAD_INICIAL;
}

// =============================================================================================
// Inserción y rehash
// =============================================================================================

std::string TablaHash::motivoRechazo(const std::string &dpi, const std::string &nombre,
                                     const std::string &contrasena) const {
    const std::string dpiNormalizado = normalizarDpi(dpi);
    if (!dpiValido(dpiNormalizado)) {
        return "El DPI \"" + dpi + "\" debe tener " + std::to_string(Cliente::LONGITUD_DPI) + " dígitos";
    }
    if (recortar(nombre).empty()) return "El nombre no puede estar vacío";
    if (contrasena.empty()) return "La contraseña no puede estar vacía";
    if (buscar(dpiNormalizado) != nullptr) return "Ya existe un cliente con DPI " + dpiNormalizado;
    return "";
}

Cliente *TablaHash::insertar(const std::string &dpi, const std::string &nombre, const std::string &contrasena) {
    const std::string motivo = motivoRechazo(dpi, nombre, contrasena);
    if (!motivo.empty()) {
        throw std::invalid_argument(motivo);
    }

    auto *nuevo = new NodoCliente(Cliente(dpi, recortar(nombre), contrasena));
    agregarAlFinal(casillas[calcularCasilla(nuevo->cliente.dpi, totalCasillas)], nuevo);
    ++totalClientes;

    if (factorCarga() > FACTOR_CARGA_MAXIMO) {
        agrandar();
    }
    return &nuevo->cliente;
}

void TablaHash::agrandar() {
    const int nuevaCapacidad = primoDesde(totalCasillas * 2);
    auto **nuevas = new NodoCliente *[nuevaCapacidad]();

    // La casilla depende de M, así que hay que calcularla de nuevo para cada cliente. Movemos los
    // nodos, no copiamos sus datos: los punteros a los clientes siguen siendo válidos.
    for (int i = 0; i < totalCasillas; ++i) {
        NodoCliente *actual = casillas[i];
        while (actual != nullptr) {
            NodoCliente *siguiente = actual->siguiente;
            agregarAlFinal(nuevas[calcularCasilla(actual->cliente.dpi, nuevaCapacidad)], actual);
            actual = siguiente;
        }
    }

    delete[] casillas;
    casillas = nuevas;
    totalCasillas = nuevaCapacidad;
}

// =============================================================================================
// Búsqueda y estado de la cuenta
// =============================================================================================

const Cliente *TablaHash::buscar(const std::string &dpi) const {
    const std::string dpiNormalizado = normalizarDpi(dpi);
    const int casilla = casillaDe(dpiNormalizado);
    if (casilla < 0) {
        return nullptr;
    }
    for (const NodoCliente *actual = casillas[casilla]; actual != nullptr; actual = actual->siguiente) {
        if (actual->cliente.dpi == dpiNormalizado) return &actual->cliente;
    }
    return nullptr;
}

Cliente *TablaHash::buscar(const std::string &dpi) {
    return const_cast<Cliente *>(static_cast<const TablaHash *>(this)->buscar(dpi));
}

bool TablaHash::cambiarBloqueo(const std::string &dpi, bool bloqueado) {
    Cliente *cliente = buscar(dpi);
    if (cliente == nullptr) {
        return false;
    }
    cliente->bloqueado = bloqueado;
    return true;
}

bool TablaHash::bloquear(const std::string &dpi) {
    return cambiarBloqueo(dpi, true);
}

bool TablaHash::desbloquear(const std::string &dpi) {
    return cambiarBloqueo(dpi, false);
}

// =============================================================================================
// Consultas y métricas
// =============================================================================================

void TablaHash::recorrer(const std::function<void(int casilla, const Cliente &)> &visitar) const {
    for (int i = 0; i < totalCasillas; ++i) {
        for (const NodoCliente *actual = casillas[i]; actual != nullptr; actual = actual->siguiente) {
            visitar(i, actual->cliente);
        }
    }
}

bool TablaHash::estaVacia() const {
    return totalClientes == 0;
}

int TablaHash::cantidad() const {
    return totalClientes;
}

int TablaHash::capacidad() const {
    return totalCasillas;
}

double TablaHash::factorCarga() const {
    return static_cast<double>(totalClientes) / totalCasillas;
}

int TablaHash::casillaDe(const std::string &dpi) const {
    const std::string dpiNormalizado = normalizarDpi(dpi);
    return dpiValido(dpiNormalizado) ? calcularCasilla(dpiNormalizado, totalCasillas) : -1;
}

MetricasTablaHash TablaHash::metricas() const {
    MetricasTablaHash resultado;
    resultado.cantidad = totalClientes;
    resultado.capacidad = totalCasillas;
    resultado.factorCarga = factorCarga();
    for (int i = 0; i < totalCasillas; ++i) {
        int largo = 0;
        for (const NodoCliente *actual = casillas[i]; actual != nullptr; actual = actual->siguiente) {
            ++largo;
        }
        if (largo > 0) ++resultado.casillasOcupadas;
        if (largo > resultado.cadenaMasLarga) resultado.cadenaMasLarga = largo;
    }
    // El primero de cada casilla no chocó con nadie; todos los demás sí.
    resultado.colisiones = totalClientes - resultado.casillasOcupadas;
    return resultado;
}

// =============================================================================================
// Carga desde JSON
// =============================================================================================

namespace {
    using json_ordenado = nlohmann::ordered_json;

    // Leemos un campo de texto del registro; devolvemos el motivo si falta o no es texto.
    std::string leerTexto(const nlohmann::json &registro, const char *campo, std::string &destino) {
        if (!registro.contains(campo)) return std::string("Falta el campo \"") + campo + "\"";
        if (!registro[campo].is_string()) return std::string("El campo \"") + campo + "\" debe ser texto";
        destino = registro[campo].get<std::string>();
        return "";
    }
}

ResultadoCarga TablaHash::cargarClientesJson(const std::string &json) {
    nlohmann::json registros;
    try {
        registros = nlohmann::json::parse(json);
    } catch (const nlohmann::json::parse_error &error) {
        throw std::invalid_argument(std::string("El archivo de clientes no es un JSON válido: ") + error.what());
    }
    if (!registros.is_array()) {
        throw std::invalid_argument("El archivo de clientes debe contener un arreglo de clientes");
    }

    ResultadoCarga resultado;
    json_ordenado rechazados = json_ordenado::array();

    for (const auto &registro : registros) {
        ++resultado.total;

        std::string dpi;
        std::string nombre;
        std::string contrasena;
        std::string motivo;

        if (!registro.is_object()) {
            motivo = "El registro no es un objeto JSON";
        }
        // El DPI debe venir como texto: un número perdería los ceros de la izquierda.
        if (motivo.empty()) motivo = leerTexto(registro, "dpi", dpi);
        if (motivo.empty()) motivo = leerTexto(registro, "nombre", nombre);
        if (motivo.empty()) motivo = leerTexto(registro, "password", contrasena);
        // Aquí también detectamos los DPI repetidos dentro del mismo archivo.
        if (motivo.empty()) motivo = motivoRechazo(dpi, nombre, contrasena);

        if (!motivo.empty()) {
            ++resultado.rechazados;
            json_ordenado rechazo = {
                {"posicion", resultado.total}, {"dpi", nullptr}, {"nombre", nullptr}, {"motivo", motivo}};
            if (registro.is_object() && registro.contains("dpi")) rechazo["dpi"] = registro["dpi"];
            if (registro.is_object() && registro.contains("nombre")) rechazo["nombre"] = registro["nombre"];
            rechazados.push_back(rechazo);
            continue;
        }

        insertar(dpi, nombre, contrasena);
        ++resultado.insertados;
    }

    const json_ordenado reporte = {
        {"total", resultado.total},
        {"insertados", resultado.insertados},
        {"cantidadRechazados", resultado.rechazados},
        {"rechazados", rechazados},
    };
    resultado.reporteJson = reporte.dump(2);
    return resultado;
}

// =============================================================================================
// Graphviz
// =============================================================================================

namespace {
    const char *const COLOR_ACTIVO = "#A8D5A2";
    const char *const COLOR_BLOQUEADO = "#F4A6A6";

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
}

std::string TablaHash::generarDot(const std::string &titulo) const {
    std::ostringstream dot;
    dot << "digraph TablaHash {\n";
    dot << "  graph [rankdir=TB, nodesep=0.25, ranksep=0.45, bgcolor=\"white\", labelloc=t,\n"
        << "         fontname=\"Helvetica\", fontsize=18,\n"
        << "         label=\"" << escaparDot(titulo) << "\\nN = " << totalClientes << ", M = " << totalCasillas
        << ", α = " << std::fixed << std::setprecision(2) << factorCarga()
        << "\\nVerde: cuenta activa | Rojo: cuenta bloqueada\"];\n";
    dot << "  node [fontname=\"Helvetica\", fontsize=10, style=\"rounded,filled\", shape=box, color=\"#3F6B2F\"];\n";
    dot << "  edge [arrowsize=0.7, penwidth=1.3, color=\"#2F6DB5\"];\n\n";

    // Las casillas en una sola fila; las aristas invisibles las mantienen en orden.
    dot << "  { rank=same;\n";
    for (int i = 0; i < totalCasillas; ++i) {
        dot << "    H" << i << " [shape=circle, style=filled, width=0.55, fixedsize=true, fillcolor=\"#DDEED9\", group=\"c"
            << i << "\", label=<H<BR/><FONT COLOR=\"#B22222\">" << i << "</FONT>>];\n";
    }
    for (int i = 1; i < totalCasillas; ++i) {
        dot << "    H" << i - 1 << " -> H" << i << " [style=invis];\n";
    }
    dot << "  }\n\n";

    // Cada lista baja desde su casilla. El DPI es único, así que sirve de nombre para el nodo.
    for (int i = 0; i < totalCasillas; ++i) {
        std::string anterior = "H" + std::to_string(i);
        for (const NodoCliente *actual = casillas[i]; actual != nullptr; actual = actual->siguiente) {
            const Cliente &cliente = actual->cliente;
            const std::string nodo = "C" + cliente.dpi;
            dot << "  " << nodo << " [fillcolor=\"" << (cliente.bloqueado ? COLOR_BLOQUEADO : COLOR_ACTIVO)
                << "\", group=\"c" << i << "\", label=\"" << cliente.dpi << "\\n" << escaparDot(cliente.nombre)
                << (cliente.bloqueado ? "\\n(bloqueado)" : "") << "\"];\n";
            dot << "  " << anterior << " -> " << nodo << " [weight=10];\n";
            anterior = nodo;
        }
    }

    dot << "}\n";
    return dot.str();
}

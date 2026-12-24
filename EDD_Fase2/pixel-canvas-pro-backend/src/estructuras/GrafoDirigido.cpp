#include "estructuras/GrafoDirigido.h"

#include <cctype>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <utility>

#include <json.hpp>

// =============================================================================================
// Nodos y funciones de apoyo
// =============================================================================================

NodoRuta::NodoRuta(const NodoDepartamento *destino, long long metros)
    : destino(destino), metros(metros) {
}

NodoDepartamento::NodoDepartamento(std::string nombre, std::string clave, int indice)
    : nombre(std::move(nombre)), clave(std::move(clave)), indice(indice) {
}

namespace {
    // Quitamos los espacios de los extremos y dejamos uno solo entre palabras.
    std::string limpiarEspacios(const std::string &texto) {
        std::string resultado;
        bool espacioPendiente = false;
        for (char c : texto) {
            if (std::isspace(static_cast<unsigned char>(c))) {
                espacioPendiente = !resultado.empty();
                continue;
            }
            if (espacioPendiente) resultado += ' ';
            espacioPendiente = false;
            resultado += c;
        }
        return resultado;
    }

    // Nombre para comparar: "  PETÉN " -> "peten".
    std::string normalizarNombre(const std::string &nombre) {
        const std::string limpio = limpiarEspacios(nombre);
        std::string clave;
        for (std::size_t i = 0; i < limpio.size(); ++i) {
            const auto byte = static_cast<unsigned char>(limpio[i]);
            if (byte != 0xC3 || i + 1 == limpio.size()) {
                clave += byte < 0x80 ? static_cast<char>(std::tolower(byte)) : limpio[i];
                continue;
            }
            // En UTF-8 las letras con tilde ocupan dos bytes: 0xC3 y otro que dice cuál es. Las
            // mayúsculas (Á = 0x81) están 0x20 antes que sus minúsculas (á = 0xA1).
            auto letra = static_cast<unsigned char>(limpio[++i]);
            if (letra >= 0x80 && letra <= 0x9E && letra != 0x97) letra += 0x20;
            switch (letra) {
                case 0xA1: clave += 'a'; break;
                case 0xA9: clave += 'e'; break;
                case 0xAD: clave += 'i'; break;
                case 0xB3: clave += 'o'; break;
                case 0xBA:
                case 0xBC: clave += 'u'; break;
                // La ñ es otra letra, no una n con tilde: la conservamos.
                default:
                    clave += static_cast<char>(0xC3);
                    clave += static_cast<char>(letra);
            }
        }
        return clave;
    }

    NodoRuta *buscarEnLista(const NodoDepartamento &origen, const NodoDepartamento *destino) {
        NodoRuta *ruta = origen.rutas;
        while (ruta != nullptr && ruta->destino != destino) ruta = ruta->siguiente;
        return ruta;
    }
}

long long leerKilometros(const std::string &texto) {
    const std::string limpio = limpiarEspacios(texto);
    if (limpio.empty()) throw std::invalid_argument("Falta la distancia");

    const std::string noEsNumero = "La distancia \"" + limpio + "\" no es un número";
    const bool negativa = limpio[0] == '-';
    long long metros = 0;
    int enteros = 0;
    // -1 mientras no aparezca el punto; después, cuántos decimales llevamos.
    int decimales = -1;
    bool demasiadoGrande = false;

    // Leemos los dígitos como un solo número: "12.5" -> 125, y al final lo pasamos a metros.
    for (std::size_t i = negativa ? 1 : 0; i < limpio.size(); ++i) {
        const char c = limpio[i];
        if (c == '.' && decimales < 0 && enteros > 0) {
            decimales = 0;
            continue;
        }
        if (!std::isdigit(static_cast<unsigned char>(c))) throw std::invalid_argument(noEsNumero);
        if (decimales >= 0) ++decimales;
        else ++enteros;
        // Al pasar del límite dejamos de acumular, pero seguimos revisando que sea un número.
        if (!demasiadoGrande) metros = metros * 10 + (c - '0');
        demasiadoGrande = metros > GrafoDirigido::METROS_MAXIMOS;
    }
    // Un signo solo ("-") o un punto sin decimales ("12.").
    if (enteros == 0 || decimales == 0) throw std::invalid_argument(noEsNumero);
    if (decimales > 3) throw std::invalid_argument("La distancia puede tener hasta 3 decimales");
    for (int i = decimales < 0 ? 0 : decimales; i < 3; ++i) metros *= 10;

    if (negativa || metros == 0) throw std::invalid_argument("La distancia debe ser mayor que cero");
    if (metros > GrafoDirigido::METROS_MAXIMOS) {
        throw std::invalid_argument("La distancia no puede pasar de " +
                                    formatearKilometros(GrafoDirigido::METROS_MAXIMOS));
    }
    return metros;
}

std::string formatearKilometros(long long metros) {
    std::string texto = std::to_string(metros / 1000);
    const long long resto = metros % 1000;
    if (resto != 0) {
        // Sumamos 1000 para conservar los ceros de la izquierda (50 -> "1050" -> "050") y quitamos
        // los de la derecha, que no aportan nada.
        std::string decimales = std::to_string(1000 + resto).substr(1);
        while (decimales.back() == '0') decimales.pop_back();
        texto += "." + decimales;
    }
    return texto + " km";
}

// =============================================================================================
// Destrucción
// =============================================================================================

GrafoDirigido::~GrafoDirigido() {
    limpiar();
}

void GrafoDirigido::limpiar() {
    while (primerDepartamento != nullptr) {
        while (primerDepartamento->rutas != nullptr) {
            NodoRuta *siguienteRuta = primerDepartamento->rutas->siguiente;
            delete primerDepartamento->rutas;
            primerDepartamento->rutas = siguienteRuta;
        }
        NodoDepartamento *siguiente = primerDepartamento->siguiente;
        delete primerDepartamento;
        primerDepartamento = siguiente;
    }
    totalDepartamentos = 0;
    totalRutas = 0;
}

// =============================================================================================
// Inserción
// =============================================================================================

NodoDepartamento *GrafoDirigido::obtenerOCrear(const std::string &nombre) {
    const std::string clave = normalizarNombre(nombre);
    NodoDepartamento **enlace = &primerDepartamento;
    while (*enlace != nullptr) {
        if ((*enlace)->clave == clave) return *enlace;
        enlace = &(*enlace)->siguiente;
    }
    *enlace = new NodoDepartamento(limpiarEspacios(nombre), clave, totalDepartamentos);
    ++totalDepartamentos;
    return *enlace;
}

bool GrafoDirigido::insertarRuta(const std::string &origen, const std::string &destino, long long metros) {
    // Validamos todo antes de crear nodos, para que un rechazo no deje departamentos sueltos.
    const std::string claveOrigen = normalizarNombre(origen);
    const std::string claveDestino = normalizarNombre(destino);
    if (claveOrigen.empty()) throw std::invalid_argument("Falta el departamento de origen");
    if (claveDestino.empty()) throw std::invalid_argument("Falta el departamento de destino");
    if (claveOrigen == claveDestino) {
        throw std::invalid_argument("El origen y el destino son el mismo departamento");
    }
    if (metros <= 0) throw std::invalid_argument("La distancia debe ser mayor que cero");
    if (metros > METROS_MAXIMOS) {
        throw std::invalid_argument("La distancia no puede pasar de " + formatearKilometros(METROS_MAXIMOS));
    }

    NodoDepartamento *desde = obtenerOCrear(origen);
    const NodoDepartamento *hasta = obtenerOCrear(destino);
    if (NodoRuta *existente = buscarEnLista(*desde, hasta)) {
        existente->metros = metros;
        return false;
    }

    NodoRuta **enlace = &desde->rutas;
    while (*enlace != nullptr) enlace = &(*enlace)->siguiente;
    *enlace = new NodoRuta(hasta, metros);
    ++totalRutas;
    return true;
}

// =============================================================================================
// Carga desde TXT
// =============================================================================================

namespace {
    bool empiezaCon(const std::string &texto, const char *prefijo) {
        return texto.rfind(prefijo, 0) == 0;
    }

    // La biblioteca JSON revisa el UTF-8 al escribir un texto: si lanza, no es válido.
    bool esUtf8(const std::string &texto) {
        try {
            (void) nlohmann::json(texto).dump();
        } catch (const nlohmann::json::type_error &) {
            return false;
        }
        return true;
    }

    // Pasamos de ANSI (Windows-1252) a UTF-8. Ahí cada letra con tilde ocupa un solo byte, de 0xA0
    // a 0xFF, y en UTF-8 son dos. De 0x80 a 0x9F solo hay símbolos como € o comillas curvas, que no
    // van en el nombre de un departamento: los cambiamos por "?".
    std::string ansiAUtf8(const std::string &texto) {
        std::string resultado;
        for (char c : texto) {
            const auto byte = static_cast<unsigned char>(c);
            if (byte < 0x80) {
                resultado += c;
            } else if (byte < 0xA0) {
                resultado += '?';
            } else {
                resultado += static_cast<char>(0xC0 | (byte >> 6));
                resultado += static_cast<char>(0x80 | (byte & 0x3F));
            }
        }
        return resultado;
    }
}

ResultadoCarga GrafoDirigido::cargarRutasTxt(const std::string &contenido) {
    if (empiezaCon(contenido, "\xFF\xFE") || empiezaCon(contenido, "\xFE\xFF")) {
        throw std::invalid_argument("El archivo de rutas está en UTF-16: hay que guardarlo como UTF-8 o ANSI");
    }
    std::string texto = empiezaCon(contenido, "\xEF\xBB\xBF") ? contenido.substr(3) : contenido;
    if (!esUtf8(texto)) texto = ansiAUtf8(texto);

    ResultadoCarga resultado;
    auto rechazados = nlohmann::ordered_json::array();

    std::istringstream lineas(texto);
    std::string linea;
    for (int numero = 1; std::getline(lineas, linea); ++numero) {
        // De paso quitamos el '\r' que Windows deja al final de cada línea.
        linea = limpiarEspacios(linea);
        if (linea.empty()) continue;
        ++resultado.total;

        try {
            const std::size_t primera = linea.find(',');
            const std::size_t segunda = primera == std::string::npos ? primera : linea.find(',', primera + 1);
            if (segunda == std::string::npos || linea.find(',', segunda + 1) != std::string::npos) {
                throw std::invalid_argument("La línea debe tener tres datos: origen, destino, distancia");
            }
            const long long metros = leerKilometros(linea.substr(segunda + 1));
            if (insertarRuta(linea.substr(0, primera), linea.substr(primera + 1, segunda - primera - 1), metros)) {
                ++resultado.insertados;
            } else {
                ++resultado.actualizados;
            }
        } catch (const std::invalid_argument &error) {
            ++resultado.rechazados;
            rechazados.push_back({{"linea", numero}, {"texto", linea}, {"motivo", error.what()}});
        }
    }
    if (resultado.total == 0) throw std::invalid_argument("El archivo de rutas está vacío");

    const nlohmann::ordered_json reporte = {
        {"total", resultado.total},
        {"insertados", resultado.insertados},
        {"actualizados", resultado.actualizados},
        {"cantidadRechazados", resultado.rechazados},
        {"rechazados", rechazados},
    };
    resultado.reporteJson = reporte.dump(2);
    return resultado;
}

// =============================================================================================
// Consultas
// =============================================================================================

NodoDepartamento *GrafoDirigido::buscarPorClave(const std::string &clave) const {
    NodoDepartamento *actual = primerDepartamento;
    while (actual != nullptr && actual->clave != clave) actual = actual->siguiente;
    return actual;
}

const NodoDepartamento *GrafoDirigido::buscarDepartamento(const std::string &nombre) const {
    return buscarPorClave(normalizarNombre(nombre));
}

const NodoRuta *GrafoDirigido::buscarRuta(const std::string &origen, const std::string &destino) const {
    const NodoDepartamento *desde = buscarDepartamento(origen);
    const NodoDepartamento *hasta = buscarDepartamento(destino);
    return desde == nullptr || hasta == nullptr ? nullptr : buscarEnLista(*desde, hasta);
}

void GrafoDirigido::recorrerDepartamentos(const std::function<void(const NodoDepartamento &)> &visitar) const {
    for (const NodoDepartamento *actual = primerDepartamento; actual != nullptr; actual = actual->siguiente) {
        visitar(*actual);
    }
}

bool GrafoDirigido::estaVacio() const {
    return primerDepartamento == nullptr;
}

int GrafoDirigido::cantidadDepartamentos() const {
    return totalDepartamentos;
}

int GrafoDirigido::cantidadRutas() const {
    return totalRutas;
}

// =============================================================================================
// Dijkstra
// =============================================================================================

namespace {
    // Lo que Dijkstra sabe de cada departamento mientras avanza.
    struct EstadoDijkstra {
        static constexpr long long SIN_ALCANZAR = -1;

        // Menor distancia conocida desde el origen.
        long long metros = SIN_ALCANZAR;
        // Desde qué departamento llegamos con esa distancia. Sirve para reconstruir el camino.
        const NodoDepartamento *anterior = nullptr;
        // Su distancia ya es definitiva.
        bool visitado = false;
    };
}

RutaMinima GrafoDirigido::calcularRutaMinima(const std::string &origen, const std::string &destino) const {
    const NodoDepartamento *desde = buscarDepartamento(origen);
    const NodoDepartamento *hasta = buscarDepartamento(destino);
    if (desde == nullptr || hasta == nullptr) {
        throw std::invalid_argument("El departamento \"" + limpiarEspacios(desde == nullptr ? origen : destino) +
                                    "\" no está en la red vial");
    }

    // Una fila por departamento, en la posición de su índice.
    const auto estados = std::make_unique<EstadoDijkstra[]>(static_cast<std::size_t>(totalDepartamentos));
    estados[desde->indice].metros = 0;

    while (true) {
        // 1. Elegimos el departamento sin visitar más cercano al origen. Como no hay distancias
        //    negativas, ningún otro camino puede mejorarlo: su distancia ya es definitiva.
        const NodoDepartamento *actual = nullptr;
        for (const NodoDepartamento *d = primerDepartamento; d != nullptr; d = d->siguiente) {
            const EstadoDijkstra &estado = estados[d->indice];
            if (estado.visitado || estado.metros == EstadoDijkstra::SIN_ALCANZAR) continue;
            if (actual == nullptr || estado.metros < estados[actual->indice].metros) actual = d;
        }
        // Terminamos al llegar al destino o cuando ya no queda a dónde avanzar.
        if (actual == nullptr || actual == hasta) break;
        estados[actual->indice].visitado = true;

        // 2. Revisamos si pasar por él acorta el camino hacia sus vecinos.
        for (const NodoRuta *ruta = actual->rutas; ruta != nullptr; ruta = ruta->siguiente) {
            EstadoDijkstra &vecino = estados[ruta->destino->indice];
            const long long metros = estados[actual->indice].metros + ruta->metros;
            if (vecino.metros == EstadoDijkstra::SIN_ALCANZAR || metros < vecino.metros) {
                vecino.metros = metros;
                vecino.anterior = actual;
            }
        }
    }

    // 3. Si alcanzamos el destino, reconstruimos el camino de atrás hacia adelante.
    RutaMinima resultado(desde->nombre, hasta->nombre);
    if (estados[hasta->indice].metros != EstadoDijkstra::SIN_ALCANZAR) {
        for (const NodoDepartamento *d = hasta; d != nullptr; d = estados[d->indice].anterior) {
            resultado.agregarAlInicio(d->nombre, estados[d->indice].metros);
        }
    }
    return resultado;
}

// =============================================================================================
// Graphviz
// =============================================================================================

namespace {
    const char *const COLOR_ATENUADO = "#B8BEC4";
    const char *const COLOR_RUTA = "#D9480F";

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

    // Parada de la ruta que corresponde a un departamento, o nullptr si no pasa por él.
    const ParadaRuta *paradaEn(const RutaMinima &ruta, const NodoDepartamento &departamento) {
        const ParadaRuta *parada = ruta.primera();
        while (parada != nullptr && normalizarNombre(parada->departamento) != departamento.clave) {
            parada = parada->siguiente;
        }
        return parada;
    }

    // La ruta va directamente de un departamento al otro.
    bool usaTramo(const RutaMinima &ruta, const NodoDepartamento &desde, const NodoDepartamento &hasta) {
        const ParadaRuta *parada = paradaEn(ruta, desde);
        return parada != nullptr && parada->siguiente != nullptr && parada->siguiente == paradaEn(ruta, hasta);
    }

    // Colores de un departamento en el reporte de la ruta.
    std::string estiloEnRuta(const RutaMinima &ruta, const NodoDepartamento &departamento) {
        if (departamento.clave == normalizarNombre(ruta.origen())) {
            return ", fillcolor=\"#8FD19E\", color=\"#2F6B3A\", penwidth=3";
        }
        if (departamento.clave == normalizarNombre(ruta.destino())) {
            return std::string(", fillcolor=\"#FFB38A\", color=\"") + COLOR_RUTA + "\", penwidth=3";
        }
        if (paradaEn(ruta, departamento) != nullptr) {
            return std::string(", fillcolor=\"#FFE3B8\", color=\"") + COLOR_RUTA + "\", penwidth=2";
        }
        return std::string(", fillcolor=\"#F1F3F5\", color=\"") + COLOR_ATENUADO + "\", fontcolor=\"#6C757D\"";
    }
}

std::string GrafoDirigido::generarDot(const std::string &titulo) const {
    return dibujar(titulo + "\nDepartamentos: " + std::to_string(totalDepartamentos) + " | Rutas: " +
                       std::to_string(totalRutas),
                   nullptr);
}

std::string GrafoDirigido::generarDotRuta(const RutaMinima &ruta, const std::string &titulo) const {
    const std::string detalle =
        ruta.existe() ? ruta.texto() + "\nDistancia total: " + formatearKilometros(ruta.distanciaMetros())
                      : "Fuera de cobertura: no hay ruta de " + ruta.origen() + " a " + ruta.destino();
    return dibujar(titulo + "\n" + detalle + "\nVerde: origen | Naranja: destino", &ruta);
}

std::string GrafoDirigido::dibujar(const std::string &titulo, const RutaMinima *ruta) const {
    std::ostringstream dot;
    dot << "digraph RedVial {\n";
    dot << "  graph [rankdir=LR, nodesep=0.45, ranksep=0.9, bgcolor=\"white\", labelloc=t,\n"
        << "         fontname=\"Helvetica\", fontsize=16, label=\"";
    // Los saltos de línea del título se escriben como \n dentro del DOT.
    for (char c : escaparDot(titulo)) {
        if (c == '\n') dot << "\\n";
        else dot << c;
    }
    dot << "\"];\n";
    dot << "  node [shape=circle, style=filled, margin=0.04, width=0.9, fontname=\"Helvetica-Bold\", fontsize=11, "
        << "fillcolor=\"#BFE5BF\", color=\"#2F6B3A\", penwidth=1.5];\n";
    dot << "  edge [fontname=\"Helvetica\", fontsize=10, arrowsize=0.8, penwidth=1.3, color=\"#4A7BA6\"];\n\n";

    if (primerDepartamento == nullptr) {
        dot << "  VACIO [shape=note, fillcolor=\"#F2F2F2\", label=\"No hay rutas cargadas\"];\n";
    }
    for (const NodoDepartamento *d = primerDepartamento; d != nullptr; d = d->siguiente) {
        dot << "  D" << d->indice << " [label=\"" << escaparDot(d->nombre) << "\""
            << (ruta == nullptr ? "" : estiloEnRuta(*ruta, *d)) << "];\n";
    }
    dot << "\n";
    for (const NodoDepartamento *d = primerDepartamento; d != nullptr; d = d->siguiente) {
        for (const NodoRuta *r = d->rutas; r != nullptr; r = r->siguiente) {
            dot << "  D" << d->indice << " -> D" << r->destino->indice << " [label=\"" << formatearKilometros(r->metros)
                << "\"";
            if (ruta != nullptr && usaTramo(*ruta, *d, *r->destino)) {
                dot << ", color=\"" << COLOR_RUTA << "\", fontcolor=\"" << COLOR_RUTA
                    << "\", fontname=\"Helvetica-Bold\", penwidth=3.5";
            } else if (ruta != nullptr) {
                dot << ", color=\"" << COLOR_ATENUADO << "\", fontcolor=\"#6C757D\"";
            }
            dot << "];\n";
        }
    }

    dot << "}\n";
    return dot.str();
}

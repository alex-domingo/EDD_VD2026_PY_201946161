#include "estructuras/ArbolBST.h"

#include <cctype>
#include <sstream>
#include <stdexcept>
#include <utility>

#include <json.hpp>

#include "estructuras/ListaDeListas.h"

// =============================================================================================
// Nodo y recorridos
// =============================================================================================

NodoUsuario::NodoUsuario(Usuario usuario)
    : usuario(std::move(usuario)) {
}

Recorrido recorridoDesdeTexto(const std::string &texto) {
    std::string minusculas;
    for (char c : texto) {
        minusculas += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    if (minusculas == "pre" || minusculas == "preorden") return Recorrido::Preorden;
    if (minusculas == "in" || minusculas == "inorden") return Recorrido::Inorden;
    if (minusculas == "post" || minusculas == "postorden") return Recorrido::Postorden;
    throw std::invalid_argument("El recorrido \"" + texto + "\" no existe; use pre, in o post");
}

std::string recorridoATexto(Recorrido recorrido) {
    switch (recorrido) {
        case Recorrido::Preorden: return "Preorden";
        case Recorrido::Inorden: return "Inorden";
        case Recorrido::Postorden: return "Postorden";
    }
    return "Inorden";
}

// Funciones recursivas que trabajan sobre un subárbol. Las dejamos fuera de la clase porque
// solo las necesitamos aquí.
namespace {
    void liberar(NodoUsuario *nodo) {
        if (nodo == nullptr) return;
        // Postorden: primero los hijos y al final el nodo.
        liberar(nodo->izquierdo);
        liberar(nodo->derecho);
        delete nodo;
    }

    void recorrerNodo(const NodoUsuario *nodo, Recorrido recorrido,
                      const std::function<void(const Usuario &)> &visitar) {
        if (nodo == nullptr) return;
        if (recorrido == Recorrido::Preorden) visitar(nodo->usuario);
        recorrerNodo(nodo->izquierdo, recorrido, visitar);
        if (recorrido == Recorrido::Inorden) visitar(nodo->usuario);
        recorrerNodo(nodo->derecho, recorrido, visitar);
        if (recorrido == Recorrido::Postorden) visitar(nodo->usuario);
    }

    int alturaNodo(const NodoUsuario *nodo) {
        if (nodo == nullptr) return 0;
        const int izquierda = alturaNodo(nodo->izquierdo);
        const int derecha = alturaNodo(nodo->derecho);
        return 1 + (izquierda > derecha ? izquierda : derecha);
    }

    // Buscamos por correo en todo el subárbol (preorden); devolvemos el primer nodo que coincide.
    NodoUsuario *buscarCorreoEn(NodoUsuario *nodo, const std::string &correoNormalizado) {
        if (nodo == nullptr) return nullptr;
        if (nodo->usuario.correo == correoNormalizado) return nodo;
        NodoUsuario *encontrado = buscarCorreoEn(nodo->izquierdo, correoNormalizado);
        return encontrado != nullptr ? encontrado : buscarCorreoEn(nodo->derecho, correoNormalizado);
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

ArbolBST::~ArbolBST() {
    limpiar();
}

void ArbolBST::limpiar() {
    liberar(raizArbol);
    raizArbol = nullptr;
    totalUsuarios = 0;
}

// =============================================================================================
// Inserción
// =============================================================================================

std::string ArbolBST::motivoRechazo(int id, const std::string &nombre, const std::string &correo,
                                    const std::string &contrasena) const {
    if (id < 0) return "El id debe ser un número entero no negativo";
    if (recortar(nombre).empty()) return "El nombre no puede estar vacío";
    const std::string correoNormalizado = normalizarCorreo(correo);
    if (!correoValido(correoNormalizado)) return "El correo \"" + correo + "\" no es válido";
    if (contrasena.empty()) return "La contraseña no puede estar vacía";
    if (buscar(id) != nullptr) return "Ya existe un usuario con id " + std::to_string(id);
    if (buscarPorCorreo(correoNormalizado) != nullptr) return "El correo " + correoNormalizado + " ya está registrado";
    return "";
}

Usuario *ArbolBST::insertar(int id, const std::string &nombre, const std::string &correo,
                            const std::string &contrasena, Rol rol, NodoArtista *cartera) {
    const std::string motivo = motivoRechazo(id, nombre, correo, contrasena);
    if (!motivo.empty()) {
        throw std::invalid_argument(motivo);
    }

    auto *nuevo = new NodoUsuario(Usuario(id, recortar(nombre), correo, contrasena, rol, cartera));
    ++totalUsuarios;

    if (raizArbol == nullptr) {
        raizArbol = nuevo;
        return &nuevo->usuario;
    }

    // Bajamos comparando ids hasta encontrar el hueco donde va el nuevo nodo. Ya sabemos que el
    // id no se repite porque lo revisó motivoRechazo.
    NodoUsuario *actual = raizArbol;
    while (true) {
        if (id < actual->usuario.id) {
            if (actual->izquierdo == nullptr) {
                actual->izquierdo = nuevo;
                break;
            }
            actual = actual->izquierdo;
        } else {
            if (actual->derecho == nullptr) {
                actual->derecho = nuevo;
                break;
            }
            actual = actual->derecho;
        }
    }
    return &nuevo->usuario;
}

// =============================================================================================
// Búsqueda
// =============================================================================================

const Usuario *ArbolBST::buscar(int id) const {
    const NodoUsuario *actual = raizArbol;
    while (actual != nullptr) {
        if (id == actual->usuario.id) return &actual->usuario;
        actual = id < actual->usuario.id ? actual->izquierdo : actual->derecho;
    }
    return nullptr;
}

Usuario *ArbolBST::buscar(int id) {
    return const_cast<Usuario *>(static_cast<const ArbolBST *>(this)->buscar(id));
}

const Usuario *ArbolBST::buscarPorCorreo(const std::string &correo) const {
    const NodoUsuario *nodo = buscarCorreoEn(raizArbol, normalizarCorreo(correo));
    return nodo == nullptr ? nullptr : &nodo->usuario;
}

Usuario *ArbolBST::buscarPorCorreo(const std::string &correo) {
    return const_cast<Usuario *>(static_cast<const ArbolBST *>(this)->buscarPorCorreo(correo));
}

// =============================================================================================
// Eliminación
// =============================================================================================

bool ArbolBST::eliminar(int id) {
    // Buscamos el nodo y guardamos a su padre, porque es el padre quien debe soltarlo.
    NodoUsuario *padre = nullptr;
    NodoUsuario *nodo = raizArbol;
    while (nodo != nullptr && nodo->usuario.id != id) {
        padre = nodo;
        nodo = id < nodo->usuario.id ? nodo->izquierdo : nodo->derecho;
    }
    if (nodo == nullptr) {
        return false;
    }
    if (nodo->usuario.esAdministrador()) {
        throw std::logic_error("No se puede eliminar al administrador");
    }

    NodoUsuario *reemplazo;
    if (nodo->izquierdo == nullptr || nodo->derecho == nullptr) {
        // Casos 1 y 2: hoja o un solo hijo. El hijo (o nullptr) sube al lugar del nodo.
        reemplazo = nodo->izquierdo != nullptr ? nodo->izquierdo : nodo->derecho;
    } else {
        // Caso 3: dos hijos. El sucesor inorden es el menor del subárbol derecho; nunca tiene
        // hijo izquierdo.
        NodoUsuario *padreSucesor = nodo;
        NodoUsuario *sucesor = nodo->derecho;
        while (sucesor->izquierdo != nullptr) {
            padreSucesor = sucesor;
            sucesor = sucesor->izquierdo;
        }
        if (padreSucesor != nodo) {
            // Desenganchamos al sucesor: su hijo derecho ocupa su lugar y el sucesor adopta el
            // subárbol derecho completo del nodo que eliminamos.
            padreSucesor->izquierdo = sucesor->derecho;
            sucesor->derecho = nodo->derecho;
        }
        // Si el sucesor era el hijo derecho directo, ya conserva su propio subárbol derecho.
        sucesor->izquierdo = nodo->izquierdo;
        reemplazo = sucesor;
    }

    if (padre == nullptr) {
        raizArbol = reemplazo;
    } else if (padre->izquierdo == nodo) {
        padre->izquierdo = reemplazo;
    } else {
        padre->derecho = reemplazo;
    }

    delete nodo;
    --totalUsuarios;
    return true;
}

// =============================================================================================
// Recorridos y consultas
// =============================================================================================

void ArbolBST::recorrer(Recorrido recorrido, const std::function<void(const Usuario &)> &visitar) const {
    recorrerNodo(raizArbol, recorrido, visitar);
}

void ArbolBST::preorden(const std::function<void(const Usuario &)> &visitar) const {
    recorrer(Recorrido::Preorden, visitar);
}

void ArbolBST::inorden(const std::function<void(const Usuario &)> &visitar) const {
    recorrer(Recorrido::Inorden, visitar);
}

void ArbolBST::postorden(const std::function<void(const Usuario &)> &visitar) const {
    recorrer(Recorrido::Postorden, visitar);
}

bool ArbolBST::estaVacio() const {
    return raizArbol == nullptr;
}

int ArbolBST::cantidad() const {
    return totalUsuarios;
}

int ArbolBST::altura() const {
    return alturaNodo(raizArbol);
}

const NodoUsuario *ArbolBST::raiz() const {
    return raizArbol;
}

// =============================================================================================
// JSON
// =============================================================================================

namespace {
    using json_ordenado = nlohmann::ordered_json;

    json_ordenado usuarioAJson(const Usuario &usuario) {
        const int aprobadas = usuario.obrasAprobadas();
        const Semaforo semaforo = usuario.semaforo();
        json_ordenado resultado = {
            {"id", usuario.id},
            {"nombre", usuario.nombre},
            {"correo", usuario.correo},
            {"rol", rolAClave(usuario.rol)},
            {"rolTexto", rolATexto(usuario.rol)},
            {"obrasAprobadas", nullptr},
            {"semaforo", semaforoAClave(semaforo)},
            {"semaforoTexto", semaforoATexto(semaforo)},
        };
        if (aprobadas >= 0) {
            resultado["obrasAprobadas"] = aprobadas;
        }
        return resultado;
    }

    // Leemos un campo de texto del registro; devolvemos el motivo si falta o no es texto.
    std::string leerTexto(const nlohmann::json &registro, const char *campo, std::string &destino) {
        if (!registro.contains(campo)) return std::string("Falta el campo \"") + campo + "\"";
        if (!registro[campo].is_string()) return std::string("El campo \"") + campo + "\" debe ser texto";
        destino = registro[campo].get<std::string>();
        return "";
    }
}

std::string ArbolBST::recorridoJson(Recorrido recorrido, int sangria) const {
    json_ordenado usuarios = json_ordenado::array();
    int posicion = 0;
    recorrer(recorrido, [&](const Usuario &usuario) {
        json_ordenado fila = {{"posicion", ++posicion}};
        fila.update(usuarioAJson(usuario));
        usuarios.push_back(fila);
    });
    return usuarios.dump(sangria);
}

ResultadoCarga ArbolBST::cargarUsuariosJson(const std::string &json, ListaDeListas *carteras) {
    nlohmann::json registros;
    try {
        registros = nlohmann::json::parse(json);
    } catch (const nlohmann::json::parse_error &error) {
        throw std::invalid_argument(std::string("El archivo de usuarios no es un JSON válido: ") + error.what());
    }
    if (!registros.is_array()) {
        throw std::invalid_argument("El archivo de usuarios debe contener un arreglo de usuarios");
    }

    ResultadoCarga resultado;
    json_ordenado rechazados = json_ordenado::array();
    int posicion = 0;

    for (const auto &registro : registros) {
        ++posicion;
        ++resultado.total;

        int id = -1;
        std::string nombre;
        std::string correo;
        std::string contrasena;
        std::string motivo;

        if (!registro.is_object()) {
            motivo = "El registro no es un objeto JSON";
        } else if (!registro.contains("id")) {
            motivo = "Falta el campo \"id\"";
        } else if (!registro["id"].is_number_integer()) {
            motivo = "El campo \"id\" debe ser un número entero";
        } else {
            const long long idLeido = registro["id"].get<long long>();
            if (idLeido < 0 || idLeido > 2147483647LL) {
                motivo = "El id debe ser un número entero no negativo";
            } else {
                id = static_cast<int>(idLeido);
            }
        }
        if (motivo.empty()) motivo = leerTexto(registro, "nombre", nombre);
        if (motivo.empty()) motivo = leerTexto(registro, "correo", correo);
        if (motivo.empty()) {
            // El enunciado usa "contrasena"; también aceptamos la forma con eñe.
            motivo = leerTexto(registro, registro.contains("contraseña") ? "contraseña" : "contrasena", contrasena);
        }
        if (motivo.empty()) motivo = motivoRechazo(id, nombre, correo, contrasena);
        if (motivo.empty() && carteras != nullptr && carteras->buscarArtista(id) != nullptr) {
            motivo = "Ya existe una cartera de artista con id " + std::to_string(id);
        }

        if (!motivo.empty()) {
            ++resultado.rechazados;
            json_ordenado rechazo = {{"posicion", posicion}, {"id", nullptr}, {"correo", nullptr}, {"motivo", motivo}};
            if (registro.is_object() && registro.contains("id")) rechazo["id"] = registro["id"];
            if (registro.is_object() && registro.contains("correo")) rechazo["correo"] = registro["correo"];
            rechazados.push_back(rechazo);
            continue;
        }

        // Ya validamos todo, así que estas llamadas no deberían lanzar.
        NodoArtista *cartera = carteras != nullptr ? carteras->agregarArtista(id, recortar(nombre)) : nullptr;
        insertar(id, nombre, correo, contrasena, Rol::Artista, cartera);
        ++resultado.insertados;
    }

    json_ordenado reporte = {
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

    std::string idNodo(const NodoUsuario *nodo) {
        return "U" + std::to_string(nodo->usuario.id);
    }

    // Escribimos el nodo y sus aristas, y seguimos con los hijos (preorden).
    // Cuando un nodo tiene un solo hijo agregamos un nodo invisible en el lado vacío; así
    // Graphviz respeta cuál es el izquierdo y cuál el derecho.
    void escribirNodo(std::ostringstream &dot, const NodoUsuario *nodo) {
        const Usuario &usuario = nodo->usuario;
        const Semaforo semaforo = usuario.semaforo();
        const int aprobadas = usuario.obrasAprobadas();

        dot << "  " << idNodo(nodo) << " [fillcolor=\"" << colorSemaforo(semaforo) << "\", label=\""
            << (usuario.esAdministrador() ? "Administrador" : "Artista") << "\\nID: " << usuario.id << "\\n"
            << escaparDot(usuario.nombre) << "\\n" << escaparDot(usuario.correo) << "\\nObras: "
            << (aprobadas < 0 ? std::string("N/A") : std::to_string(aprobadas)) << "\"];\n";

        const bool tieneHijos = nodo->izquierdo != nullptr || nodo->derecho != nullptr;
        if (!tieneHijos) return;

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

std::string ArbolBST::generarDot(const std::string &titulo) const {
    std::ostringstream dot;
    dot << "digraph ArbolBST {\n";
    dot << "  graph [rankdir=TB, nodesep=0.4, ranksep=0.6, bgcolor=\"white\", labelloc=t,\n"
        << "         fontname=\"Helvetica\", fontsize=16,\n"
        << "         label=\"" << escaparDot(titulo) << "\\nUsuarios: " << totalUsuarios
        << " | Altura: " << altura() << "\"];\n";
    dot << "  node [shape=box, style=\"rounded,filled\", fontname=\"Helvetica\", fontsize=10, color=\"#555555\"];\n";
    dot << "  edge [arrowsize=0.6, penwidth=1.1, color=\"#3C6E9F\"];\n\n";

    // Leyenda del semáforo, en una caja aparte arriba a la izquierda.
    dot << "  subgraph cluster_leyenda {\n";
    dot << "    label=\"Semáforo (obras aprobadas)\"; fontsize=11; style=\"rounded\"; color=\"#AAAAAA\";\n";
    dot << "    L_amarillo [fillcolor=\"" << colorSemaforo(Semaforo::Amarillo) << "\", label=\"0 a 2\"];\n";
    dot << "    L_azul [fillcolor=\"" << colorSemaforo(Semaforo::Azul) << "\", label=\"3 a 5\"];\n";
    dot << "    L_verde [fillcolor=\"" << colorSemaforo(Semaforo::Verde) << "\", label=\"6 o más\"];\n";
    dot << "    L_admin [fillcolor=\"" << colorSemaforo(Semaforo::NoAplica) << "\", label=\"Administrador\"];\n";
    dot << "    { rank=same; L_amarillo; L_azul; L_verde; L_admin; }\n";
    dot << "    L_amarillo -> L_azul -> L_verde -> L_admin [style=invis];\n";
    dot << "  }\n\n";

    if (raizArbol == nullptr) {
        dot << "  VACIO [shape=note, fillcolor=\"#F2F2F2\", label=\"El árbol no tiene usuarios\"];\n";
    } else {
        escribirNodo(dot, raizArbol);
    }

    dot << "}\n";
    return dot.str();
}

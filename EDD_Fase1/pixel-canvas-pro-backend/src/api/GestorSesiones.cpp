#include "api/GestorSesiones.h"

#include <chrono>
#include <cstdint>
#include <utility>

NodoSesion::NodoSesion(std::string token, int idUsuario)
    : token(std::move(token)), idUsuario(idUsuario) {
}

GestorSesiones::GestorSesiones() {
    // Mezclamos la semilla del sistema con la hora para que los tokens cambien en cada arranque,
    // incluso en compiladores donde random_device no es realmente aleatorio.
    std::random_device semilla;
    const auto ahora = static_cast<std::uint64_t>(std::chrono::high_resolution_clock::now().time_since_epoch().count());
    std::seed_seq secuencia{semilla(), semilla(), static_cast<unsigned>(ahora), static_cast<unsigned>(ahora >> 32)};
    generador.seed(secuencia);
}

GestorSesiones::~GestorSesiones() {
    limpiar();
}

std::string GestorSesiones::generarToken() {
    const char *const HEXADECIMAL = "0123456789abcdef";
    std::string token;
    do {
        token.clear();
        // Cada número de 64 bits nos da 16 caracteres hexadecimales.
        while (static_cast<int>(token.size()) < LONGITUD_TOKEN) {
            std::uint64_t valor = generador();
            for (int i = 0; i < 16 && static_cast<int>(token.size()) < LONGITUD_TOKEN; ++i) {
                token += HEXADECIMAL[valor & 0xF];
                valor >>= 4;
            }
        }
        // Una repetición es prácticamente imposible, pero si pasa generamos otro.
    } while (usuarioDeToken(token) != SIN_SESION);
    return token;
}

std::string GestorSesiones::crearSesion(int idUsuario) {
    // Insertamos al inicio: O(1).
    auto *nodo = new NodoSesion(generarToken(), idUsuario);
    nodo->siguiente = primera;
    primera = nodo;
    ++totalSesiones;
    return nodo->token;
}

int GestorSesiones::usuarioDeToken(const std::string &token) const {
    if (token.empty()) {
        return SIN_SESION;
    }
    for (const NodoSesion *actual = primera; actual != nullptr; actual = actual->siguiente) {
        if (actual->token == token) {
            return actual->idUsuario;
        }
    }
    return SIN_SESION;
}

bool GestorSesiones::cerrarSesion(const std::string &token) {
    // Recorremos con un puntero al enlace anterior para no tratar aparte el primer nodo.
    NodoSesion **enlace = &primera;
    while (*enlace != nullptr) {
        if ((*enlace)->token == token) {
            NodoSesion *eliminado = *enlace;
            *enlace = eliminado->siguiente;
            delete eliminado;
            --totalSesiones;
            return true;
        }
        enlace = &(*enlace)->siguiente;
    }
    return false;
}

int GestorSesiones::cerrarSesionesDeUsuario(int idUsuario) {
    int cerradas = 0;
    NodoSesion **enlace = &primera;
    while (*enlace != nullptr) {
        if ((*enlace)->idUsuario == idUsuario) {
            NodoSesion *eliminado = *enlace;
            *enlace = eliminado->siguiente;
            delete eliminado;
            --totalSesiones;
            ++cerradas;
        } else {
            enlace = &(*enlace)->siguiente;
        }
    }
    return cerradas;
}

void GestorSesiones::limpiar() {
    while (primera != nullptr) {
        NodoSesion *siguiente = primera->siguiente;
        delete primera;
        primera = siguiente;
    }
    totalSesiones = 0;
}

int GestorSesiones::cantidad() const {
    return totalSesiones;
}

#include "modelos/Usuario.h"

#include <cctype>
#include <utility>

#include "estructuras/ListaDeListas.h"

// =============================================================================================
// Roles
// =============================================================================================

std::string rolATexto(Rol rol) {
    return rol == Rol::Administrador ? "Administrador" : "Artista";
}

std::string rolAClave(Rol rol) {
    return rol == Rol::Administrador ? "ADMIN" : "ARTISTA";
}

// =============================================================================================
// Semáforo
// =============================================================================================

Semaforo semaforoDesdeAprobadas(int obrasAprobadas) {
    if (obrasAprobadas < 0) return Semaforo::NoAplica;
    if (obrasAprobadas <= 2) return Semaforo::Amarillo;
    if (obrasAprobadas <= 5) return Semaforo::Azul;
    return Semaforo::Verde;
}

std::string semaforoATexto(Semaforo semaforo) {
    switch (semaforo) {
        case Semaforo::Amarillo: return "Amarillo";
        case Semaforo::Azul: return "Azul";
        case Semaforo::Verde: return "Verde";
        case Semaforo::NoAplica: return "N/A";
    }
    return "N/A";
}

std::string semaforoAClave(Semaforo semaforo) {
    switch (semaforo) {
        case Semaforo::Amarillo: return "AMARILLO";
        case Semaforo::Azul: return "AZUL";
        case Semaforo::Verde: return "VERDE";
        case Semaforo::NoAplica: return "NO_APLICA";
    }
    return "NO_APLICA";
}

std::string colorSemaforo(Semaforo semaforo) {
    switch (semaforo) {
        case Semaforo::Amarillo: return "#FFE066";
        case Semaforo::Azul: return "#8EC5FF";
        case Semaforo::Verde: return "#8FD694";
        case Semaforo::NoAplica: return "#D9D9D9";
    }
    return "#FFFFFF";
}

// =============================================================================================
// Usuario
// =============================================================================================

Usuario::Usuario(int id, std::string nombre, std::string correo, std::string contrasena, Rol rol,
                 NodoArtista *cartera)
    : id(id), nombre(std::move(nombre)), correo(normalizarCorreo(correo)), contrasena(std::move(contrasena)),
      rol(rol), cartera(cartera) {
}

bool Usuario::esAdministrador() const {
    return rol == Rol::Administrador;
}

int Usuario::obrasAprobadas() const {
    if (esAdministrador()) {
        return -1;
    }
    // Seguimos el enlace a la cabecera y contamos en su lista interna; no recorremos la lista
    // de artistas.
    return cartera == nullptr ? 0 : cartera->contarObras(EstadoObra::Aceptado);
}

Semaforo Usuario::semaforo() const {
    return semaforoDesdeAprobadas(obrasAprobadas());
}

// =============================================================================================
// Correos
// =============================================================================================

std::string normalizarCorreo(const std::string &correo) {
    std::size_t inicio = 0;
    std::size_t fin = correo.size();
    while (inicio < fin && std::isspace(static_cast<unsigned char>(correo[inicio]))) ++inicio;
    while (fin > inicio && std::isspace(static_cast<unsigned char>(correo[fin - 1]))) --fin;

    std::string resultado;
    for (std::size_t i = inicio; i < fin; ++i) {
        resultado += static_cast<char>(std::tolower(static_cast<unsigned char>(correo[i])));
    }
    return resultado;
}

bool correoValido(const std::string &correo) {
    const std::size_t arroba = correo.find('@');
    // Debe haber exactamente una arroba, con texto antes.
    if (arroba == std::string::npos || arroba == 0 || correo.find('@', arroba + 1) != std::string::npos) {
        return false;
    }
    for (char c : correo) {
        if (std::isspace(static_cast<unsigned char>(c))) {
            return false;
        }
    }
    // El dominio necesita un punto que no esté pegado a la arroba ni al final.
    const std::size_t punto = correo.rfind('.');
    return punto != std::string::npos && punto > arroba + 1 && punto < correo.size() - 1;
}

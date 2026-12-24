#include "modelos/Rol.h"

std::string rolATexto(Rol rol) {
    switch (rol) {
        case Rol::Administrador: return "Administrador";
        case Rol::Artista: return "Artista";
        case Rol::Cliente: return "Cliente";
    }
    return "Desconocido";
}

std::string rolAClave(Rol rol) {
    switch (rol) {
        case Rol::Administrador: return "ADMIN";
        case Rol::Artista: return "ARTISTA";
        case Rol::Cliente: return "CLIENTE";
    }
    return "DESCONOCIDO";
}

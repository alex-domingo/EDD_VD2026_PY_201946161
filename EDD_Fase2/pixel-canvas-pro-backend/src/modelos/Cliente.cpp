#include "modelos/Cliente.h"

#include <cctype>
#include <utility>

Cliente::Cliente(const std::string &dpi, std::string nombre, std::string contrasena, bool bloqueado)
    : dpi(normalizarDpi(dpi)), nombre(std::move(nombre)), contrasena(std::move(contrasena)), bloqueado(bloqueado) {
}

std::string normalizarDpi(const std::string &dpi) {
    std::string resultado;
    for (char c : dpi) {
        if (!std::isspace(static_cast<unsigned char>(c))) {
            resultado += c;
        }
    }
    return resultado;
}

bool dpiValido(const std::string &dpi) {
    if (dpi.size() != static_cast<std::size_t>(Cliente::LONGITUD_DPI)) {
        return false;
    }
    for (char c : dpi) {
        if (!std::isdigit(static_cast<unsigned char>(c))) {
            return false;
        }
    }
    return true;
}

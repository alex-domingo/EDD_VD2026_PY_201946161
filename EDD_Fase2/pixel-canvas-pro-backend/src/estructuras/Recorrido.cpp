#include "estructuras/Recorrido.h"

#include <cctype>
#include <stdexcept>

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

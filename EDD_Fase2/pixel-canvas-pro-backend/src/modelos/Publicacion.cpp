#include "modelos/Publicacion.h"

std::string formatearQuetzales(long long centavos) {
    const bool negativo = centavos < 0;
    std::string digitos = std::to_string(centavos);
    if (negativo) digitos.erase(0, 1);
    // Completamos con ceros para tener al menos un entero y dos decimales: 5 -> "005" -> 0.05.
    while (digitos.size() < 3) digitos.insert(0, "0");

    const std::string decimales = digitos.substr(digitos.size() - 2);
    std::string enteros = digitos.substr(0, digitos.size() - 2);
    // Separamos los miles con comas, de derecha a izquierda.
    for (int i = static_cast<int>(enteros.size()) - 3; i > 0; i -= 3) {
        enteros.insert(static_cast<std::size_t>(i), ",");
    }
    return std::string(negativo ? "-Q" : "Q") + enteros + "." + decimales;
}

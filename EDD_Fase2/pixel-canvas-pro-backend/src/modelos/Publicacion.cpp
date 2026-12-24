#include "modelos/Publicacion.h"

#include <cctype>
#include <stdexcept>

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

long long leerQuetzales(const std::string &texto) {
    const std::string blancos = " \t\r\n";
    const std::size_t inicio = texto.find_first_not_of(blancos);
    if (inicio == std::string::npos) throw std::invalid_argument("Falta el precio");
    const std::string limpio = texto.substr(inicio, texto.find_last_not_of(blancos) - inicio + 1);

    const std::string noEsNumero = "El precio \"" + limpio + "\" no es un número";
    const bool negativo = limpio[0] == '-';
    const std::string numero = limpio.substr(negativo ? 1 : 0);
    const std::size_t punto = numero.find('.');
    const std::string enteros = numero.substr(0, punto);
    std::string decimales = punto == std::string::npos ? "" : numero.substr(punto + 1);

    // Un signo solo ("-"), un punto sin enteros (".5") o sin decimales ("5.").
    if (enteros.empty() || (punto != std::string::npos && decimales.empty())) {
        throw std::invalid_argument(noEsNumero);
    }
    for (char c : enteros + decimales) {
        if (!std::isdigit(static_cast<unsigned char>(c))) throw std::invalid_argument(noEsNumero);
    }
    if (negativo) throw std::invalid_argument("El precio no puede ser negativo");
    if (decimales.size() > 2) throw std::invalid_argument("El precio puede tener hasta 2 decimales");

    // Con los dos decimales completos, los dígitos juntos ya son los centavos: 25.5 -> "2550".
    while (decimales.size() < 2) decimales += '0';
    long long centavos = 0;
    for (char c : enteros + decimales) {
        centavos = centavos * 10 + (c - '0');
        if (centavos > PRECIO_MAXIMO_CENTAVOS) {
            throw std::invalid_argument("El precio no puede pasar de " + formatearQuetzales(PRECIO_MAXIMO_CENTAVOS));
        }
    }
    return centavos;
}

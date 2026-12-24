#ifndef PIXEL_CANVAS_PRO_CLIENTE_H
#define PIXEL_CANVAS_PRO_CLIENTE_H

#include <string>

#include "modelos/Rol.h"

// ---------------------------------------------------------------------------------------------
// Cliente del Marketplace. Compra obras, pero no tiene cartera ni semáforo.
//
// Es un modelo aparte de Usuario porque se identifica con su DPI y no con un id ni un correo:
// los artistas viven en el BST y los clientes en la Tabla Hash (subfase 2.2).
//
// Guardamos el DPI como texto: tiene 13 dígitos, así que no cabe en un int, y puede empezar en cero.
// ---------------------------------------------------------------------------------------------
struct Cliente {
    // Cantidad de dígitos de un DPI de Guatemala.
    static constexpr int LONGITUD_DPI = 13;
    // Todos los clientes tienen el mismo rol, así que no gastamos un campo por cada uno.
    static constexpr Rol ROL = Rol::Cliente;

    // Guardamos el DPI normalizado (sin espacios).
    std::string dpi;
    std::string nombre;
    std::string contrasena;
    // Una cuenta bloqueada sigue registrada, pero no puede iniciar sesión.
    bool bloqueado;

    Cliente(const std::string &dpi, std::string nombre, std::string contrasena, bool bloqueado = false);
};

// Quitamos todos los espacios: "1234 56789 0101" y "1234567890101" son el mismo DPI.
std::string normalizarDpi(const std::string &dpi);

// Revisamos que el DPI ya normalizado tenga exactamente 13 dígitos.
bool dpiValido(const std::string &dpi);

#endif // PIXEL_CANVAS_PRO_CLIENTE_H

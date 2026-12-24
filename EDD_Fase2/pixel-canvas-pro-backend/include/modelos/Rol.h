#ifndef PIXEL_CANVAS_PRO_ROL_H
#define PIXEL_CANVAS_PRO_ROL_H

#include <string>

// Los tres roles del sistema. Cada uno vive en su propia estructura:
//   Administrador y Artista -> BST de usuarios (se identifican con un id entero)
//   Cliente                 -> Tabla Hash (se identifica con su DPI)
enum class Rol {
    Administrador,
    Artista,
    Cliente
};

// Texto para la interfaz ("Administrador", "Artista", "Cliente")
// y clave para el JSON ("ADMIN", "ARTISTA", "CLIENTE").
std::string rolATexto(Rol rol);
std::string rolAClave(Rol rol);

#endif // PIXEL_CANVAS_PRO_ROL_H

#ifndef PIXEL_CANVAS_PRO_GESTOR_SESIONES_H
#define PIXEL_CANVAS_PRO_GESTOR_SESIONES_H

#include <random>
#include <string>

#include "estructuras/ContadorInstancias.h"
#include "modelos/Rol.h"

// ---------------------------------------------------------------------------------------------
// Sesiones abiertas de la API.
//
// Al iniciar sesión generamos un token aleatorio y lo guardamos junto al rol y la clave del dueño.
// En cada petición protegida el frontend manda "Authorization: Bearer <token>" y aquí buscamos de
// quién es.
//
// La clave es el id para el administrador y los artistas (BST) y el DPI para los clientes (Tabla
// Hash), así que el rol nos dice en qué estructura buscarla. La guardamos como texto porque un DPI
// de 13 dígitos no cabe en un int.
//
//   primera -> [token A | ADMIN 0] -> [token B | ARTISTA 7] -> [token C | CLIENTE 1234567890101] -> nullptr
//
// Guardamos la clave y no un puntero a la cuenta: así, si el administrador elimina a un artista, una
// sesión olvidada nunca apunta a memoria liberada (además cerramos sus sesiones al eliminarlo).
// Usamos una lista simplemente enlazada propia, igual que en el resto de estructuras.
// Las sesiones viven solo en memoria: al reiniciar el servidor hay que volver a iniciar sesión.
// ---------------------------------------------------------------------------------------------
struct NodoSesion : ContadorInstancias<NodoSesion> {
    std::string token;
    Rol rol;
    std::string clave;
    NodoSesion *siguiente = nullptr;

    NodoSesion(std::string token, Rol rol, std::string clave);
};

class GestorSesiones {
public:
    // Cantidad de caracteres hexadecimales del token (128 bits).
    static constexpr int LONGITUD_TOKEN = 32;

    GestorSesiones();
    ~GestorSesiones();

    // La lista es dueña de sus nodos: no permitimos copias superficiales.
    GestorSesiones(const GestorSesiones &) = delete;
    GestorSesiones &operator=(const GestorSesiones &) = delete;

    // Creamos una sesión nueva para la cuenta y devolvemos su token. Una cuenta puede tener
    // varias sesiones abiertas (por ejemplo, en dos pestañas).
    std::string crearSesion(Rol rol, const std::string &clave);

    // Devolvemos la sesión del token o nullptr si no existe. El puntero deja de servir cuando
    // se cierra esa sesión.
    const NodoSesion *buscarSesion(const std::string &token) const;

    // Cerramos una sesión. Devolvemos false si el token no existía.
    bool cerrarSesion(const std::string &token);

    // Cerramos todas las sesiones de una cuenta (por ejemplo, al eliminarla). Comparamos también
    // el rol, porque un artista y un cliente podrían tener la misma clave. Devolvemos cuántas cerramos.
    int cerrarSesionesDe(Rol rol, const std::string &clave);

    // Liberamos todos los nodos.
    void limpiar();

    int cantidad() const;

private:
    NodoSesion *primera = nullptr;
    int totalSesiones = 0;
    std::mt19937_64 generador;

    // 32 caracteres hexadecimales aleatorios que no estén ya en uso.
    std::string generarToken();
};

#endif // PIXEL_CANVAS_PRO_GESTOR_SESIONES_H

#ifndef PIXEL_CANVAS_PRO_GESTOR_SESIONES_H
#define PIXEL_CANVAS_PRO_GESTOR_SESIONES_H

#include <random>
#include <string>

#include "estructuras/ContadorInstancias.h"

// ---------------------------------------------------------------------------------------------
// Sesiones abiertas de la API.
//
// Al iniciar sesión generamos un token aleatorio y lo guardamos junto al id del usuario. En cada
// petición protegida el frontend manda "Authorization: Bearer <token>" y aquí buscamos de quién es.
//
//   primera -> [token A | id 0] -> [token B | id 7] -> [token C | id 7] -> nullptr
//
// Guardamos el id y no un puntero al Usuario: así, si el administrador elimina a un artista, una
// sesión olvidada nunca apunta a memoria liberada (además cerramos sus sesiones al eliminarlo).
// Usamos una lista simplemente enlazada propia, igual que en el resto de estructuras.
// Las sesiones viven solo en memoria: al reiniciar el servidor hay que volver a iniciar sesión.
// ---------------------------------------------------------------------------------------------
struct NodoSesion : ContadorInstancias<NodoSesion> {
    std::string token;
    int idUsuario;
    NodoSesion *siguiente = nullptr;

    NodoSesion(std::string token, int idUsuario);
};

class GestorSesiones {
public:
    // Valor que devolvemos cuando un token no corresponde a ninguna sesión.
    static constexpr int SIN_SESION = -1;
    // Cantidad de caracteres hexadecimales del token (128 bits).
    static constexpr int LONGITUD_TOKEN = 32;

    GestorSesiones();
    ~GestorSesiones();

    // La lista es dueña de sus nodos: no permitimos copias superficiales.
    GestorSesiones(const GestorSesiones &) = delete;
    GestorSesiones &operator=(const GestorSesiones &) = delete;

    // Creamos una sesión nueva para el usuario y devolvemos su token. Un usuario puede tener
    // varias sesiones abiertas (por ejemplo, en dos pestañas).
    std::string crearSesion(int idUsuario);

    // Devolvemos el id del dueño del token o SIN_SESION si no existe.
    int usuarioDeToken(const std::string &token) const;

    // Cerramos una sesión. Devolvemos false si el token no existía.
    bool cerrarSesion(const std::string &token);

    // Cerramos todas las sesiones de un usuario (lo usamos al eliminarlo). Devolvemos cuántas cerramos.
    int cerrarSesionesDeUsuario(int idUsuario);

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

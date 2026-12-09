#ifndef PIXEL_CANVAS_PRO_USUARIO_H
#define PIXEL_CANVAS_PRO_USUARIO_H

#include <string>

// Declaramos el nodo de la cabecera sin incluir ListaDeListas.h: aquí solo guardamos un puntero.
struct NodoArtista;

// Los dos roles del sistema. El administrador no tiene cartera ni semáforo.
enum class Rol {
    Administrador,
    Artista
};

// Texto para la interfaz ("Administrador", "Artista") y clave para el JSON ("ADMIN", "ARTISTA").
std::string rolATexto(Rol rol);
std::string rolAClave(Rol rol);

// Semáforo de actividad según las obras aprobadas del artista:
// de 0 a 2 amarillo, de 3 a 5 azul y de 6 en adelante verde. El administrador no aplica.
enum class Semaforo {
    Amarillo,
    Azul,
    Verde,
    NoAplica
};

// Calculamos el color del semáforo a partir de la cantidad de obras aprobadas.
Semaforo semaforoDesdeAprobadas(int obrasAprobadas);

// Texto para la interfaz ("Amarillo", ...) y clave para el JSON ("AMARILLO", ...).
std::string semaforoATexto(Semaforo semaforo);
std::string semaforoAClave(Semaforo semaforo);

// Color de relleno para Graphviz; usamos los mismos tonos en el frontend.
std::string colorSemaforo(Semaforo semaforo);

// ---------------------------------------------------------------------------------------------
// Usuario del sistema. Vive dentro de su nodo del BST.
//
// Si es artista, "cartera" apunta a su nodo en la cabecera de la Lista de Listas: así el
// semáforo cuenta sus obras aprobadas directamente, sin buscarlo en la lista. El usuario NO es
// dueño de ese nodo; lo libera la Lista de Listas.
// ---------------------------------------------------------------------------------------------
struct Usuario {
    int id;
    std::string nombre;
    // Guardamos el correo normalizado (sin espacios a los lados y en minúsculas).
    std::string correo;
    std::string contrasena;
    Rol rol;
    NodoArtista *cartera;

    Usuario(int id, std::string nombre, std::string correo, std::string contrasena, Rol rol,
            NodoArtista *cartera = nullptr);

    bool esAdministrador() const;

    // Obras aceptadas de su cartera. Devolvemos -1 para el administrador (se muestra "N/A")
    // y 0 si el artista todavía no tiene cartera enlazada.
    int obrasAprobadas() const;

    Semaforo semaforo() const;
};

// Quitamos los espacios de los extremos y pasamos a minúsculas, para comparar correos.
std::string normalizarCorreo(const std::string &correo);

// Revisamos el formato básico de un correo: texto@dominio.ext, sin espacios.
bool correoValido(const std::string &correo);

#endif // PIXEL_CANVAS_PRO_USUARIO_H

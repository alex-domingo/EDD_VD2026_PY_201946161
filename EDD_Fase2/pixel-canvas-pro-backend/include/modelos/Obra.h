#ifndef PIXEL_CANVAS_PRO_OBRA_H
#define PIXEL_CANVAS_PRO_OBRA_H

#include <string>

#include "estructuras/ContadorInstancias.h"
#include "estructuras/MatrizDispersa.h"

// Ciclo de vida de una obra: Borrador -> En Revisión -> Aceptado o Rechazado.
// Una obra evaluada (Aceptado o Rechazado) ya no cambia de estado.
enum class EstadoObra {
    Borrador,
    EnRevision,
    Aceptado,
    Rechazado
};

// Texto para mostrar en la interfaz y en los reportes: "Borrador", "En Revisión", ...
std::string estadoATexto(EstadoObra estado);

// Clave para el JSON de la API: "BORRADOR", "EN_REVISION", "ACEPTADO", "RECHAZADO".
std::string estadoAClave(EstadoObra estado);

// Convertimos una clave (sin importar mayúsculas/minúsculas) en un estado.
// Lanzamos std::invalid_argument si la clave no corresponde a ningún estado.
EstadoObra estadoDesdeClave(const std::string &clave);

// Revisamos si el ciclo de vida permite pasar de "actual" a "nuevo".
bool transicionValida(EstadoObra actual, EstadoObra nuevo);

// ---------------------------------------------------------------------------------------------
// Obra de Pixel Art. Cada obra es dueña de su lienzo (una Matriz Dispersa en memoria dinámica):
// lo creamos en el constructor y lo liberamos en el destructor.
// ---------------------------------------------------------------------------------------------
struct Obra : ContadorInstancias<Obra> {
    // Entero autoincremental que asigna la Lista de Listas; lo mostramos como ART-001.
    int id;
    std::string nombre;
    EstadoObra estado = EstadoObra::Borrador;
    // Id del artista dueño de la obra (el mismo id que tendrá en el BST).
    int idArtista;
    // Lienzo de la obra. Nunca es nullptr mientras la obra exista.
    MatrizDispersa *lienzo;

    Obra(int id, std::string nombre, int idArtista);
    ~Obra();

    // Una obra es dueña de su lienzo: no permitimos copiarla para no liberarlo dos veces.
    Obra(const Obra &) = delete;
    Obra &operator=(const Obra &) = delete;

    // Código para mostrar: ART-001, ART-042, ART-1234.
    std::string codigo() const;
    static std::string formatearCodigo(int id);
};

#endif // PIXEL_CANVAS_PRO_OBRA_H

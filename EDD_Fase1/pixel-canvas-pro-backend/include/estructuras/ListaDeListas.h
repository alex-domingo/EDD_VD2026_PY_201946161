#ifndef PIXEL_CANVAS_PRO_LISTA_DE_LISTAS_H
#define PIXEL_CANVAS_PRO_LISTA_DE_LISTAS_H

#include <functional>
#include <string>

#include "estructuras/ContadorInstancias.h"
#include "modelos/Obra.h"

// ---------------------------------------------------------------------------------------------
// Lista de Listas que organiza la cartera de obras de cada artista.
//
// La cabecera es una lista CIRCULAR doblemente enlazada de artistas, ordenada por id: el último
// artista apunta al primero con "siguiente" y el primero al último con "anterior". Cada artista
// tiene su propia lista DOBLE (no circular) de obras, en el orden en que las creó. Cada obra es
// dueña de su lienzo, que es una Matriz Dispersa.
//
//        ┌──────────────────────────────────────────────────────┐
//        └─> [Artista 1] <──> [Artista 2] <──> [Artista 5] ─────┘   (y de vuelta por "anterior")
//                 │                                 │
//              [ART-001]                         [ART-002]
//                 ↕                                 ↕
//              [ART-003]                         [ART-004]
//
// Igual que en la Matriz Dispersa, no usamos contenedores de la STL para la estructura: todo son
// punteros propios y memoria dinámica que liberamos en el destructor.
// ---------------------------------------------------------------------------------------------

// Nodo de la lista interna. Es dueño de su obra (y por lo tanto de su lienzo).
struct NodoObra : ContadorInstancias<NodoObra> {
    Obra *obra;

    NodoObra *anterior = nullptr;
    NodoObra *siguiente = nullptr;

    explicit NodoObra(Obra *obra);
    ~NodoObra();

    NodoObra(const NodoObra &) = delete;
    NodoObra &operator=(const NodoObra &) = delete;
};

// Nodo de la cabecera circular. El usuario del BST apunta a este nodo (Usuario::cartera).
struct NodoArtista : ContadorInstancias<NodoArtista> {
    int idArtista;
    std::string nombre;

    NodoArtista *anterior = nullptr;
    NodoArtista *siguiente = nullptr;

    // Extremos de la lista doble de obras; ambos son nullptr si la cartera está vacía.
    NodoObra *primeraObra = nullptr;
    NodoObra *ultimaObra = nullptr;
    int cantidadObras = 0;

    NodoArtista(int idArtista, std::string nombre);

    // Contamos las obras de este artista con un estado. El semáforo del BST la llama con Aceptado
    // siguiendo el puntero del usuario, sin buscar al artista en la cabecera.
    int contarObras(EstadoObra estado) const;
};

class ListaDeListas {
public:
    ListaDeListas() = default;
    ~ListaDeListas();

    // La lista es dueña de todos sus nodos: no permitimos copias superficiales.
    ListaDeListas(const ListaDeListas &) = delete;
    ListaDeListas &operator=(const ListaDeListas &) = delete;

    // ----- Artistas (cabecera circular) -----

    // Agregamos un artista en su posición ordenada por id y devolvemos su nodo.
    // Lanzamos std::invalid_argument si el id ya existe o el nombre está vacío.
    NodoArtista *agregarArtista(int idArtista, const std::string &nombre);

    // Devolvemos el nodo del artista o nullptr si no existe.
    NodoArtista *buscarArtista(int idArtista);
    const NodoArtista *buscarArtista(int idArtista) const;

    // Quitamos al artista de la cabecera y liberamos toda su cartera (obras y lienzos).
    // Devolvemos false si el artista no existía.
    bool eliminarArtista(int idArtista);

    // ----- Obras (listas internas) -----

    // Creamos una obra en Borrador al final de la cartera del artista y devolvemos un puntero a ella.
    // Le asignamos el siguiente id autoincremental. Si "lienzoJson" no está vacío lo cargamos con el
    // formato de capas del enunciado. Lanzamos std::invalid_argument si el artista no existe, el
    // nombre está vacío o el JSON no es válido; en ese caso no creamos nada ni gastamos el id.
    Obra *agregarObra(int idArtista, const std::string &nombre, const std::string &lienzoJson = "");

    // Buscamos una obra por id en todas las carteras (nullptr si no existe).
    Obra *buscarObra(int idObra);
    const Obra *buscarObra(int idObra) const;

    // Buscamos una obra solo dentro de la cartera de un artista (nullptr si no está ahí).
    Obra *buscarObraDeArtista(int idArtista, int idObra);

    // Cambiamos el estado respetando el ciclo Borrador -> En Revisión -> Aceptado/Rechazado.
    // Lanzamos std::invalid_argument si la obra no existe y std::logic_error si el cambio no está
    // permitido (por ejemplo, volver a evaluar una obra ya aceptada).
    void cambiarEstado(int idObra, EstadoObra nuevoEstado);

    // Quitamos una obra de la cartera de su artista y liberamos su lienzo.
    // Devolvemos false si la obra no existía.
    bool eliminarObra(int idObra);

    // Liberamos todos los artistas y obras. El contador de ids de obras NO se reinicia, para que
    // nunca se repita un id que ya pudo llegar al AVL.
    void limpiar();

    // ----- Recorridos y consultas -----

    // Visitamos cada obra de cada artista (artistas por id, obras en orden de creación).
    void recorrerObras(const std::function<void(const NodoArtista &, const Obra &)> &visitar) const;
    // Igual, pero solo las obras con ese estado. Por ejemplo, EnRevision para el panel del administrador.
    void recorrerObras(EstadoObra estado, const std::function<void(const NodoArtista &, const Obra &)> &visitar) const;

    bool estaVacia() const;
    int cantidadArtistas() const;
    int cantidadObras() const;
    // Contamos las obras de un artista con un estado (lo usará el semáforo del BST con Aceptado).
    // Devolvemos 0 si el artista no existe.
    int contarObras(int idArtista, EstadoObra estado) const;

    // Primer artista de la cabecera (nullptr si está vacía). Como la lista es circular, el recorrido
    // termina cuando "siguiente" vuelve a este nodo.
    const NodoArtista *primerArtista() const;

    // Id que recibirá la próxima obra.
    int siguienteIdObra() const;

    // ----- JSON (para la API) -----

    // Arreglo con las obras de un artista. Lanzamos std::invalid_argument si el artista no existe.
    std::string obrasDeArtistaJson(int idArtista, int sangria = 2) const;
    // Arreglo con las obras de todos los artistas que tienen ese estado.
    std::string obrasPorEstadoJson(EstadoObra estado, int sangria = 2) const;

    // ----- Graphviz -----

    // Generamos el DOT: la cabecera de artistas en horizontal, con flechas en ambos sentidos y el
    // cierre circular, y debajo de cada artista su lista de obras en vertical.
    std::string generarDot(const std::string &titulo = "Lista de Listas") const;

private:
    // Primer artista (el de menor id). cabeza->anterior es el último.
    NodoArtista *cabeza = nullptr;
    int totalArtistas = 0;
    int totalObras = 0;
    int proximoIdObra = 1;

    // Buscamos el nodo de la obra y, si lo encontramos, también el artista que la contiene.
    NodoObra *buscarNodoObra(int idObra, NodoArtista **artista = nullptr) const;
    // Liberamos todas las obras de un artista (sin tocar la cabecera).
    void liberarCartera(NodoArtista *artista);
};

#endif // PIXEL_CANVAS_PRO_LISTA_DE_LISTAS_H

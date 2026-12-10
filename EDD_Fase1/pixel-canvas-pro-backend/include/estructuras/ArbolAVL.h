#ifndef PIXEL_CANVAS_PRO_ARBOL_AVL_H
#define PIXEL_CANVAS_PRO_ARBOL_AVL_H

#include <functional>
#include <string>

#include "estructuras/ContadorInstancias.h"
#include "estructuras/Recorrido.h"
#include "modelos/Obra.h"

// ---------------------------------------------------------------------------------------------
// Árbol AVL de la bitácora de obras evaluadas, ordenado por el id de la obra.
//
//                  [ART-004]  FE 0
//                 /         \         (izquierdo: ids menores)
//        [ART-002] FE 0    [ART-006] FE 0
//         /     \            /     \   (derecho: ids mayores)
//   [ART-001] [ART-003] [ART-005] [ART-007]
//
// Es un BST que, después de cada inserción, revisa el factor de equilibrio de cada nodo en el
// camino de regreso a la raíz y rota cuando se desbalancea. Así la altura queda en O(log n) y
// la búsqueda también.
//
// Guardamos TODAS las obras evaluadas (aceptadas y rechazadas), como pide la sección 4.1.02 del
// enunciado: en Graphviz las aceptadas van en verde y las rechazadas en rojo.
//
// Factor de equilibrio: FE = altura(derecho) - altura(izquierdo). Un nodo está balanceado si
// su FE es -1, 0 o 1.
//
// El nodo guarda una COPIA de los datos de la obra, no un puntero a ella: la bitácora es un
// historial y debe sobrevivir aunque luego se elimine al artista y su cartera (Fase 6).
// Igual que en las otras estructuras, solo usamos punteros propios.
// ---------------------------------------------------------------------------------------------

struct NodoAVL : ContadorInstancias<NodoAVL> {
    // Id de la obra (el mismo de la Lista de Listas); es la clave del árbol.
    int idObra;
    std::string nombre;
    // Solo Aceptado o Rechazado: a la bitácora entran obras ya evaluadas.
    EstadoObra estado;
    int idArtista;
    // Posición en la que el administrador evaluó la obra: 1 para la primera, 2 para la segunda...
    int ordenEvaluacion;

    // Altura del subárbol que empieza en este nodo, en niveles: una hoja tiene altura 1.
    int altura = 1;
    NodoAVL *izquierdo = nullptr;
    NodoAVL *derecho = nullptr;

    NodoAVL(int idObra, std::string nombre, EstadoObra estado, int idArtista, int ordenEvaluacion);

    // ART-001, ART-042, ...
    std::string codigo() const;
    // altura(derecho) - altura(izquierdo).
    int factorEquilibrio() const;
};

// Cuántas veces se aplicó cada rotación desde que se creó (o se limpió) el árbol.
// Nos sirve para las pruebas y para mostrarlo en el reporte.
struct ConteoRotaciones {
    // Caso derecha-derecha: el nodo pesa a la derecha y su hijo derecho también.
    int simpleIzquierda = 0;
    // Caso izquierda-izquierda.
    int simpleDerecha = 0;
    // Caso izquierda-derecha: rotamos a la izquierda el hijo izquierdo y luego a la derecha el nodo.
    int dobleIzquierdaDerecha = 0;
    // Caso derecha-izquierda: rotamos a la derecha el hijo derecho y luego a la izquierda el nodo.
    int dobleDerechaIzquierda = 0;

    int total() const;
};

class ArbolAVL {
public:
    ArbolAVL() = default;
    ~ArbolAVL();

    // El árbol es dueño de todos sus nodos: no permitimos copias superficiales.
    ArbolAVL(const ArbolAVL &) = delete;
    ArbolAVL &operator=(const ArbolAVL &) = delete;

    // ----- Inserción -----

    // Insertamos la obra evaluada en su posición por id y rebalanceamos con las rotaciones que
    // hagan falta. Devolvemos un puntero a su nodo.
    // Lanzamos std::invalid_argument (con el motivo) si el id no es positivo o ya existe, si el
    // nombre está vacío o si el estado no es Aceptado ni Rechazado.
    const NodoAVL *insertar(int idObra, const std::string &nombre, EstadoObra estado, int idArtista);

    // Atajo para la capa del sistema: copiamos los datos de una obra que ya se evaluó.
    const NodoAVL *registrarEvaluacion(const Obra &obra);

    // Revisamos si se podría insertar esa obra sin insertarla. Devolvemos el motivo del rechazo
    // o una cadena vacía si todo está bien.
    std::string motivoRechazo(int idObra, const std::string &nombre, EstadoObra estado) const;

    // Liberamos todos los nodos y reiniciamos los contadores.
    // La bitácora no tiene eliminación individual: es un historial.
    void limpiar();

    // ----- Búsqueda -----

    // Bajamos comparando ids: O(log n) porque el árbol está balanceado.
    const NodoAVL *buscar(int idObra) const;
    bool contiene(int idObra) const;

    // ----- Recorridos y consultas -----

    void recorrer(Recorrido recorrido, const std::function<void(const NodoAVL &)> &visitar) const;
    void preorden(const std::function<void(const NodoAVL &)> &visitar) const;
    void inorden(const std::function<void(const NodoAVL &)> &visitar) const;
    void postorden(const std::function<void(const NodoAVL &)> &visitar) const;

    bool estaVacio() const;
    int cantidad() const;
    // Cuántas obras de la bitácora tienen ese estado (Aceptado o Rechazado).
    int contarPorEstado(EstadoObra estado) const;
    // Altura en niveles: 0 si está vacío y 1 si solo tiene la raíz. La leemos del nodo raíz: O(1).
    int altura() const;
    const NodoAVL *raiz() const;
    const ConteoRotaciones &rotaciones() const;

    // ----- JSON (para la API) -----

    // Arreglo con las obras en el orden del recorrido: posición, id, código, nombre, estado,
    // artista, orden de evaluación, altura y factor de equilibrio.
    std::string recorridoJson(Recorrido recorrido = Recorrido::Inorden, int sangria = 2) const;

    // ----- Graphviz -----

    // Generamos el DOT del árbol: cada nodo muestra el código ART-xxx, el nombre, el estado y
    // el FE; verde si la obra fue aceptada y rojo si fue rechazada.
    std::string generarDot(const std::string &titulo = "Bitácora de Arte (AVL)") const;

private:
    NodoAVL *raizArbol = nullptr;
    int totalObras = 0;
    // Último orden de evaluación asignado; el siguiente será este + 1.
    int ultimoOrden = 0;
    ConteoRotaciones conteoRotaciones;
};

// Colores del reporte, para reutilizarlos en la leyenda y en el frontend si hace falta.
std::string colorEstadoBitacora(EstadoObra estado);

#endif // PIXEL_CANVAS_PRO_ARBOL_AVL_H

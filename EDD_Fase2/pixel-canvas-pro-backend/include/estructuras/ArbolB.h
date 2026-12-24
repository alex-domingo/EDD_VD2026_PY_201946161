#ifndef PIXEL_CANVAS_PRO_ARBOL_B_H
#define PIXEL_CANVAS_PRO_ARBOL_B_H

#include <climits>
#include <functional>
#include <string>

#include "estructuras/ContadorInstancias.h"
#include "modelos/Publicacion.h"

// ---------------------------------------------------------------------------------------------
// Árbol B de orden 5 del Marketplace, ordenado por precio.
//
//                       [ Q20.00 | Q50.00 ]
//                      /         |         \  .
//      [ Q5.00 | Q10.00 ]  [ Q25.00 | Q30.00 | Q40.00 ]  [ Q60.00 | Q75.00 ]
//
// Reglas de un Árbol B de orden 5:
//  - Cada nodo tiene como máximo 4 claves y 5 hijos.
//  - Cada nodo tiene como mínimo 2 claves, salvo la raíz, que puede tener 1.
//  - Un nodo interno con n claves tiene n + 1 hijos.
//  - Todas las hojas están en el mismo nivel, así que la altura es O(log n).
//
// Dos obras pueden costar lo mismo, así que la clave es compuesta: primero el precio y, si
// empatan, el id de la obra.
//
// Igual que en las otras estructuras, solo usamos arreglos y punteros propios.
// ---------------------------------------------------------------------------------------------

struct NodoB : ContadorInstancias<NodoB> {
    // Orden del árbol: la cantidad máxima de hijos por nodo.
    static constexpr int ORDEN = 5;
    static constexpr int MAXIMO_CLAVES = ORDEN - 1;
    static constexpr int MINIMO_CLAVES = (ORDEN + 1) / 2 - 1;

    // Reservamos un espacio de más en cada arreglo: al insertar, un nodo lleno recibe primero la
    // quinta clave y enseguida lo dividimos. Fuera de la inserción nunca se usa.
    Publicacion claves[MAXIMO_CLAVES + 1];
    // hijos[i] tiene las claves menores que claves[i]; el último, las mayores que todas.
    NodoB *hijos[ORDEN + 1] = {};
    int cantidadClaves = 0;

    bool esHoja() const;
};

// Cuántas veces reorganizamos los nodos desde que se creó (o se limpió) el árbol.
// Nos sirve para las pruebas y para mostrarlo en el reporte.
struct ConteoArbolB {
    // Un nodo llegó a 5 claves y se partió en dos.
    int divisiones = 0;
    // Un nodo quedó con 1 clave y un hermano le pasó una.
    int prestamos = 0;
    // Un nodo quedó con 1 clave y se unió con un hermano que solo tenía 2.
    int fusiones = 0;
};

class ArbolB {
public:
    // Valor de precioMaximo para buscar "desde Qx en adelante".
    static constexpr long long SIN_PRECIO_MAXIMO = LLONG_MAX;

    ArbolB() = default;
    ~ArbolB();

    // El árbol es dueño de todos sus nodos: no permitimos copias superficiales.
    ArbolB(const ArbolB &) = delete;
    ArbolB &operator=(const ArbolB &) = delete;

    // ----- Inserción -----

    // Ponemos la obra a la venta en su posición por precio, dividiendo los nodos que se llenen.
    // El árbol apunta a la obra, no la copia: hay que eliminarla de aquí antes de liberarla.
    // Lanzamos std::invalid_argument (con el motivo) si el precio no es mayor que cero o si la
    // obra ya está publicada con ese mismo precio. No revisamos si está con otro precio, porque
    // habría que recorrer todo el árbol: eso lo controla quien publica.
    void insertar(const Obra &obra, long long precioCentavos);

    // Revisamos si se podría insertar esa obra sin insertarla. Devolvemos el motivo del rechazo
    // o una cadena vacía si todo está bien.
    std::string motivoRechazo(const Obra &obra, long long precioCentavos) const;

    // ----- Eliminación -----

    // Quitamos una publicación (se vendió o el administrador la retiró). Si un nodo queda con
    // menos de 2 claves, le pide una prestada a un hermano o se fusiona con él.
    // Devolvemos false si no existe. La obra no se libera.
    bool eliminar(long long precioCentavos, int idObra);

    // Liberamos todos los nodos y reiniciamos los contadores.
    void limpiar();

    // ----- Búsqueda -----

    // Bajamos por una sola rama: O(log n). Devolvemos nullptr si no existe.
    // El puntero deja de ser válido al insertar o eliminar, porque las claves cambian de lugar.
    const Publicacion *buscar(long long precioCentavos, int idObra) const;

    // Visitamos, de menor a mayor precio, las publicaciones entre el mínimo y el máximo (ambos
    // incluidos) sin entrar a las ramas que quedan fuera. Devolvemos cuántos nodos revisamos.
    // Lanzamos std::invalid_argument si el mínimo es mayor que el máximo.
    int buscarPorRango(long long precioMinimo, long long precioMaximo,
                       const std::function<void(const Publicacion &)> &visitar) const;

    // ----- Recorrido y consultas -----

    // Visitamos todo el catálogo de menor a mayor precio.
    void recorrer(const std::function<void(const Publicacion &)> &visitar) const;

    bool estaVacio() const;
    // Publicaciones en el árbol (no nodos).
    int cantidad() const;
    int cantidadNodos() const;
    // Altura en niveles: 0 si está vacío y 1 si solo tiene la raíz.
    int altura() const;
    const NodoB *raiz() const;
    const ConteoArbolB &conteo() const;

    // ----- Graphviz -----

    // Generamos el DOT del árbol: cada clave muestra el id, el nombre y el precio de la obra, y
    // debajo van los punteros P0 a P4. Los que no apuntan a ningún hijo salen en gris.
    std::string generarDot(const std::string &titulo = "Árbol B - Marketplace") const;

private:
    NodoB *raizArbol = nullptr;
    int totalPublicaciones = 0;
    ConteoArbolB conteoOperaciones;
};

#endif // PIXEL_CANVAS_PRO_ARBOL_B_H

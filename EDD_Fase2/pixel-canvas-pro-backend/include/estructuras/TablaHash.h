#ifndef PIXEL_CANVAS_PRO_TABLA_HASH_H
#define PIXEL_CANVAS_PRO_TABLA_HASH_H

#include <functional>
#include <string>

#include "estructuras/ContadorInstancias.h"
#include "estructuras/ResultadoCarga.h"
#include "modelos/Cliente.h"

// ---------------------------------------------------------------------------------------------
// Tabla Hash de clientes con encadenamiento separado. La clave es el DPI.
//
//   casilla:   0      1      2      3    ...   10
//             [ ]    [ ]    [ ]    [ ]        [ ]
//              |             |
//           [cliente]    [cliente]
//                            |
//                        [cliente]     <- colisión: cayó en una casilla que ya estaba ocupada
//
// La casilla es el residuo de dividir el DPI entre M (la cantidad de casillas):
//   casilla = DPI mod M
// Si dos DPI caen en la misma casilla, el segundo va al final de su lista enlazada.
//
// Cuando el factor de carga (N / M) pasa de 1 agrandamos la tabla: M pasa al primer número primo
// que sea al menos el doble (11 -> 23 -> 47 -> 97...) y volvemos a repartir los clientes. Duplicar
// es lo que mantiene la inserción y la búsqueda en O(1) promedio. Usamos primos porque así los
// DPI que siguen un patrón (por ejemplo, los que terminan igual) se reparten mejor.
//
// Igual que en las otras estructuras, solo usamos punteros propios.
// ---------------------------------------------------------------------------------------------

// Nodo de la lista de una casilla. Es dueño de su cliente (lo guarda por valor).
struct NodoCliente : ContadorInstancias<NodoCliente> {
    Cliente cliente;
    NodoCliente *siguiente = nullptr;

    explicit NodoCliente(Cliente cliente);
};

// Estado de la tabla en este momento.
struct MetricasTablaHash {
    // N: clientes guardados.
    int cantidad = 0;
    // M: casillas de la tabla.
    int capacidad = 0;
    // N / M.
    double factorCarga = 0.0;
    // Clientes que comparten casilla con otro que llegó antes: N menos las casillas ocupadas.
    int colisiones = 0;
    int casillasOcupadas = 0;
    // Clientes en la casilla más llena: es lo más que recorre una búsqueda.
    int cadenaMasLarga = 0;
};

class TablaHash {
public:
    // Empezamos con pocas casillas para que las colisiones se vean en el reporte.
    static constexpr int CAPACIDAD_INICIAL = 11;
    // Al pasar de este factor de carga hacemos el rehash.
    static constexpr double FACTOR_CARGA_MAXIMO = 1.0;

    TablaHash();
    ~TablaHash();

    // La tabla es dueña de todos sus nodos: no permitimos copias superficiales.
    TablaHash(const TablaHash &) = delete;
    TablaHash &operator=(const TablaHash &) = delete;

    // ----- Inserción -----

    // Insertamos un cliente al final de la lista de su casilla y devolvemos un puntero a él. El
    // puntero sigue siendo válido después de un rehash, porque movemos los nodos sin copiarlos.
    // Lanzamos std::invalid_argument (con el motivo) si el DPI no tiene 13 dígitos o ya existe,
    // o si el nombre o la contraseña están vacíos.
    Cliente *insertar(const std::string &dpi, const std::string &nombre, const std::string &contrasena);

    // Revisamos si se podría insertar ese cliente sin insertarlo. Devolvemos el motivo del
    // rechazo o una cadena vacía si todo está bien.
    std::string motivoRechazo(const std::string &dpi, const std::string &nombre,
                              const std::string &contrasena) const;

    // Cargamos un arreglo JSON con el formato del enunciado: [{dpi, nombre, password}].
    // Los registros inválidos se saltan y se reportan con su motivo; los válidos se insertan
    // aunque otros fallen.
    // Lanzamos std::invalid_argument solo si el texto no es JSON o no es un arreglo.
    ResultadoCarga cargarClientesJson(const std::string &json);

    // ----- Búsqueda -----

    // Vamos directo a la casilla del DPI y recorremos solo su lista: O(1) promedio.
    // Aceptamos el DPI con espacios. Devolvemos nullptr si no está registrado.
    Cliente *buscar(const std::string &dpi);
    const Cliente *buscar(const std::string &dpi) const;

    // ----- Estado de la cuenta -----

    // Un cliente bloqueado sigue en la tabla, pero no puede iniciar sesión.
    // Devolvemos false si el DPI no existe. Repetir la operación no es un error.
    bool bloquear(const std::string &dpi);
    bool desbloquear(const std::string &dpi);

    // Liberamos todos los nodos y volvemos a la capacidad inicial.
    void limpiar();

    // ----- Consultas -----

    // Visitamos los clientes por casilla y, dentro de cada una, en el orden de su lista.
    void recorrer(const std::function<void(int casilla, const Cliente &)> &visitar) const;

    bool estaVacia() const;
    int cantidad() const;
    int capacidad() const;
    double factorCarga() const;
    // Casilla que le toca a un DPI con la capacidad actual, o -1 si el DPI no es válido.
    int casillaDe(const std::string &dpi) const;
    // Recorremos la tabla para calcular las métricas: O(N + M).
    MetricasTablaHash metricas() const;

    // ----- Graphviz -----

    // Generamos el DOT con las casillas numeradas en fila, las listas hacia abajo y N, M y el
    // factor de carga en el título. Las cuentas bloqueadas van en rojo. Nunca mostramos contraseñas.
    std::string generarDot(const std::string &titulo = "Tabla Hash - Gestión de Clientes") const;

private:
    // Arreglo dinámico con el primer nodo de cada casilla (nullptr si está vacía).
    NodoCliente **casillas;
    int totalCasillas;
    int totalClientes = 0;

    bool cambiarBloqueo(const std::string &dpi, bool bloqueado);
    // Pasamos los nodos a una tabla más grande.
    void agrandar();
};

#endif // PIXEL_CANVAS_PRO_TABLA_HASH_H

#ifndef PIXEL_CANVAS_PRO_GRAFO_DIRIGIDO_H
#define PIXEL_CANVAS_PRO_GRAFO_DIRIGIDO_H

#include <functional>
#include <string>

#include "estructuras/ContadorInstancias.h"
#include "estructuras/ResultadoCarga.h"
#include "estructuras/RutaMinima.h"

// ---------------------------------------------------------------------------------------------
// Grafo dirigido ponderado con la red vial entre departamentos, en listas de adyacencia.
//
//   departamentos      rutas que salen de cada uno
//   [Guatemala] ──> [Sololá, 125 km] ──> [Petén, 500 km]
//        |
//   [Sololá]    ──> [Petén, 300 km]
//        |
//   [Petén]         (no sale ninguna)
//
// Reglas:
//  - Las rutas tienen un solo sentido: Guatemala -> Petén no crea Petén -> Guatemala.
//  - Los nombres se comparan sin distinguir mayúsculas, tildes ni espacios de más: "Petén" y
//    " peten" son el mismo departamento. Mostramos el nombre como se escribió la primera vez.
//  - Si se repite una ruta, actualizamos su distancia.
//  - Las distancias son mayores que cero. Dijkstra lo necesita: con distancias negativas podría
//    dar una ruta que no es la más corta.
//
// Guardamos las distancias en metros enteros, por lo mismo que los precios van en centavos: al
// sumar decimales aparecen errores de redondeo.
//
// Igual que en las otras estructuras, solo usamos punteros propios.
// ---------------------------------------------------------------------------------------------

struct NodoDepartamento;

// Una ruta que sale de un departamento. El destino no es suyo, solo lo apunta.
struct NodoRuta : ContadorInstancias<NodoRuta> {
    const NodoDepartamento *destino;
    long long metros;
    NodoRuta *siguiente = nullptr;

    NodoRuta(const NodoDepartamento *destino, long long metros);
};

struct NodoDepartamento : ContadorInstancias<NodoDepartamento> {
    std::string nombre;
    // Nombre en minúsculas, sin tildes ni espacios de más. Con esto comparamos.
    std::string clave;
    // Posición en la lista de departamentos, desde 0. Dijkstra la usa como índice de su tabla.
    int indice;
    NodoRuta *rutas = nullptr;
    NodoDepartamento *siguiente = nullptr;

    NodoDepartamento(std::string nombre, std::string clave, int indice);
};

class GrafoDirigido {
public:
    // Límite de una ruta (100,000 km). Evita que una distancia mal escrita desborde las sumas.
    static constexpr long long METROS_MAXIMOS = 100000000;

    GrafoDirigido() = default;
    ~GrafoDirigido();

    // El grafo es dueño de todos sus nodos: no permitimos copias superficiales.
    GrafoDirigido(const GrafoDirigido &) = delete;
    GrafoDirigido &operator=(const GrafoDirigido &) = delete;

    // ----- Inserción -----

    // Registramos una ruta y creamos los departamentos que falten. Devolvemos true si la ruta es
    // nueva y false si ya existía y solo actualizamos su distancia.
    // Lanzamos std::invalid_argument (con el motivo) si falta un nombre, si el origen y el destino
    // son el mismo o si la distancia no es mayor que cero. En ese caso el grafo no cambia.
    bool insertarRuta(const std::string &origen, const std::string &destino, long long metros);

    // Cargamos un .txt con una ruta por línea: "origen, destino, distancia en km".
    // Aceptamos UTF-8 (con o sin BOM) y ANSI, que son las opciones comunes del Bloc de notas.
    // Las líneas vacías se ignoran; las inválidas se saltan y se reportan con su número y motivo.
    // Lanzamos std::invalid_argument solo si el archivo está vacío o guardado en UTF-16.
    ResultadoCarga cargarRutasTxt(const std::string &contenido);

    // Liberamos todos los departamentos y rutas.
    void limpiar();

    // ----- Consultas -----

    // Devolvemos nullptr si no existe. No importan las mayúsculas, las tildes ni los espacios.
    const NodoDepartamento *buscarDepartamento(const std::string &nombre) const;
    // Ruta directa entre dos departamentos, o nullptr si no hay.
    const NodoRuta *buscarRuta(const std::string &origen, const std::string &destino) const;

    // Visitamos los departamentos en el orden en que se registraron.
    void recorrerDepartamentos(const std::function<void(const NodoDepartamento &)> &visitar) const;

    bool estaVacio() const;
    int cantidadDepartamentos() const;
    int cantidadRutas() const;

    // ----- Dijkstra -----

    // Calculamos el camino más corto. Si no se puede llegar, la ruta devuelta tiene existe() en
    // false. Si el origen y el destino son el mismo, es una sola parada con 0 km.
    // Lanzamos std::invalid_argument si alguno de los dos departamentos no está en la red.
    // Costo: O(V² + E), con V departamentos y E rutas.
    RutaMinima calcularRutaMinima(const std::string &origen, const std::string &destino) const;

    // ----- Graphviz -----

    // Generamos el DOT de la red completa, con las distancias en km.
    std::string generarDot(const std::string &titulo = "Grafo Dirigido - Red Vial de Departamentos") const;

    // La misma red con la ruta resaltada y lo demás en gris. Si la ruta no existe, el título avisa
    // que el destino está fuera de cobertura.
    std::string generarDotRuta(const RutaMinima &ruta, const std::string &titulo = "Ruta Óptima de Envío") const;

private:
    NodoDepartamento *primerDepartamento = nullptr;
    int totalDepartamentos = 0;
    int totalRutas = 0;

    NodoDepartamento *buscarPorClave(const std::string &clave) const;
    NodoDepartamento *obtenerOCrear(const std::string &nombre);
    std::string dibujar(const std::string &titulo, const RutaMinima *ruta) const;
};

// Leemos una distancia escrita en kilómetros, con punto decimal opcional: "125" -> 125000 metros,
// "12.5" -> 12500. Lanzamos std::invalid_argument (con el motivo) si no es un número mayor que cero,
// si tiene más de 3 decimales o si pasa de METROS_MAXIMOS.
long long leerKilometros(const std::string &texto);

// Distancia para mostrar: 125000 -> "125 km", 12500 -> "12.5 km".
std::string formatearKilometros(long long metros);

#endif // PIXEL_CANVAS_PRO_GRAFO_DIRIGIDO_H

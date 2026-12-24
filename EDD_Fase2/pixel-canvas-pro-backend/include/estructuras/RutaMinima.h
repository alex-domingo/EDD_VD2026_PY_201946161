#ifndef PIXEL_CANVAS_PRO_RUTA_MINIMA_H
#define PIXEL_CANVAS_PRO_RUTA_MINIMA_H

#include <string>

#include "estructuras/ContadorInstancias.h"

// ---------------------------------------------------------------------------------------------
// Resultado de Dijkstra: el camino completo entre dos departamentos, como lista enlazada.
//
//   Guatemala (0 km) -> Sololá (125 km) -> Petén (425 km)
//
// Guarda los nombres como texto y no apunta al grafo, así que una compra puede conservar su ruta
// aunque después cambie la red vial.
// ---------------------------------------------------------------------------------------------

struct ParadaRuta : ContadorInstancias<ParadaRuta> {
    std::string departamento;
    // Metros recorridos desde el origen hasta esta parada.
    long long metrosAcumulados = 0;
    ParadaRuta *siguiente = nullptr;

    ParadaRuta(std::string departamento, long long metrosAcumulados);
};

class RutaMinima {
public:
    // Empieza sin paradas, es decir, sin ruta entre los dos departamentos.
    RutaMinima(std::string origen, std::string destino);
    ~RutaMinima();

    // La ruta es dueña de sus paradas: al copiarla duplicamos la lista.
    RutaMinima(const RutaMinima &otra);
    RutaMinima(RutaMinima &&otra) noexcept;
    // Recibimos por valor: sirve para copiar y para mover.
    RutaMinima &operator=(RutaMinima otra) noexcept;

    // Dijkstra reconstruye el camino del destino al origen, por eso agregamos al inicio.
    void agregarAlInicio(const std::string &departamento, long long metrosAcumulados);

    // false si no se puede llegar al destino: está fuera de cobertura.
    bool existe() const;
    const std::string &origen() const;
    const std::string &destino() const;
    // Distancia total. Solo tiene sentido si existe() es true; si no, devolvemos 0.
    long long distanciaMetros() const;
    int cantidadParadas() const;
    // Primera parada (el origen), o nullptr si no hay ruta.
    const ParadaRuta *primera() const;
    // "Guatemala → Sololá → Petén", o una cadena vacía si no hay ruta.
    std::string texto() const;

private:
    std::string nombreOrigen;
    std::string nombreDestino;
    ParadaRuta *primeraParada = nullptr;
};

#endif // PIXEL_CANVAS_PRO_RUTA_MINIMA_H

#ifndef PIXEL_CANVAS_PRO_RESULTADO_CARGA_H
#define PIXEL_CANVAS_PRO_RESULTADO_CARGA_H

#include <string>

// Resultado de una carga masiva: los contadores y el detalle en JSON para mostrarlo en la interfaz.
// Lo comparten la carga de artistas (Árbol BST), la de clientes (Tabla Hash) y la de rutas (Grafo).
struct ResultadoCarga {
    int total = 0;
    int insertados = 0;
    // Solo lo usan las rutas: una que ya existía cambia su distancia. En las otras cargas queda en 0.
    int actualizados = 0;
    int rechazados = 0;
    // {"total": n, "insertados": n, "cantidadRechazados": n, "rechazados": [{"posicion", ..., "motivo"}, ...]}
    // Cada rechazo identifica el registro con sus propios campos: "id" y "correo" en los artistas,
    // "dpi" y "nombre" en los clientes. En las rutas trae "linea" y "texto" en lugar de "posicion",
    // y el reporte agrega "actualizados".
    std::string reporteJson;
};

#endif // PIXEL_CANVAS_PRO_RESULTADO_CARGA_H

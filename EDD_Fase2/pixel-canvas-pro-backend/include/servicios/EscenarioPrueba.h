#ifndef PIXEL_CANVAS_PRO_ESCENARIO_PRUEBA_H
#define PIXEL_CANVAS_PRO_ESCENARIO_PRUEBA_H

#include <string>

#include "servicios/SistemaPixelCanvas.h"

// Lo que dejó la carga del escenario, para mostrarlo en consola y revisarlo en las pruebas.
struct ResumenEscenario {
    // Resultado de la carga masiva de usuarios.json (insertados y rechazados con su motivo).
    ResultadoCarga usuarios;
    int obrasCreadas = 0;
    int obrasEvaluadas = 0;
    // Enviadas a revisión que quedaron esperando al administrador.
    int obrasEnRevision = 0;
    int obrasEnBorrador = 0;
    // Una línea por evaluación: código, decisión y la rotación que provocó en el AVL.
    std::string bitacora;

    // Datos de la Fase 2. Quedan en cero si el escenario no los trae.
    ResultadoCarga clientes;
    ResultadoCarga rutas;
    int obrasEnVenta = 0;
};

// ---------------------------------------------------------------------------------------------
// Escenario de prueba (Fase 11, ampliado en la 2.10).
//
// Leemos EDD_Fase2/datos-prueba/escenario.json y lo aplicamos al sistema con las mismas
// operaciones que usa la API, en este orden:
//
//   1. carga masiva de usuarios.json (con un id y un correo repetidos que se rechazan);
//   2. cada artista crea sus obras importando un lienzo de varias capas;
//   3. las obras que se evalúan (y las marcadas con "enviar") pasan a En Revisión;
//   4. el administrador evalúa en el orden del archivo, elegido para provocar las cuatro
//      rotaciones del AVL;
//   5. carga masiva de clientes.json (con un DPI repetido y uno corto que se rechazan);
//   6. carga masiva de rutas.txt (con una distancia negativa que se rechaza);
//   7. los artistas publican las obras de "publicaciones", suficientes para dividir el Árbol B.
//
// Los pasos 5 a 7 son opcionales: un escenario de la Fase 1, sin esos datos, también se carga.
//
// Las obras se nombran con una "clave" (V1, M2, ...) porque su id lo asigna la Lista de Listas.
// Lo usan las pruebas integrales y el backend cuando lo iniciamos con --datos-prueba.
// ---------------------------------------------------------------------------------------------
class EscenarioPrueba {
public:
    static constexpr const char *ARCHIVO_ESCENARIO = "escenario.json";

    // Carpeta datos-prueba del repositorio (la fija CMake); si no está definida, "datos-prueba".
    static std::string directorioPredeterminado();

    // Aplicamos el escenario al sistema. Lanzamos std::runtime_error si falta un archivo o el
    // escenario está mal escrito; los ErrorSistema de las operaciones salen tal cual.
    static ResumenEscenario cargar(SistemaPixelCanvas &sistema,
                                   const std::string &directorio = directorioPredeterminado());

    // Leemos un archivo de texto completo. Lanzamos std::runtime_error si no se puede abrir.
    static std::string leerArchivo(const std::string &ruta);
};

#endif // PIXEL_CANVAS_PRO_ESCENARIO_PRUEBA_H

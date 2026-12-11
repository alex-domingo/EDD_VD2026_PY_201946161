// Pruebas de la Matriz Dispersa (Fase 2).
// Las ejecutamos con el objetivo "pruebas_backend" de CLion; no levantan el servidor HTTP.

#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string>

#include "Pruebas.h"
#include "estructuras/MatrizDispersa.h"
#include "graphviz/GeneradorGraphviz.h"

namespace {
    // Revisamos que todos los punteros de la matriz sean coherentes entre sí:
    //  - las cabeceras están ordenadas y su lista doble es simétrica (anterior <-> siguiente);
    //  - cada fila está ordenada por columna y cada columna por fila;
    //  - izquierda/derecha y arriba/abajo son simétricos;
    //  - ninguna cabecera está vacía y el total de celdas coincide con cantidadPixeles().
    // Devolvemos una descripción del primer problema o una cadena vacía si todo está bien.
    std::string revisarIntegridad(const MatrizDispersa &matriz) {
        int celdasPorFilas = 0;
        const NodoCabecera *anterior = nullptr;
        for (const NodoCabecera *fila = matriz.primeraFila(); fila != nullptr; fila = fila->siguiente) {
            if (fila->anterior != anterior) return "la lista de filas no es simétrica en la fila " + std::to_string(fila->indice);
            if (anterior != nullptr && anterior->indice >= fila->indice) return "las cabeceras de filas no están ordenadas";
            if (fila->primero == nullptr) return "la cabecera de la fila " + std::to_string(fila->indice) + " está vacía";
            if (fila->primero->izquierda != nullptr) return "la primera celda de una fila tiene vecino a la izquierda";
            for (const NodoCelda *celda = fila->primero; celda != nullptr; celda = celda->derecha) {
                ++celdasPorFilas;
                if (celda->fila != fila->indice) return "una celda está en una fila que no le corresponde";
                if (celda->derecha != nullptr && celda->derecha->izquierda != celda) return "derecha/izquierda no son simétricos";
                if (celda->derecha != nullptr && celda->derecha->columna <= celda->columna) return "una fila no está ordenada por columna";
                if (matriz.buscar(celda->fila, celda->columna) != celda) return "buscar() no encuentra una celda existente";
            }
            anterior = fila;
        }

        int celdasPorColumnas = 0;
        anterior = nullptr;
        for (const NodoCabecera *columna = matriz.primeraColumna(); columna != nullptr; columna = columna->siguiente) {
            if (columna->anterior != anterior) return "la lista de columnas no es simétrica";
            if (anterior != nullptr && anterior->indice >= columna->indice) return "las cabeceras de columnas no están ordenadas";
            if (columna->primero == nullptr) return "la cabecera de la columna " + std::to_string(columna->indice) + " está vacía";
            if (columna->primero->arriba != nullptr) return "la primera celda de una columna tiene vecino arriba";
            for (const NodoCelda *celda = columna->primero; celda != nullptr; celda = celda->abajo) {
                ++celdasPorColumnas;
                if (celda->columna != columna->indice) return "una celda está en una columna que no le corresponde";
                if (celda->abajo != nullptr && celda->abajo->arriba != celda) return "abajo/arriba no son simétricos";
                if (celda->abajo != nullptr && celda->abajo->fila <= celda->fila) return "una columna no está ordenada por fila";
            }
            anterior = columna;
        }

        if (celdasPorFilas != matriz.cantidadPixeles()) return "el total recorrido por filas no coincide con cantidadPixeles()";
        if (celdasPorColumnas != matriz.cantidadPixeles()) return "el total recorrido por columnas no coincide con cantidadPixeles()";
        return "";
    }

    // Compara dos matrices celda por celda (mismas coordenadas y mismos colores).
    bool mismasCeldas(const MatrizDispersa &a, const MatrizDispersa &b) {
        if (a.cantidadPixeles() != b.cantidadPixeles()) return false;
        for (const NodoCabecera *fila = a.primeraFila(); fila != nullptr; fila = fila->siguiente) {
            for (const NodoCelda *celda = fila->primero; celda != nullptr; celda = celda->derecha) {
                if (b.obtenerColor(celda->fila, celda->columna) != celda->color) return false;
            }
        }
        return true;
    }

    template <typename Funcion>
    bool lanzaInvalidArgument(Funcion funcion) {
        try {
            funcion();
        } catch (const std::invalid_argument &) {
            return true;
        }
        return false;
    }

    // Generamos el SVG si Graphviz está instalado; si no, dejamos al menos el .dot.
    void generarReporte(Contador &contador, const MatrizDispersa &matriz, const std::string &titulo,
                        const std::string &nombre) {
        try {
            const std::string ruta = GeneradorGraphviz::generarSvg(matriz.generarDot(titulo), nombre);
            contador.verificar(true, "SVG generado en " + ruta);
        } catch (const std::runtime_error &error) {
            const std::string rutaDot = GeneradorGraphviz::guardarDot(matriz.generarDot(titulo), nombre);
            std::cout << "  [AVISO] " << error.what() << "\n          Dejamos el DOT en " << rutaDot << "\n";
        }
    }

    // ------------------------------------------------------------------------------------------

    void probarMatrizVacia(Contador &c) {
        std::cout << "\n-- Matriz vacía --\n";
        MatrizDispersa matriz;
        c.verificar(matriz.estaVacia(), "una matriz nueva está vacía");
        c.verificar(matriz.alto() == 0 && matriz.ancho() == 0, "su tamaño es 0 x 0");
        c.verificar(matriz.buscar(0, 0) == nullptr, "buscar en una matriz vacía devuelve nullptr");
        c.verificar(!matriz.eliminar(3, 3), "eliminar en una matriz vacía devuelve false");
        c.verificar(matriz.exportarJson(-1) == R"([{"id_capa":1,"pixeles":[]}])", "exportar una matriz vacía da una capa sin píxeles");
    }

    void probarInsertarYBuscar(Contador &c) {
        std::cout << "\n-- Insertar, actualizar y buscar --\n";
        MatrizDispersa matriz;
        // Insertamos en desorden a propósito para probar que las listas quedan ordenadas.
        c.verificar(matriz.insertar(3, 5, "#FF0000"), "insertar (3,5) crea un nodo nuevo");
        matriz.insertar(0, 2, "#00ff00");
        matriz.insertar(3, 0, "#0000FF");
        matriz.insertar(1, 2, "#abc");
        matriz.insertar(3, 2, "#123456");
        matriz.insertar(Pixel(0, 7, "#FFFFFF"));

        c.verificar(matriz.cantidadPixeles() == 6, "tenemos 6 píxeles");
        c.verificar(matriz.cantidadFilasConPixeles() == 3, "hay 3 cabeceras de fila (0, 1, 3)");
        c.verificar(matriz.cantidadColumnasConPixeles() == 4, "hay 4 cabeceras de columna (0, 2, 5, 7)");
        c.verificar(matriz.alto() == 4 && matriz.ancho() == 8, "el lienzo mide 4 x 8");
        c.verificar(matriz.obtenerColor(0, 2) == "#00FF00", "guardamos el color en mayúsculas");
        c.verificar(matriz.obtenerColor(1, 2) == "#AABBCC", "expandimos #abc a #AABBCC");
        c.verificar(matriz.obtenerColor(2, 2).empty(), "una celda vacía no tiene color");
        c.verificar(revisarIntegridad(matriz).empty(), "los enlaces son coherentes " + revisarIntegridad(matriz));

        // Vecinos ortogonales de (3,2): izquierda (3,0), derecha (3,5), arriba (1,2).
        const NodoCelda *centro = matriz.buscar(3, 2);
        c.verificar(centro != nullptr && centro->izquierda == matriz.buscar(3, 0), "(3,2) tiene a (3,0) a su izquierda");
        c.verificar(centro != nullptr && centro->derecha == matriz.buscar(3, 5), "(3,2) tiene a (3,5) a su derecha");
        c.verificar(centro != nullptr && centro->arriba == matriz.buscar(1, 2), "(3,2) tiene a (1,2) arriba");
        c.verificar(centro != nullptr && centro->abajo == nullptr, "(3,2) no tiene a nadie abajo");

        c.verificar(!matriz.insertar(3, 5, "#00FFFF"), "volver a pintar (3,5) solo actualiza");
        c.verificar(matriz.obtenerColor(3, 5) == "#00FFFF" && matriz.cantidadPixeles() == 6, "el color cambió y el total sigue en 6");

        c.verificar(lanzaInvalidArgument([&] { matriz.insertar(-1, 0, "#FFFFFF"); }), "rechazamos una fila negativa");
        c.verificar(lanzaInvalidArgument([&] { matriz.insertar(0, 0, "rojo"); }), "rechazamos un color sin formato #RRGGBB");
        c.verificar(lanzaInvalidArgument([&] { matriz.insertar(0, 0, "#GG0000"); }), "rechazamos un color no hexadecimal");
        c.verificar(matriz.cantidadPixeles() == 6, "un error no modifica la matriz");
    }

    void probarEliminar(Contador &c) {
        std::cout << "\n-- Eliminar --\n";
        MatrizDispersa matriz;
        matriz.insertar(0, 0, "#111111");
        matriz.insertar(0, 1, "#222222");
        matriz.insertar(0, 2, "#333333");
        matriz.insertar(1, 1, "#444444");
        matriz.insertar(4, 4, "#555555");

        c.verificar(matriz.eliminar(0, 1), "eliminamos (0,1), que está en medio de su fila");
        c.verificar(matriz.buscar(0, 0)->derecha == matriz.buscar(0, 2), "(0,0) ahora apunta a (0,2)");
        c.verificar(matriz.buscar(1, 1)->arriba == nullptr, "(1,1) queda primera en su columna");
        c.verificar(matriz.cantidadColumnasConPixeles() == 4, "la columna 1 sigue existiendo por (1,1)");

        c.verificar(matriz.eliminar(4, 4), "eliminamos (4,4), único píxel de su fila y su columna");
        c.verificar(matriz.cantidadFilasConPixeles() == 2 && matriz.cantidadColumnasConPixeles() == 3,
                    "borramos también las cabeceras vacías de la fila 4 y la columna 4");
        c.verificar(matriz.alto() == 2 && matriz.ancho() == 3, "el lienzo se reduce a 2 x 3");
        c.verificar(!matriz.eliminar(4, 4), "eliminar una celda ya vacía devuelve false");
        c.verificar(revisarIntegridad(matriz).empty(), "los enlaces siguen coherentes " + revisarIntegridad(matriz));

        matriz.eliminar(0, 0);
        matriz.eliminar(0, 2);
        matriz.eliminar(1, 1);
        c.verificar(matriz.estaVacia() && matriz.primeraFila() == nullptr && matriz.primeraColumna() == nullptr,
                    "al borrar todo no queda ninguna cabecera");

        matriz.establecerTamanoMinimo(16, 16);
        c.verificar(matriz.alto() == 16 && matriz.ancho() == 16, "un lienzo en blanco puede medir 16 x 16");
    }

    void probarJson(Contador &c) {
        std::cout << "\n-- Cargar y exportar JSON --\n";
        // La capa 2 viene antes en el archivo, pero se aplica después: en (0,2) gana el azul.
        const std::string lienzo = R"([
            { "id_capa": 2, "pixeles": [ { "fila": 0, "columna": 2, "color": "#0000FF" } ] },
            { "id_capa": 1, "pixeles": [
                { "fila": 0, "columna": 2, "color": "#FF0000" },
                { "fila": 1, "columna": 1, "color": "#00FF00" },
                { "fila": 2, "columna": 3, "color": "#ffff00" }
            ] }
        ])";
        MatrizDispersa matriz;
        matriz.cargarDesdeJson(lienzo);
        c.verificar(matriz.cantidadPixeles() == 3, "cargamos 3 píxeles distintos");
        c.verificar(matriz.obtenerColor(0, 2) == "#0000FF", "la capa con id_capa mayor gana en (0,2)");
        c.verificar(matriz.obtenerColor(2, 3) == "#FFFF00", "normalizamos los colores del JSON");

        // Ida y vuelta: exportamos y volvemos a cargar; deben quedar las mismas celdas.
        MatrizDispersa copia;
        copia.cargarDesdeJson(matriz.exportarJson());
        c.verificar(mismasCeldas(matriz, copia), "exportar y volver a cargar da el mismo lienzo");

        // Pintar encima sin reemplazar.
        matriz.cargarDesdeJson(R"([{ "id_capa": 1, "pixeles": [ { "fila": 5, "columna": 5, "color": "#000000" } ] }])", false);
        c.verificar(matriz.cantidadPixeles() == 4, "con reemplazar = false pintamos encima del lienzo");

        // Errores: la matriz no debe cambiar.
        const int antes = matriz.cantidadPixeles();
        c.verificar(lanzaInvalidArgument([&] { matriz.cargarDesdeJson("esto no es json"); }), "rechazamos texto que no es JSON");
        c.verificar(lanzaInvalidArgument([&] { matriz.cargarDesdeJson(R"({"id_capa": 1})"); }), "rechazamos un objeto en lugar de un arreglo");
        c.verificar(lanzaInvalidArgument([&] { matriz.cargarDesdeJson(R"([{"pixeles": []}])"); }), "rechazamos una capa sin id_capa");
        c.verificar(lanzaInvalidArgument([&] {
            matriz.cargarDesdeJson(R"([{"id_capa": 1, "pixeles": [
                {"fila": 9, "columna": 9, "color": "#FFFFFF"},
                {"fila": 0, "columna": -3, "color": "#FFFFFF"} ]}])");
        }), "rechazamos una columna negativa");
        c.verificar(matriz.cantidadPixeles() == antes && matriz.buscar(9, 9) == nullptr,
                    "un JSON con errores no deja píxeles a medias");

        try {
            matriz.cargarDesdeJson(R"([{"id_capa": 7, "pixeles": [{"fila": 0, "columna": 0, "color": "azul"}]}])");
        } catch (const std::invalid_argument &error) {
            std::cout << "  Ejemplo de mensaje de error: " << error.what() << "\n";
        }

        // Movimiento: la matriz destino se queda con los nodos y la origen queda vacía.
        MatrizDispersa destino = std::move(matriz);
        c.verificar(destino.cantidadPixeles() == antes && matriz.estaVacia(), "mover una matriz transfiere sus nodos");
    }

    void probarLienzoPequeno(Contador &c) {
        std::cout << "\n-- Lienzo pequeño (corazón 7 x 7) --\n";
        const std::string corazon = R"([
            { "id_capa": 1, "pixeles": [
                {"fila":0,"columna":1,"color":"#C00000"},{"fila":0,"columna":2,"color":"#C00000"},
                {"fila":0,"columna":4,"color":"#C00000"},{"fila":0,"columna":5,"color":"#C00000"},
                {"fila":1,"columna":0,"color":"#C00000"},{"fila":1,"columna":3,"color":"#C00000"},
                {"fila":1,"columna":6,"color":"#C00000"},{"fila":2,"columna":0,"color":"#C00000"},
                {"fila":2,"columna":6,"color":"#C00000"},{"fila":3,"columna":1,"color":"#C00000"},
                {"fila":3,"columna":5,"color":"#C00000"},{"fila":4,"columna":2,"color":"#C00000"},
                {"fila":4,"columna":4,"color":"#C00000"},{"fila":5,"columna":3,"color":"#C00000"}
            ] },
            { "id_capa": 2, "pixeles": [
                {"fila":1,"columna":1,"color":"#FF6B6B"},{"fila":1,"columna":2,"color":"#FF6B6B"},
                {"fila":1,"columna":4,"color":"#FF6B6B"},{"fila":1,"columna":5,"color":"#FF6B6B"},
                {"fila":2,"columna":2,"color":"#FF6B6B"},{"fila":2,"columna":4,"color":"#FF6B6B"},
                {"fila":3,"columna":3,"color":"#FF6B6B"},{"fila":2,"columna":3,"color":"#FF6B6B"}
            ] }
        ])";
        MatrizDispersa matriz;
        matriz.cargarDesdeJson(corazon);
        matriz.establecerTamanoMinimo(7, 7);
        c.verificar(matriz.cantidadPixeles() == 22, "el corazón tiene 22 píxeles");
        c.verificar(revisarIntegridad(matriz).empty(), "los enlaces son coherentes " + revisarIntegridad(matriz));

        // Editamos: borramos un píxel y pintamos otro, como haría el editor del frontend.
        matriz.eliminar(3, 3);
        matriz.insertar(6, 3, "#000000");
        c.verificar(matriz.obtenerColor(3, 3).empty() && matriz.obtenerColor(6, 3) == "#000000", "editamos el lienzo");

        const std::string rutaJson = GeneradorGraphviz::guardarTexto(matriz.exportarJson(), "matriz_pequena.json");
        std::cout << "  Exportamos el lienzo a " << rutaJson << "\n";
        generarReporte(c, matriz, "Lienzo pequeño: corazón", "matriz_pequena");
    }

    void probarLienzoGrande(Contador &c) {
        std::cout << "\n-- Lienzo grande (30 x 64) --\n";
        const int filas = 30;
        const int columnas = 64;
        const auto inicio = std::chrono::steady_clock::now();

        // Dibujamos un patrón: marco negro, diagonales verdes y un tablero en el centro.
        MatrizDispersa matriz;
        int esperados = 0;
        for (int f = 0; f < filas; ++f) {
            for (int c2 = 0; c2 < columnas; ++c2) {
                const bool marco = f == 0 || f == filas - 1 || c2 == 0 || c2 == columnas - 1;
                const bool diagonal = (c2 - f) % 8 == 0 || (c2 + f) % 8 == 0;
                const bool tablero = f >= 10 && f < 20 && c2 >= 24 && c2 < 40 && (f + c2) % 2 == 0;
                if (marco) {
                    matriz.insertar(f, c2, "#000000");
                } else if (tablero) {
                    matriz.insertar(f, c2, "#1F77B4");
                } else if (diagonal) {
                    matriz.insertar(f, c2, "#2CA02C");
                } else {
                    continue;
                }
                ++esperados;
            }
        }
        c.verificar(matriz.cantidadPixeles() == esperados, "insertamos " + std::to_string(esperados) + " píxeles");
        c.verificar(matriz.alto() == filas && matriz.ancho() == columnas, "el lienzo mide 30 x 64");

        // Borramos media diagonal y volvemos a revisar todos los enlaces.
        int borrados = 0;
        for (int f = 1; f < filas - 1; ++f) {
            for (int c2 = 1; c2 < columnas / 2; ++c2) {
                if (matriz.obtenerColor(f, c2) == "#2CA02C" && matriz.eliminar(f, c2)) {
                    ++borrados;
                }
            }
        }
        c.verificar(matriz.cantidadPixeles() == esperados - borrados,
                    "borramos " + std::to_string(borrados) + " píxeles verdes de la mitad izquierda");
        c.verificar(revisarIntegridad(matriz).empty(), "los enlaces siguen coherentes " + revisarIntegridad(matriz));

        // Ida y vuelta por JSON con el lienzo grande.
        MatrizDispersa copia;
        copia.cargarDesdeJson(matriz.exportarJson());
        c.verificar(mismasCeldas(matriz, copia), "el lienzo grande sobrevive a exportar y cargar");

        const auto fin = std::chrono::steady_clock::now();
        std::cout << "  Tiempo de las operaciones: "
                  << std::chrono::duration_cast<std::chrono::milliseconds>(fin - inicio).count() << " ms\n";

        GeneradorGraphviz::guardarTexto(matriz.exportarJson(), "matriz_grande.json");
        generarReporte(c, matriz, "Lienzo grande: patrón de prueba", "matriz_grande");
    }
}

namespace {
    // Lienzo con el formato del enunciado (con sangría, como lo guarda un editor): una capa de
    // lado x lado con un degradado. Con lado = 700 pesa unos 30 MB, como el archivo de la calificación.
    std::string lienzoPesado(int lado) {
        static const char *const HEX = "0123456789ABCDEF";
        std::string texto = "[\n    {\n        \"id_capa\": 1,\n        \"pixeles\": [\n";
        texto.reserve(static_cast<std::size_t>(lado) * lado * 64);
        for (int f = 0; f < lado; ++f) {
            for (int c = 0; c < lado; ++c) {
                const int r = f * 255 / lado;
                const int g = c * 255 / lado;
                const int b = (f ^ c) & 255;
                texto += "            {\"fila\": " + std::to_string(f) + ", \"columna\": " + std::to_string(c) +
                         ", \"color\": \"#";
                texto += HEX[r >> 4];
                texto += HEX[r & 15];
                texto += HEX[g >> 4];
                texto += HEX[g & 15];
                texto += HEX[b >> 4];
                texto += HEX[b & 15];
                texto += (f == lado - 1 && c == lado - 1) ? "\"}\n" : "\"},\n";
            }
        }
        texto += "        ]\n    }\n]\n";
        return texto;
    }

    // La carga masiva (ordenar y enlazar al final) debe dejar exactamente lo mismo que insertar
    // píxel por píxel en el orden de las capas.
    void probarCargaMasiva(Contador &c) {
        std::cout << "\n-- Carga masiva desde JSON --\n";
        // Tres capas desordenadas por id que se pisan entre sí, con coordenadas pseudoaleatorias.
        unsigned int semilla = 12345;
        auto aleatorio = [&semilla](int maximo) {
            semilla = semilla * 1103515245u + 12345u;
            return static_cast<int>((semilla >> 16) % static_cast<unsigned int>(maximo));
        };
        const int idsCapas[] = {3, 1, 2};
        const char *const colores[] = {"#112233", "#ABCDEF", "#F0A"};
        std::string texto = "[";
        MatrizDispersa esperada;
        // Primero armamos los píxeles de cada capa y luego los aplicamos en orden de id (1, 2, 3).
        std::string pixelesPorCapa[3];
        int filas[3][400];
        int columnas[3][400];
        for (int k = 0; k < 3; ++k) {
            for (int p = 0; p < 400; ++p) {
                filas[k][p] = aleatorio(40);
                columnas[k][p] = aleatorio(55);
                pixelesPorCapa[k] += (p > 0 ? "," : "") + std::string("{\"fila\":") + std::to_string(filas[k][p]) +
                                     ",\"columna\":" + std::to_string(columnas[k][p]) + ",\"color\":\"" +
                                     colores[k] + "\"}";
            }
            texto += (k > 0 ? "," : "") + std::string("{\"id_capa\":") + std::to_string(idsCapas[k]) +
                     ",\"pixeles\":[" + pixelesPorCapa[k] + "]}";
        }
        texto += "]";
        for (int id = 1; id <= 3; ++id) {
            for (int k = 0; k < 3; ++k) {
                if (idsCapas[k] != id) continue;
                for (int p = 0; p < 400; ++p) esperada.insertar(filas[k][p], columnas[k][p], colores[k]);
            }
        }
        MatrizDispersa cargada;
        cargada.cargarDesdeJson(texto);
        c.verificar(mismasCeldas(cargada, esperada) && cargada.cantidadPixeles() == esperada.cantidadPixeles(),
                    "la carga masiva deja las mismas " + std::to_string(esperada.cantidadPixeles()) +
                    " celdas que insertar una por una (gana la capa de mayor id)");
        c.verificar(revisarIntegridad(cargada).empty(), "los enlaces de la carga masiva son coherentes " +
                                                        revisarIntegridad(cargada));

        // Pintar encima (reemplazar = false) conserva lo que había y pisa solo lo que trae el JSON.
        MatrizDispersa encima;
        encima.insertar(0, 0, "#000000");
        encima.insertar(100, 100, "#00FF00");
        encima.cargarDesdeJson("[{\"id_capa\":1,\"pixeles\":[{\"fila\":0,\"columna\":0,\"color\":\"#FFFFFF\"},"
                               "{\"fila\":5,\"columna\":7,\"color\":\"#FF0000\"}]}]",
                               false);
        c.verificar(encima.cantidadPixeles() == 3 && encima.obtenerColor(0, 0) == "#FFFFFF" &&
                    encima.obtenerColor(100, 100) == "#00FF00" && encima.obtenerColor(5, 7) == "#FF0000" &&
                    revisarIntegridad(encima).empty(),
                    "pintar encima conserva los píxeles anteriores y pisa los repetidos");
    }

    void probarLienzoDe30Mb(Contador &c) {
        std::cout << "\n-- Lienzo pesado (700 x 700, ~30 MB) --\n";
        const std::string texto = lienzoPesado(700);
        c.verificar(texto.size() >= 30u * 1000u * 1000u,
                    "el JSON de prueba pesa " + std::to_string(texto.size() / (1024 * 1024)) + " MB");

        const auto inicio = std::chrono::steady_clock::now();
        MatrizDispersa matriz;
        matriz.cargarDesdeJson(texto);
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() -
                                                                              inicio).count();
        std::cout << "  Carga del lienzo de 30 MB: " << ms << " ms\n";
        // Antes insertábamos uno por uno y tardaba más de 20 s; ahora debe ser cosa de segundos.
        c.verificar(ms < 10000, "el lienzo de 30 MB se carga en menos de 10 s");
        c.verificar(matriz.cantidadPixeles() == 700 * 700 && matriz.alto() == 700 && matriz.ancho() == 700 &&
                    matriz.cantidadFilasConPixeles() == 700 && matriz.cantidadColumnasConPixeles() == 700,
                    "quedan los 490000 píxeles en 700 filas y 700 columnas");
        c.verificar(matriz.obtenerColor(699, 699) == "#FEFE00" && matriz.obtenerColor(0, 0) == "#000000",
                    "las esquinas tienen el color del archivo");

        // El dibujo de Graphviz pasa a la vista compacta: sin celdas vacías ni tooltips.
        c.verificar(matriz.requiereDibujoCompacto(), "un lienzo de 700 x 700 usa la vista compacta de Graphviz");
        const std::string dot = matriz.generarDot("Pesado");
        c.verificar(dot.find("Vista compacta") != std::string::npos && dot.find("vacía") == std::string::npos &&
                    dot.find("N699_699 [") != std::string::npos,
                    "el DOT compacto trae solo los nodos reales");
        MatrizDispersa pequena;
        pequena.insertar(63, 63, "#000000");
        MatrizDispersa justo;
        justo.insertar(64, 63, "#000000");
        c.verificar(!pequena.requiereDibujoCompacto() && justo.requiereDibujoCompacto(),
                    "hasta 64 x 64 celdas dibujamos la cuadrícula completa");
    }
}

void probarMatrizDispersa(Contador &contador) {
    std::cout << "\n===== Matriz Dispersa =====\n";
    probarMatrizVacia(contador);
    probarInsertarYBuscar(contador);
    probarEliminar(contador);
    probarJson(contador);
    probarLienzoPequeno(contador);
    probarLienzoGrande(contador);
    probarCargaMasiva(contador);
    probarLienzoDe30Mb(contador);
}

// Pruebas del Árbol AVL de la bitácora de obras evaluadas (Fase 5).
// Las ejecutamos con el objetivo "pruebas_backend" de CLion; no levantan el servidor HTTP.

#include <climits>
#include <iostream>
#include <stdexcept>
#include <string>

#include <json.hpp>

#include "Pruebas.h"
#include "estructuras/ArbolAVL.h"
#include "estructuras/ListaDeListas.h"
#include "graphviz/GeneradorGraphviz.h"

namespace {
    // Revisamos recursivamente las tres propiedades del AVL en cada nodo:
    //  1. Es un BST: el id está estrictamente entre los límites que imponen sus ancestros.
    //  2. La altura guardada coincide con la altura real del subárbol.
    //  3. Está balanceado: el FE es -1, 0 o 1.
    // Devolvemos la altura real del subárbol y anotamos el primer problema que encontremos.
    int revisarSubarbol(const NodoAVL *nodo, long long minimo, long long maximo, int &nodos, std::string &problema) {
        if (nodo == nullptr) return 0;
        ++nodos;
        const int id = nodo->idObra;
        if (problema.empty() && (id <= minimo || id >= maximo)) {
            problema = "el id " + std::to_string(id) + " está en el lado equivocado";
        }
        const int izquierda = revisarSubarbol(nodo->izquierdo, minimo, id, nodos, problema);
        const int derecha = revisarSubarbol(nodo->derecho, id, maximo, nodos, problema);
        const int real = 1 + (izquierda > derecha ? izquierda : derecha);
        if (problema.empty() && nodo->altura != real) {
            problema = "la altura guardada en " + nodo->codigo() + " no es la real";
        }
        const int fe = derecha - izquierda;
        if (problema.empty() && fe != nodo->factorEquilibrio()) {
            problema = "el FE de " + nodo->codigo() + " no coincide con las alturas";
        }
        if (problema.empty() && (fe < -1 || fe > 1)) {
            problema = "el nodo " + nodo->codigo() + " quedó desbalanceado (FE " + std::to_string(fe) + ")";
        }
        return real;
    }

    std::string revisarIntegridad(const ArbolAVL &arbol) {
        int nodos = 0;
        std::string problema;
        const int altura = revisarSubarbol(arbol.raiz(), LLONG_MIN, LLONG_MAX, nodos, problema);
        if (!problema.empty()) return problema;
        if (nodos != arbol.cantidad()) return "cantidad() no coincide con los nodos del árbol";
        if (altura != arbol.altura()) return "altura() no coincide con la altura real";
        if (arbol.estaVacio() != (nodos == 0)) return "estaVacio() no coincide";
        return "";
    }

    // Juntamos los ids de un recorrido en un texto como "2 1 3".
    std::string idsDe(const ArbolAVL &arbol, Recorrido recorrido) {
        std::string texto;
        arbol.recorrer(recorrido, [&](const NodoAVL &nodo) {
            if (!texto.empty()) texto += " ";
            texto += std::to_string(nodo.idObra);
        });
        return texto;
    }

    template <typename Excepcion, typename Funcion>
    bool lanza(Funcion funcion) {
        try {
            funcion();
        } catch (const Excepcion &) {
            return true;
        }
        return false;
    }

    // Insertamos obras con datos generados a partir del id. Las pares quedan aceptadas y las
    // impares rechazadas, así el reporte muestra los dos colores.
    void insertarIds(ArbolAVL &arbol, std::initializer_list<int> ids) {
        for (int id : ids) {
            arbol.insertar(id, "Obra " + std::to_string(id), id % 2 == 0 ? EstadoObra::Aceptado : EstadoObra::Rechazado,
                           100);
        }
    }

    // Generamos el SVG si Graphviz está instalado; si no, dejamos al menos el .dot.
    void generarReporte(Contador &contador, const ArbolAVL &arbol, const std::string &titulo,
                        const std::string &nombre) {
        try {
            const std::string ruta = GeneradorGraphviz::generarSvg(arbol.generarDot(titulo), nombre);
            contador.verificar(true, "SVG generado en " + ruta);
        } catch (const std::runtime_error &error) {
            const std::string rutaDot = GeneradorGraphviz::guardarDot(arbol.generarDot(titulo), nombre);
            std::cout << "  [AVISO] " << error.what() << "\n          Dejamos el DOT en " << rutaDot << "\n";
        }
    }

    // ------------------------------------------------------------------------------------------

    void probarArbolVacio(Contador &c) {
        std::cout << "\n-- Árbol vacío --\n";
        ArbolAVL arbol;
        c.verificar(arbol.estaVacio() && arbol.cantidad() == 0, "un árbol nuevo está vacío");
        c.verificar(arbol.altura() == 0 && arbol.raiz() == nullptr, "un árbol vacío tiene altura 0 y no tiene raíz");
        c.verificar(arbol.buscar(1) == nullptr && !arbol.contiene(1), "buscar en un árbol vacío devuelve nullptr");
        c.verificar(idsDe(arbol, Recorrido::Inorden).empty(), "el recorrido de un árbol vacío no visita nada");
        c.verificar(arbol.recorridoJson() == "[]", "el JSON de un árbol vacío es un arreglo vacío");
        c.verificar(arbol.rotaciones().total() == 0, "un árbol vacío no ha rotado");
        c.verificar(arbol.generarDot().find("no tiene obras evaluadas") != std::string::npos,
                    "el DOT de un árbol vacío muestra un aviso");
    }

    void probarValidaciones(Contador &c) {
        std::cout << "\n-- Validaciones de inserción --\n";
        ArbolAVL arbol;
        const NodoAVL *nodo = arbol.insertar(7, "Atardecer", EstadoObra::Aceptado, 3);
        c.verificar(nodo != nullptr && nodo->idObra == 7 && nodo->nombre == "Atardecer" && nodo->idArtista == 3,
                    "insertar devuelve el nodo con los datos de la obra");
        c.verificar(nodo->codigo() == "ART-007", "el nodo muestra su id como ART-007");
        c.verificar(nodo->altura == 1 && nodo->factorEquilibrio() == 0, "una hoja tiene altura 1 y FE 0");

        c.verificar(lanza<std::invalid_argument>([&] { arbol.insertar(7, "Otra", EstadoObra::Rechazado, 1); }),
                    "rechazamos un id de obra repetido");
        c.verificar(lanza<std::invalid_argument>([&] { arbol.insertar(0, "Cero", EstadoObra::Aceptado, 1); }),
                    "rechazamos el id 0");
        c.verificar(lanza<std::invalid_argument>([&] { arbol.insertar(-4, "Negativa", EstadoObra::Aceptado, 1); }),
                    "rechazamos un id negativo");
        c.verificar(lanza<std::invalid_argument>([&] { arbol.insertar(8, "   ", EstadoObra::Aceptado, 1); }),
                    "rechazamos un nombre vacío");
        c.verificar(lanza<std::invalid_argument>([&] { arbol.insertar(9, "Borrador", EstadoObra::Borrador, 1); }),
                    "rechazamos una obra en Borrador: todavía no se evaluó");
        c.verificar(lanza<std::invalid_argument>([&] { arbol.insertar(10, "Pendiente", EstadoObra::EnRevision, 1); }),
                    "rechazamos una obra En Revisión");
        c.verificar(arbol.cantidad() == 1 && revisarIntegridad(arbol).empty(),
                    "las inserciones rechazadas no modifican el árbol");

        std::string mensaje;
        try {
            arbol.insertar(7, "Otra", EstadoObra::Aceptado, 1);
        } catch (const std::invalid_argument &error) {
            mensaje = error.what();
        }
        c.verificar(mensaje.find("ART-007") != std::string::npos, "el mensaje del id repetido nombra la obra");
        c.verificar(arbol.motivoRechazo(11, "Nueva", EstadoObra::Rechazado).empty(),
                    "motivoRechazo devuelve vacío para una obra válida");
    }

    // Cada caso con tres inserciones dispara exactamente una rotación y deja como raíz al
    // valor del medio, con FE 0 en los tres nodos.
    void probarCasoRotacion(Contador &c, std::initializer_list<int> ids, const std::string &nombre,
                            int ConteoRotaciones::*contador) {
        ArbolAVL arbol;
        insertarIds(arbol, ids);
        const NodoAVL *raiz = arbol.raiz();
        c.verificar(raiz != nullptr && raiz->idObra == 2 && raiz->izquierdo != nullptr && raiz->izquierdo->idObra == 1 &&
                    raiz->derecho != nullptr && raiz->derecho->idObra == 3,
                    nombre + ": la raíz queda en 2 con 1 a la izquierda y 3 a la derecha");
        c.verificar(arbol.rotaciones().*contador == 1 && arbol.rotaciones().total() == 1,
                    nombre + ": se cuenta exactamente esa rotación");
        c.verificar(arbol.altura() == 2 && raiz->factorEquilibrio() == 0, nombre + ": altura 2 y FE 0 en la raíz");
        c.verificar(revisarIntegridad(arbol).empty(), nombre + ": el árbol queda íntegro");
    }

    void probarRotaciones(Contador &c) {
        std::cout << "\n-- Las cuatro rotaciones --\n";
        probarCasoRotacion(c, {1, 2, 3}, "simple a la izquierda (1, 2, 3)", &ConteoRotaciones::simpleIzquierda);
        probarCasoRotacion(c, {3, 2, 1}, "simple a la derecha (3, 2, 1)", &ConteoRotaciones::simpleDerecha);
        probarCasoRotacion(c, {3, 1, 2}, "doble izquierda-derecha (3, 1, 2)", &ConteoRotaciones::dobleIzquierdaDerecha);
        probarCasoRotacion(c, {1, 3, 2}, "doble derecha-izquierda (1, 3, 2)", &ConteoRotaciones::dobleDerechaIzquierda);

        // Rotaciones más abajo de la raíz: los subárboles A, B y C deben llegar a su lugar.
        ArbolAVL arbol;
        insertarIds(arbol, {50, 20, 80, 10, 30, 25});
        // 25 desbalancea a 50 por el lado izquierdo-derecho: 30 queda como raíz.
        c.verificar(idsDe(arbol, Recorrido::Preorden) == "30 20 10 25 50 80",
                    "una doble izquierda-derecha en la raíz reacomoda los subárboles (preorden 30 20 10 25 50 80)");
        c.verificar(arbol.rotaciones().dobleIzquierdaDerecha == 1 && arbol.rotaciones().total() == 1,
                    "50, 20, 80, 10, 30, 25 dispara una sola rotación doble izquierda-derecha");
        insertarIds(arbol, {70});
        // 70 desbalancea a 50 (FE +2) con su hijo 80 pesando a la izquierda; la raíz no cambia.
        c.verificar(idsDe(arbol, Recorrido::Preorden) == "30 20 10 25 70 50 80",
                    "una doble derecha-izquierda en un subárbol interno (preorden 30 20 10 25 70 50 80)");
        c.verificar(arbol.rotaciones().dobleDerechaIzquierda == 1 && revisarIntegridad(arbol).empty(),
                    "después de rotar en un subárbol el árbol sigue íntegro");
    }

    void probarOrdenAscendente(Contador &c) {
        std::cout << "\n-- Inserción en orden ascendente y descendente --\n";
        ArbolAVL ascendente;
        bool integroSiempre = true;
        for (int id = 1; id <= 15; ++id) {
            insertarIds(ascendente, {id});
            if (!revisarIntegridad(ascendente).empty()) integroSiempre = false;
        }
        c.verificar(integroSiempre, "el árbol queda íntegro después de cada una de las 15 inserciones ascendentes");
        c.verificar(ascendente.altura() == 4, "15 obras en orden ascendente quedan en altura 4 (un BST normal tendría 15)");
        c.verificar(idsDe(ascendente, Recorrido::Preorden) == "8 4 2 1 3 6 5 7 12 10 9 11 14 13 15",
                    "con 1..15 ascendente el AVL queda como un árbol perfecto (preorden)");
        c.verificar(ascendente.rotaciones().simpleIzquierda == 11 && ascendente.rotaciones().total() == 11,
                    "el orden ascendente solo usa rotaciones simples a la izquierda (11)");

        bool todosFeCero = true;
        ascendente.inorden([&](const NodoAVL &nodo) {
            if (nodo.factorEquilibrio() != 0) todosFeCero = false;
        });
        c.verificar(todosFeCero, "en el árbol perfecto todos los nodos tienen FE 0");

        ArbolAVL descendente;
        for (int id = 15; id >= 1; --id) {
            insertarIds(descendente, {id});
        }
        c.verificar(idsDe(descendente, Recorrido::Preorden) == "8 4 2 1 3 6 5 7 12 10 9 11 14 13 15",
                    "con 15..1 descendente llegamos al mismo árbol perfecto");
        c.verificar(descendente.rotaciones().simpleDerecha == 11 && descendente.rotaciones().total() == 11,
                    "el orden descendente solo usa rotaciones simples a la derecha (11)");
        c.verificar(revisarIntegridad(descendente).empty(), "el árbol descendente queda íntegro");

        generarReporte(c, ascendente, "Bitácora de Arte (AVL) - 15 obras en orden ascendente", "avl_ascendente");
    }

    void probarBusqueda(Contador &c) {
        std::cout << "\n-- Búsqueda --\n";
        ArbolAVL arbol;
        insertarIds(arbol, {40, 20, 60, 10, 30, 50, 70, 5});
        bool encontrados = true;
        for (int id : {40, 20, 60, 10, 30, 50, 70, 5}) {
            const NodoAVL *nodo = arbol.buscar(id);
            if (nodo == nullptr || nodo->idObra != id || nodo->nombre != "Obra " + std::to_string(id)) {
                encontrados = false;
            }
        }
        c.verificar(encontrados, "encontramos cada obra insertada con sus datos");
        c.verificar(arbol.buscar(45) == nullptr && arbol.buscar(1) == nullptr && arbol.buscar(99) == nullptr,
                    "buscar un id que no existe devuelve nullptr");
        c.verificar(arbol.contiene(70) && !arbol.contiene(71), "contiene responde según la búsqueda");
        c.verificar(arbol.buscar(40)->estado == EstadoObra::Aceptado && arbol.buscar(5)->estado == EstadoObra::Rechazado,
                    "cada nodo conserva el estado con el que se evaluó");
    }

    void probarRecorridos(Contador &c) {
        std::cout << "\n-- Recorridos --\n";
        ArbolAVL arbol;
        // Sin rotaciones: el árbol queda con la forma en que lo insertamos.
        insertarIds(arbol, {40, 20, 60, 10, 30, 50, 70});
        c.verificar(arbol.rotaciones().total() == 0, "insertar en este orden no necesita rotaciones");
        c.verificar(idsDe(arbol, Recorrido::Preorden) == "40 20 10 30 60 50 70", "preorden: raíz, izquierdo, derecho");
        c.verificar(idsDe(arbol, Recorrido::Inorden) == "10 20 30 40 50 60 70", "inorden: los ids salen ordenados");
        c.verificar(idsDe(arbol, Recorrido::Postorden) == "10 30 20 50 70 60 40", "postorden: izquierdo, derecho, raíz");

        std::string conAtajos;
        arbol.preorden([&](const NodoAVL &nodo) { conAtajos += std::to_string(nodo.idObra) + " "; });
        arbol.inorden([&](const NodoAVL &nodo) { conAtajos += std::to_string(nodo.idObra) + " "; });
        arbol.postorden([&](const NodoAVL &nodo) { conAtajos += std::to_string(nodo.idObra) + " "; });
        c.verificar(conAtajos == "40 20 10 30 60 50 70 10 20 30 40 50 60 70 10 30 20 50 70 60 40 ",
                    "preorden(), inorden() y postorden() equivalen a recorrer()");

        c.verificar(recorridoDesdeTexto("pre") == Recorrido::Preorden && recorridoDesdeTexto("IN") == Recorrido::Inorden &&
                    recorridoDesdeTexto("Post") == Recorrido::Postorden,
                    "el AVL usa los mismos textos de recorrido que el BST (pre, in, post)");
    }

    void probarJson(Contador &c) {
        std::cout << "\n-- JSON de recorridos --\n";
        ArbolAVL arbol;
        arbol.insertar(3, "Gato \"pixel\"", EstadoObra::Rechazado, 12);
        arbol.insertar(1, "Montaña", EstadoObra::Aceptado, 10);
        arbol.insertar(2, "Río", EstadoObra::Aceptado, 11);

        const nlohmann::json obras = nlohmann::json::parse(arbol.recorridoJson(Recorrido::Preorden));
        c.verificar(obras.is_array() && obras.size() == 3, "el JSON es un arreglo con las 3 obras");
        c.verificar(obras[0]["id"] == 2 && obras[1]["id"] == 1 && obras[2]["id"] == 3,
                    "el JSON respeta el orden del recorrido (preorden 2 1 3, tras la doble izquierda-derecha)");
        const auto &primera = obras[0];
        c.verificar(primera["posicion"] == 1 && primera["codigo"] == "ART-002" && primera["nombre"] == "Río",
                    "cada fila trae posición, código y nombre");
        c.verificar(primera["estado"] == "ACEPTADO" && primera["estadoTexto"] == "Aceptado" && primera["idArtista"] == 11,
                    "cada fila trae el estado (clave y texto) y el artista");
        c.verificar(primera["altura"] == 2 && primera["factorEquilibrio"] == 0, "cada fila trae la altura y el FE");
        c.verificar(obras[2]["ordenEvaluacion"] == 1 && obras[1]["ordenEvaluacion"] == 2 && primera["ordenEvaluacion"] == 3,
                    "guardamos el orden en que el administrador evaluó cada obra");
        c.verificar(obras[2]["nombre"] == "Gato \"pixel\"", "el JSON conserva las comillas del nombre");
    }

    void probarIntegracionListaDeListas(Contador &c) {
        std::cout << "\n-- Evaluaciones desde la Lista de Listas --\n";
        ListaDeListas lista;
        lista.agregarArtista(10, "Ana");
        lista.agregarArtista(20, "Beto");
        ArbolAVL bitacora;

        // Evaluamos como lo hará el sistema en la Fase 6: Borrador -> En Revisión -> evaluada.
        auto evaluar = [&](int idArtista, const std::string &nombre, EstadoObra resultado) {
            Obra *obra = lista.agregarObra(idArtista, nombre);
            lista.cambiarEstado(obra->id, EstadoObra::EnRevision);
            lista.cambiarEstado(obra->id, resultado);
            return bitacora.registrarEvaluacion(*obra);
        };
        const NodoAVL *primera = evaluar(10, "Amanecer", EstadoObra::Aceptado);
        evaluar(20, "Bosque", EstadoObra::Rechazado);
        evaluar(10, "Ciudad", EstadoObra::Aceptado);
        evaluar(20, "Desierto", EstadoObra::Aceptado);

        c.verificar(bitacora.cantidad() == 4, "las cuatro obras evaluadas entran a la bitácora");
        c.verificar(primera->nombre == "Amanecer" && primera->idArtista == 10 && primera->estado == EstadoObra::Aceptado,
                    "registrarEvaluacion copia el nombre, el artista y el estado de la obra");
        c.verificar(bitacora.contarPorEstado(EstadoObra::Aceptado) == 3 &&
                    bitacora.contarPorEstado(EstadoObra::Rechazado) == 1,
                    "contamos 3 aceptadas y 1 rechazada");

        Obra *borrador = lista.agregarObra(10, "Sin terminar");
        c.verificar(lanza<std::invalid_argument>([&] { bitacora.registrarEvaluacion(*borrador); }),
                    "una obra en Borrador no entra a la bitácora");
        const Obra *evaluada = lista.buscarObra(primera->idObra);
        c.verificar(lanza<std::invalid_argument>([&] { bitacora.registrarEvaluacion(*evaluada); }),
                    "una obra no se registra dos veces");

        // La bitácora guarda copias: eliminar al artista no la afecta.
        lista.eliminarArtista(10);
        c.verificar(bitacora.cantidad() == 4 && bitacora.buscar(primera->idObra) != nullptr &&
                    bitacora.buscar(primera->idObra)->nombre == "Amanecer",
                    "la bitácora conserva el historial aunque se elimine la cartera del artista");
    }

    void probarVolumen(Contador &c) {
        std::cout << "\n-- Volumen --\n";
        ArbolAVL arbol;
        // Revolvemos los ids 1..996 con Fisher-Yates y un generador congruencial con semilla fija,
        // así la prueba siempre inserta en el mismo orden. El arreglo es solo de la prueba.
        const int n = 997;
        static int ids[n - 1];
        for (int i = 0; i < n - 1; ++i) ids[i] = i + 1;
        unsigned int semilla = 2026;
        for (int i = n - 2; i > 0; --i) {
            semilla = semilla * 1103515245u + 12345u;
            const int j = static_cast<int>((semilla >> 16) % static_cast<unsigned int>(i + 1));
            const int temporal = ids[i];
            ids[i] = ids[j];
            ids[j] = temporal;
        }
        for (int i = 0; i < n - 1; ++i) {
            const int id = ids[i];
            arbol.insertar(id, "Obra " + std::to_string(id), i % 3 == 0 ? EstadoObra::Rechazado : EstadoObra::Aceptado,
                           i % 7);
        }
        c.verificar(arbol.cantidad() == n - 1, "insertamos 996 obras en orden revuelto");
        c.verificar(revisarIntegridad(arbol).empty(), "las 996 obras cumplen orden, alturas y balance");
        // Cota del AVL: altura < 1.44 * log2(n + 2); para 996 nodos eso es menos de 14.4.
        c.verificar(arbol.altura() <= 14, "la altura se mantiene logarítmica (" + std::to_string(arbol.altura()) + " niveles)");
        const ConteoRotaciones &r = arbol.rotaciones();
        std::cout << "          Rotaciones: " << r.simpleIzquierda << " simples izq, " << r.simpleDerecha
                  << " simples der, " << r.dobleIzquierdaDerecha << " dobles izq-der, " << r.dobleDerechaIzquierda
                  << " dobles der-izq\n";
        c.verificar(arbol.rotaciones().simpleIzquierda > 0 && arbol.rotaciones().simpleDerecha > 0 &&
                    arbol.rotaciones().dobleIzquierdaDerecha > 0 && arbol.rotaciones().dobleDerechaIzquierda > 0,
                    "con datos revueltos aparecen los cuatro tipos de rotación");

        std::string inorden = idsDe(arbol, Recorrido::Inorden);
        std::string esperado;
        for (int id = 1; id < n; ++id) {
            if (!esperado.empty()) esperado += " ";
            esperado += std::to_string(id);
        }
        c.verificar(inorden == esperado, "el inorden de las 996 obras sale ordenado de 1 a 996");

        arbol.limpiar();
        c.verificar(arbol.estaVacio() && arbol.cantidad() == 0 && arbol.rotaciones().total() == 0,
                    "limpiar libera todo y reinicia los contadores");
        const NodoAVL *nuevo = arbol.insertar(5, "Después de limpiar", EstadoObra::Aceptado, 1);
        c.verificar(nuevo->ordenEvaluacion == 1, "después de limpiar el orden de evaluación vuelve a empezar");
    }

    void probarReporte(Contador &c) {
        std::cout << "\n-- Reporte Graphviz --\n";
        ArbolAVL arbol;
        const char *nombres[] = {"Amanecer", "Bosque", "Ciudad", "Desierto", "Espacio", "Faro",
                                 "Galaxia", "Huerto", "Isla", "Jardín"};
        // Evaluamos en un orden que provoca los cuatro tipos de rotación.
        const int ids[] = {5, 9, 7, 1, 3, 2, 10, 8, 4, 6};
        for (int id : ids) {
            arbol.insertar(id, nombres[id - 1], id % 3 == 0 ? EstadoObra::Rechazado : EstadoObra::Aceptado, 100 + id);
        }
        arbol.insertar(11, "Dragón \"rojo\"", EstadoObra::Aceptado, 1);
        c.verificar(revisarIntegridad(arbol).empty(), "el árbol del reporte queda íntegro");
        const ConteoRotaciones &r = arbol.rotaciones();
        c.verificar(r.simpleIzquierda == 1 && r.simpleDerecha == 1 && r.dobleIzquierdaDerecha == 1 &&
                    r.dobleDerechaIzquierda == 1,
                    "las evaluaciones del reporte disparan una rotación de cada tipo");

        const std::string dot = arbol.generarDot();
        const NodoAVL *raiz = arbol.raiz();
        c.verificar(dot.find("A" + std::to_string(raiz->idObra) + " -> A" + std::to_string(raiz->izquierdo->idObra)) !=
                    std::string::npos,
                    "el DOT dibuja las aristas padre -> hijo");
        c.verificar(dot.find("ART-001") != std::string::npos && dot.find("ART-011") != std::string::npos,
                    "cada nodo muestra el código ART-xxx");
        c.verificar(dot.find("\\nAceptado\\nFE: ") != std::string::npos && dot.find("\\nRechazado\\nFE: ") != std::string::npos,
                    "cada nodo muestra su estado y su factor de equilibrio");
        c.verificar(dot.find("A3 [fillcolor=\"" + colorEstadoBitacora(EstadoObra::Rechazado)) != std::string::npos &&
                    dot.find("A1 [fillcolor=\"" + colorEstadoBitacora(EstadoObra::Aceptado)) != std::string::npos,
                    "las obras aceptadas van en verde y las rechazadas en rojo");
        c.verificar(dot.find("Dragón \\\"rojo\\\"") != std::string::npos, "escapamos las comillas de los nombres");
        c.verificar(dot.find("Obras evaluadas: 11") != std::string::npos, "el título muestra la cantidad de obras");
        generarReporte(c, arbol, "Bitácora de Arte (AVL)", "avl_bitacora");
    }
}

void probarArbolAVL(Contador &contador) {
    std::cout << "\n===== AVL de la bitácora de obras =====\n";
    probarArbolVacio(contador);
    probarValidaciones(contador);
    probarRotaciones(contador);
    probarOrdenAscendente(contador);
    probarBusqueda(contador);
    probarRecorridos(contador);
    probarJson(contador);
    probarIntegracionListaDeListas(contador);
    probarVolumen(contador);
    probarReporte(contador);
}

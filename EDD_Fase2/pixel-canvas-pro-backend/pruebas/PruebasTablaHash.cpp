// Pruebas de la Tabla Hash de clientes (subfase 2.2): colisiones, rehash, bloqueo, métricas,
// carga desde JSON y reporte de Graphviz.

#include <iostream>
#include <stdexcept>
#include <string>

#include <json.hpp>

#include "Pruebas.h"
#include "estructuras/TablaHash.h"
#include "graphviz/GeneradorGraphviz.h"

namespace {
    using json = nlohmann::json;

    // 1234567890101 mod 11 = 7 y mod 23 = 0.
    const long long DPI_BASE = 1234567890101LL;

    // DPI de 13 dígitos a una distancia fija del DPI base, para elegir en qué casilla cae.
    std::string dpiCon(long long desplazamiento) {
        return std::to_string(DPI_BASE + desplazamiento);
    }

    void insertarCon(TablaHash &tabla, long long desplazamiento) {
        tabla.insertar(dpiCon(desplazamiento), "Cliente " + std::to_string(desplazamiento), "clave");
    }

    bool lanzaInvalido(TablaHash &tabla, const std::string &dpi, const std::string &nombre,
                       const std::string &contrasena) {
        try {
            tabla.insertar(dpi, nombre, contrasena);
        } catch (const std::invalid_argument &) {
            return true;
        }
        return false;
    }

    // Los DPI de una casilla en el orden de su lista, separados por espacios.
    std::string listaDe(const TablaHash &tabla, int casillaBuscada) {
        std::string texto;
        tabla.recorrer([&](int casilla, const Cliente &cliente) {
            if (casilla != casillaBuscada) return;
            if (!texto.empty()) texto += " ";
            texto += cliente.dpi;
        });
        return texto;
    }

    bool contiene(const std::string &texto, const std::string &parte) {
        return texto.find(parte) != std::string::npos;
    }

    // ------------------------------------------------------------------------------------------

    void probarInsercionYBusqueda(Contador &c) {
        std::cout << "\n-- Tabla Hash: insertar y buscar --\n";
        TablaHash tabla;
        c.verificar(tabla.estaVacia() && tabla.capacidad() == 11 && tabla.buscar(dpiCon(0)) == nullptr,
                    "la tabla empieza vacía con 11 casillas");

        const Cliente *jens = tabla.insertar(" 1234 56789 0101 ", "  Jens Pablo ", "sisaleedd2026");
        c.verificar(jens->dpi == dpiCon(0) && jens->nombre == "Jens Pablo" && jens->contrasena == "sisaleedd2026" &&
                    !jens->bloqueado,
                    "insertamos un cliente con el DPI y el nombre sin espacios sobrantes");
        c.verificar(tabla.buscar(dpiCon(0)) == jens && tabla.buscar("1234 56789 0101") == jens,
                    "lo encontramos por DPI, con o sin espacios");
        c.verificar(tabla.casillaDe(dpiCon(0)) == DPI_BASE % 11, "la casilla es el DPI módulo 11");
        c.verificar(tabla.buscar(dpiCon(11)) == nullptr,
                    "un DPI de la misma casilla que no está registrado no se confunde con el primero");
        c.verificar(tabla.buscar("") == nullptr && tabla.buscar("abc") == nullptr && tabla.casillaDe("abc") == -1,
                    "buscar un DPI mal escrito devuelve nullptr");

        tabla.insertar("0000000000011", "Con ceros", "clave");
        c.verificar(tabla.buscar("0000000000011") != nullptr && tabla.casillaDe("0000000000011") == 0,
                    "un DPI que empieza en cero conserva sus ceros");

        c.verificar(lanzaInvalido(tabla, dpiCon(0), "Otro", "x"), "rechazamos un DPI repetido");
        c.verificar(lanzaInvalido(tabla, "123", "Otro", "x") && lanzaInvalido(tabla, "12345678901O1", "Otro", "x"),
                    "rechazamos un DPI corto o con letras");
        c.verificar(lanzaInvalido(tabla, dpiCon(1), "   ", "x") && lanzaInvalido(tabla, dpiCon(1), "Otro", ""),
                    "rechazamos un nombre o una contraseña vacíos");
        c.verificar(tabla.cantidad() == 2 && tabla.buscar(dpiCon(0))->nombre == "Jens Pablo",
                    "los rechazos no cambian la tabla");
    }

    void probarColisionesYRehash(Contador &c) {
        std::cout << "\n-- Tabla Hash: colisiones y rehash --\n";
        TablaHash tabla;
        // 253 = 11 x 23: estos tres comparten casilla antes y después del rehash.
        insertarCon(tabla, 0);
        insertarCon(tabla, 253);
        insertarCon(tabla, 506);
        // Estos dos solo comparten casilla con ellos mientras M = 11.
        insertarCon(tabla, 11);
        insertarCon(tabla, 22);
        const Cliente *antes = tabla.buscar(dpiCon(253));

        const int casilla = tabla.casillaDe(dpiCon(0));
        c.verificar(listaDe(tabla, casilla) == dpiCon(0) + " " + dpiCon(253) + " " + dpiCon(506) + " " + dpiCon(11) +
                                                   " " + dpiCon(22),
                    "cinco DPI de la misma casilla quedan encadenados en orden de llegada");
        bool encontrados = true;
        for (long long d : {0, 253, 506, 11, 22}) {
            const Cliente *cliente = tabla.buscar(dpiCon(d));
            encontrados = encontrados && cliente != nullptr && cliente->nombre == "Cliente " + std::to_string(d);
        }
        c.verificar(encontrados, "encontramos a los cinco antes del rehash");

        const MetricasTablaHash m = tabla.metricas();
        c.verificar(m.cantidad == 5 && m.capacidad == 11 && m.factorCarga > 0.454 && m.factorCarga < 0.455,
                    "métricas: N = 5, M = 11 y factor de carga 0.45");
        c.verificar(m.colisiones == 4 && m.casillasOcupadas == 1 && m.cadenaMasLarga == 5,
                    "métricas: 4 colisiones, 1 casilla ocupada y cadena más larga de 5");

        // Llegamos justo a N = M: el factor de carga es 1 y todavía no agrandamos.
        for (long long d = 1; d <= 6; ++d) insertarCon(tabla, d);
        c.verificar(tabla.cantidad() == 11 && tabla.capacidad() == 11, "con factor de carga 1 la tabla sigue en 11 casillas");

        insertarCon(tabla, 7);
        c.verificar(tabla.cantidad() == 12 && tabla.capacidad() == 23, "al pasar de 1 hacemos rehash a 23 casillas");

        encontrados = true;
        for (long long d : {0, 253, 506, 11, 22, 1, 2, 3, 4, 5, 6, 7}) {
            const Cliente *cliente = tabla.buscar(dpiCon(d));
            encontrados = encontrados && cliente != nullptr && cliente->nombre == "Cliente " + std::to_string(d);
        }
        c.verificar(encontrados, "encontramos a los doce después del rehash");
        c.verificar(listaDe(tabla, tabla.casillaDe(dpiCon(0))) == dpiCon(0) + " " + dpiCon(253) + " " + dpiCon(506),
                    "tres siguen en la misma casilla y los otros dos se separaron");
        c.verificar(tabla.buscar(dpiCon(253)) == antes, "el rehash mueve los nodos: los punteros siguen siendo válidos");
        c.verificar(lanzaInvalido(tabla, dpiCon(506), "Repetido", "x"), "seguimos detectando repetidos después del rehash");
    }

    void probarMuchosClientes(Contador &c) {
        std::cout << "\n-- Tabla Hash: 5000 clientes --\n";
        const int total = 5000;
        const int vivosAntes = NodoCliente::instanciasVivas();
        TablaHash tabla;
        for (int i = 0; i < total; ++i) insertarCon(tabla, i * 10007LL);

        bool todos = true;
        for (int i = 0; i < total; ++i) todos = todos && tabla.buscar(dpiCon(i * 10007LL)) != nullptr;
        c.verificar(todos && tabla.cantidad() == total, "encontramos a los 5000 después de varios rehash");

        int visitados = 0;
        bool enSuCasilla = true;
        tabla.recorrer([&](int casilla, const Cliente &cliente) {
            ++visitados;
            enSuCasilla = enSuCasilla && casilla == tabla.casillaDe(cliente.dpi);
        });
        c.verificar(visitados == total && enSuCasilla, "el recorrido visita a cada cliente una vez, en su casilla");

        const MetricasTablaHash m = tabla.metricas();
        c.verificar(m.factorCarga <= 1.0 && m.cadenaMasLarga <= 10,
                    "las cadenas se mantienen cortas (M = " + std::to_string(m.capacidad) + ", la más larga tiene " +
                        std::to_string(m.cadenaMasLarga) + ")");
        c.verificar(NodoCliente::instanciasVivas() - vivosAntes == total, "hay un nodo vivo por cliente");

        tabla.limpiar();
        c.verificar(tabla.estaVacia() && tabla.capacidad() == 11 && NodoCliente::instanciasVivas() == vivosAntes,
                    "limpiar libera todos los nodos y vuelve a 11 casillas");
        insertarCon(tabla, 0);
        c.verificar(tabla.buscar(dpiCon(0)) != nullptr, "la tabla se puede usar de nuevo después de limpiarla");
    }

    void probarBloqueo(Contador &c) {
        std::cout << "\n-- Tabla Hash: bloqueo de cuentas --\n";
        TablaHash tabla;
        insertarCon(tabla, 0);
        insertarCon(tabla, 11);
        c.verificar(tabla.bloquear(dpiCon(11)) && tabla.buscar(dpiCon(11))->bloqueado, "bloqueamos una cuenta");
        c.verificar(!tabla.buscar(dpiCon(0))->bloqueado, "la otra cuenta de la misma casilla sigue activa");
        c.verificar(tabla.bloquear(dpiCon(11)) && tabla.buscar(dpiCon(11))->bloqueado,
                    "bloquear dos veces no es un error");

        for (long long d = 1; d <= 10; ++d) insertarCon(tabla, d);
        c.verificar(tabla.capacidad() == 23 && tabla.buscar(dpiCon(11))->bloqueado, "el bloqueo se conserva en el rehash");
        c.verificar(tabla.desbloquear(dpiCon(11)) && !tabla.buscar(dpiCon(11))->bloqueado, "desbloqueamos la cuenta");
        c.verificar(!tabla.bloquear(dpiCon(999)) && !tabla.desbloquear("abc"),
                    "bloquear o desbloquear un DPI que no existe devuelve false");
    }

    void probarCargaJson(Contador &c) {
        std::cout << "\n-- Tabla Hash: carga desde JSON --\n";
        TablaHash tabla;
        const ResultadoCarga ejemplo = tabla.cargarClientesJson(
            R"([{"dpi": "1234567890101", "nombre": "Jens Pablo", "password": "sisaleedd2026"}])");
        c.verificar(ejemplo.total == 1 && ejemplo.insertados == 1 && ejemplo.rechazados == 0 &&
                    tabla.buscar("1234567890101") != nullptr &&
                    tabla.buscar("1234567890101")->contrasena == "sisaleedd2026",
                    "cargamos el ejemplo del enunciado");

        const ResultadoCarga mixta = tabla.cargarClientesJson(R"([
            {"dpi": "2000000000001", "nombre": "Lucía Núñez", "password": "a"},
            {"dpi": "1234567890101", "nombre": "Ya registrado", "password": "secreta"},
            {"dpi": "2000000000001", "nombre": "Repetido en el archivo", "password": "b"},
            {"dpi": "123", "nombre": "DPI corto", "password": "c"},
            {"dpi": 2000000000002, "nombre": "DPI como número", "password": "d"},
            {"nombre": "Sin DPI", "password": "e"},
            {"dpi": "2000000000003", "password": "f"},
            {"dpi": "2000000000004", "nombre": "Sin contraseña"},
            {"dpi": "2000000000005", "nombre": " ", "password": "g"},
            {"dpi": "2000000000006", "nombre": "Contraseña vacía", "password": ""},
            "no es un objeto",
            {"dpi": "2000000000007", "nombre": "Último", "password": "h"}
        ])");
        c.verificar(mixta.total == 12 && mixta.insertados == 2 && mixta.rechazados == 10 && tabla.cantidad() == 3,
                    "insertamos los 2 válidos aunque los otros 10 fallen");
        c.verificar(tabla.buscar("2000000000001")->nombre == "Lucía Núñez" && tabla.buscar("2000000000007") != nullptr,
                    "conservamos las tildes y seguimos después de un rechazo");

        const json reporte = json::parse(mixta.reporteJson);
        const json &rechazados = reporte["rechazados"];
        c.verificar(reporte["total"] == 12 && reporte["insertados"] == 2 && reporte["cantidadRechazados"] == 10 &&
                    rechazados.size() == 10,
                    "el reporte trae los totales y un detalle por rechazo");
        c.verificar(rechazados[0]["posicion"] == 2 && rechazados[0]["dpi"] == "1234567890101" &&
                    rechazados[0]["motivo"] == "Ya existe un cliente con DPI 1234567890101" &&
                    rechazados[1]["motivo"] == "Ya existe un cliente con DPI 2000000000001",
                    "explicamos los DPI repetidos, en la tabla o en el mismo archivo");
        c.verificar(rechazados[2]["motivo"] == "El DPI \"123\" debe tener 13 dígitos" &&
                    rechazados[3]["motivo"] == "El campo \"dpi\" debe ser texto" &&
                    rechazados[4]["motivo"] == "Falta el campo \"dpi\"" && rechazados[4]["dpi"].is_null(),
                    "explicamos los DPI cortos, numéricos o ausentes");
        c.verificar(rechazados[5]["motivo"] == "Falta el campo \"nombre\"" &&
                    rechazados[6]["motivo"] == "Falta el campo \"password\"" &&
                    rechazados[7]["motivo"] == "El nombre no puede estar vacío" &&
                    rechazados[8]["motivo"] == "La contraseña no puede estar vacía" &&
                    rechazados[9]["motivo"] == "El registro no es un objeto JSON",
                    "explicamos los demás campos ausentes o vacíos");
        c.verificar(!contiene(mixta.reporteJson, "secreta"), "el reporte no incluye contraseñas");

        int errores = 0;
        for (const char *malo : {"", "[{", R"({"dpi": "2000000000008"})"}) {
            try {
                tabla.cargarClientesJson(malo);
            } catch (const std::invalid_argument &) {
                ++errores;
            }
        }
        c.verificar(errores == 3 && tabla.cantidad() == 3,
                    "un archivo vacío, roto o que no es un arreglo se rechaza sin cambiar la tabla");
        c.verificar(tabla.cargarClientesJson("[]").total == 0, "un arreglo vacío no es un error");
    }

    void probarReporte(Contador &c) {
        std::cout << "\n-- Tabla Hash: reporte de Graphviz --\n";
        TablaHash tabla;
        c.verificar(contiene(tabla.generarDot(), "N = 0, M = 11, α = 0.00"), "el reporte de una tabla vacía muestra sus casillas");

        tabla.insertar(dpiCon(0), "Jens \"Pablo\"", "sisaleedd2026");
        tabla.insertar(dpiCon(11), "Alejandra Paz", "secreta");
        tabla.insertar(dpiCon(22), "Lucía Núñez", "secreta");
        tabla.insertar(dpiCon(3), "Marco Tulio", "secreta");
        tabla.insertar(dpiCon(5), "Sofía Castillo", "secreta");
        tabla.insertar(dpiCon(16), "Diego Ramírez", "secreta");
        tabla.bloquear(dpiCon(11));

        const std::string dot = tabla.generarDot();
        c.verificar(contiene(dot, "N = 6, M = 11, α = 0.55"), "el título muestra N, M y el factor de carga");
        c.verificar(contiene(dot, "H" + std::to_string(tabla.casillaDe(dpiCon(0))) + " -> C" + dpiCon(0)) &&
                    contiene(dot, "C" + dpiCon(0) + " -> C" + dpiCon(11)) &&
                    contiene(dot, "C" + dpiCon(11) + " -> C" + dpiCon(22)),
                    "la casilla apunta al primer cliente y cada uno al siguiente");
        c.verificar(contiene(dot, "Alejandra Paz\\n(bloqueado)") && !contiene(dot, "Marco Tulio\\n(bloqueado)"),
                    "solo la cuenta bloqueada aparece como bloqueada");
        c.verificar(contiene(dot, "Jens \\\"Pablo\\\""), "escapamos las comillas de los nombres");
        c.verificar(!contiene(dot, "secreta") && !contiene(dot, "sisaleedd2026"), "el reporte no muestra contraseñas");

        try {
            c.verificar(true, "SVG generado en " + GeneradorGraphviz::generarSvg(dot, "tabla_hash"));
        } catch (const std::runtime_error &error) {
            const std::string rutaDot = GeneradorGraphviz::guardarDot(dot, "tabla_hash");
            std::cout << "  [AVISO] " << error.what() << "\n          Dejamos el DOT en " << rutaDot << "\n";
        }
    }
}

void probarTablaHash(Contador &contador) {
    std::cout << "\n===== Tabla Hash de clientes =====\n";
    probarInsercionYBusqueda(contador);
    probarColisionesYRehash(contador);
    probarMuchosClientes(contador);
    probarBloqueo(contador);
    probarCargaJson(contador);
    probarReporte(contador);
}

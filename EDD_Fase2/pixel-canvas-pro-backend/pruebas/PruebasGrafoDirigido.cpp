// Pruebas del grafo dirigido y de Dijkstra (subfase 2.4): rutas, nombres, carga desde TXT en varias
// codificaciones, camino mínimo, cobertura y reportes de Graphviz.

#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>

#include <json.hpp>

#include "Pruebas.h"
#include "estructuras/GrafoDirigido.h"
#include "graphviz/GeneradorGraphviz.h"

namespace {
    using json = nlohmann::json;

    bool contiene(const std::string &texto, const std::string &parte) {
        return texto.find(parte) != std::string::npos;
    }

    int contar(const std::string &texto, const std::string &parte) {
        int total = 0;
        for (std::size_t i = texto.find(parte); i != std::string::npos; i = texto.find(parte, i + 1)) ++total;
        return total;
    }

    // Mensaje del std::invalid_argument que lanza la acción, o una cadena vacía si no lanza.
    template <typename Accion>
    std::string motivoDe(Accion accion) {
        try {
            accion();
        } catch (const std::invalid_argument &error) {
            return error.what();
        }
        return "";
    }

    void ruta(GrafoDirigido &grafo, const std::string &origen, const std::string &destino, long long km) {
        grafo.insertarRuta(origen, destino, km * 1000);
    }

    // La red de la imagen del enunciado. La ruta Escuintla -> Guatemala no trae distancia ahí.
    void cargarRedDelEnunciado(GrafoDirigido &grafo) {
        ruta(grafo, "Guatemala", "Sololá", 125);
        ruta(grafo, "Sololá", "Petén", 300);
        ruta(grafo, "Guatemala", "Petén", 500);
        ruta(grafo, "Escuintla", "Petén", 420);
        ruta(grafo, "Escuintla", "Guatemala", 60);
    }

    // ------------------------------------------------------------------------------------------

    void probarDistancias(Contador &c) {
        std::cout << "\n-- Grafo: distancias en kilómetros --\n";
        c.verificar(leerKilometros("125") == 125000 && leerKilometros(" 12.5 ") == 12500 &&
                    leerKilometros("0.001") == 1 && leerKilometros("007.250") == 7250,
                    "leemos kilómetros enteros y con decimales");
        c.verificar(formatearKilometros(125000) == "125 km" && formatearKilometros(12500) == "12.5 km" &&
                    formatearKilometros(1050) == "1.05 km" && formatearKilometros(1) == "0.001 km",
                    "los mostramos sin ceros de más");

        const std::string cero = "La distancia debe ser mayor que cero";
        c.verificar(motivoDe([] { leerKilometros("0"); }) == cero && motivoDe([] { leerKilometros("0.000"); }) == cero &&
                    motivoDe([] { leerKilometros("-20"); }) == cero,
                    "rechazamos distancias de cero o negativas");
        bool rechazadas = true;
        for (const char *texto : {"abc", "-", ".5", "12.", "1.2.3", "20 km", "1e3", "--5", "nan"}) {
            rechazadas = rechazadas && motivoDe([texto] { leerKilometros(texto); }) ==
                                           std::string("La distancia \"") + texto + "\" no es un número";
        }
        c.verificar(rechazadas, "rechazamos lo que no es un número");
        c.verificar(motivoDe([] { leerKilometros("  "); }) == "Falta la distancia" &&
                    contiene(motivoDe([] { leerKilometros("1.2345"); }), "hasta 3 decimales"),
                    "rechazamos una distancia vacía o con más de 3 decimales");
        c.verificar(leerKilometros("100000") == GrafoDirigido::METROS_MAXIMOS &&
                    contiene(motivoDe([] { leerKilometros("100000.001"); }), "no puede pasar de 100000 km") &&
                    contiene(motivoDe([] { leerKilometros("99999999999999999999999999"); }), "no puede pasar de"),
                    "una distancia enorme se rechaza sin desbordarse");
    }

    void probarRutas(Contador &c) {
        std::cout << "\n-- Grafo: departamentos y rutas --\n";
        GrafoDirigido grafo;
        c.verificar(grafo.estaVacio() && grafo.buscarDepartamento("Petén") == nullptr &&
                    grafo.buscarRuta("Guatemala", "Petén") == nullptr,
                    "el grafo empieza vacío");

        c.verificar(grafo.insertarRuta("Guatemala", "Petén", 200000) && grafo.cantidadDepartamentos() == 2 &&
                    grafo.cantidadRutas() == 1 && grafo.buscarRuta("Guatemala", "Petén")->metros == 200000,
                    "una ruta nueva crea sus dos departamentos");
        c.verificar(grafo.buscarRuta("Petén", "Guatemala") == nullptr, "la ruta no crea la de regreso");

        const NodoDepartamento *peten = grafo.buscarDepartamento("Petén");
        c.verificar(grafo.buscarDepartamento("peten") == peten && grafo.buscarDepartamento("  PETÉN ") == peten &&
                    grafo.buscarDepartamento("PETEN") == peten,
                    "encontramos Petén sin importar mayúsculas, tildes ni espacios");
        c.verificar(!grafo.insertarRuta("GUATEMALA", "peten", 210500) && grafo.cantidadDepartamentos() == 2 &&
                    grafo.cantidadRutas() == 1 && grafo.buscarRuta("Guatemala", "Petén")->metros == 210500,
                    "repetir la ruta actualiza su distancia sin duplicarla");
        c.verificar(peten->nombre == "Petén", "conservamos el nombre como se escribió la primera vez");

        c.verificar(grafo.insertarRuta("Petén", "Guatemala", 190000) && grafo.cantidadRutas() == 2 &&
                    grafo.buscarRuta("Guatemala", "Petén")->metros == 210500,
                    "la ruta de regreso es independiente");
        grafo.insertarRuta("  Alta   Verapaz ", "Petén", 1000);
        c.verificar(grafo.buscarDepartamento("alta verapaz") != nullptr &&
                    grafo.buscarDepartamento("alta verapaz")->nombre == "Alta Verapaz" &&
                    grafo.buscarDepartamento("altaverapaz") == nullptr,
                    "limpiamos los espacios sobrantes, pero no unimos las palabras");
        grafo.insertarRuta("Peña", "Petén", 1000);
        c.verificar(grafo.buscarDepartamento("PEÑA") != nullptr && grafo.buscarDepartamento("Pena") == nullptr,
                    "la ñ no es una n con tilde");

        const int departamentos = grafo.cantidadDepartamentos();
        c.verificar(motivoDe([&] { grafo.insertarRuta(" ", "Izabal", 1000); }) == "Falta el departamento de origen" &&
                    motivoDe([&] { grafo.insertarRuta("Izabal", "", 1000); }) == "Falta el departamento de destino",
                    "rechazamos un nombre vacío");
        c.verificar(contiene(motivoDe([&] { grafo.insertarRuta("Izabal", "IZABAL", 1000); }), "son el mismo"),
                    "rechazamos una ruta de un departamento a sí mismo");
        c.verificar(!motivoDe([&] { grafo.insertarRuta("Izabal", "Zacapa", 0); }).empty() &&
                    !motivoDe([&] { grafo.insertarRuta("Izabal", "Zacapa", -5000); }).empty() &&
                    !motivoDe([&] { grafo.insertarRuta("Izabal", "Zacapa", GrafoDirigido::METROS_MAXIMOS + 1); }).empty(),
                    "rechazamos distancias de cero, negativas o fuera del límite");
        c.verificar(grafo.cantidadDepartamentos() == departamentos && grafo.buscarDepartamento("Izabal") == nullptr,
                    "los rechazos no dejan departamentos sueltos");

        std::string orden;
        grafo.recorrerDepartamentos([&](const NodoDepartamento &d) {
            orden += std::to_string(d.indice) + ":" + d.nombre + " ";
        });
        c.verificar(orden == "0:Guatemala 1:Petén 2:Alta Verapaz 3:Peña ",
                    "recorremos los departamentos en orden de registro");
    }

    void probarCargaTxt(Contador &c) {
        std::cout << "\n-- Grafo: carga desde TXT --\n";
        {
            GrafoDirigido grafo;
            const ResultadoCarga ejemplo = grafo.cargarRutasTxt("Guatemala, Petén, 200\nPetén, Sololá, 125");
            c.verificar(ejemplo.total == 2 && ejemplo.insertados == 2 && ejemplo.rechazados == 0 &&
                        grafo.buscarRuta("Guatemala", "Petén")->metros == 200000 &&
                        grafo.buscarRuta("Petén", "Sololá")->metros == 125000,
                        "cargamos el ejemplo del enunciado");
        }
        {
            GrafoDirigido grafo;
            const ResultadoCarga carga = grafo.cargarRutasTxt("Guatemala,Petén,200\r\n"
                                                              "\r\n"
                                                              "Petén, Sololá\r\n"
                                                              "Petén, Sololá, 1,250\r\n"
                                                              "Petén, Sololá, -125\r\n"
                                                              "Petén, Sololá, lejos\r\n"
                                                              ", Sololá, 10\r\n"
                                                              "Izabal, izabal, 10\r\n"
                                                              "  Sololá ,  Quiché , 80.5  \r\n"
                                                              "guatemala, PETEN, 480\r\n");
            c.verificar(carga.total == 9 && carga.insertados == 2 && carga.actualizados == 1 && carga.rechazados == 6,
                        "cargamos las líneas válidas aunque otras fallen e ignoramos las vacías");
            c.verificar(grafo.cantidadRutas() == 2 && grafo.buscarRuta("Guatemala", "Petén")->metros == 480000 &&
                        grafo.buscarRuta("Sololá", "Quiché")->metros == 80500 &&
                        grafo.buscarDepartamento("Izabal") == nullptr,
                        "la ruta repetida se actualiza y las rechazadas no crean nada");

            const json reporte = json::parse(carga.reporteJson);
            const json &rechazados = reporte["rechazados"];
            c.verificar(reporte["total"] == 9 && reporte["insertados"] == 2 && reporte["actualizados"] == 1 &&
                        reporte["cantidadRechazados"] == 6 && rechazados.size() == 6,
                        "el reporte trae los totales y un detalle por rechazo");
            c.verificar(rechazados[0]["linea"] == 3 && rechazados[0]["texto"] == "Petén, Sololá" &&
                        contiene(rechazados[0]["motivo"], "tres datos") && rechazados[1]["linea"] == 4 &&
                        contiene(rechazados[1]["motivo"], "tres datos"),
                        "indicamos el número de línea del archivo cuando sobran o faltan datos");
            c.verificar(contiene(rechazados[2]["motivo"], "mayor que cero") &&
                        contiene(rechazados[3]["motivo"], "\"lejos\" no es un número") &&
                        contiene(rechazados[4]["motivo"], "Falta el departamento de origen") &&
                        contiene(rechazados[5]["motivo"], "son el mismo"),
                        "explicamos los demás rechazos");
        }
        {
            // El mismo texto como lo guarda el Bloc de notas en UTF-8 con BOM y en ANSI.
            GrafoDirigido grafo;
            grafo.cargarRutasTxt("\xEF\xBB\xBFPetén, Sololá, 125");
            c.verificar(grafo.buscarDepartamento("Petén") != nullptr &&
                        grafo.buscarDepartamento("Petén")->nombre == "Petén",
                        "el BOM no se pega al primer nombre");
            const ResultadoCarga ansi = grafo.cargarRutasTxt("Pet\xE9n, Solol\xE1, 130\r\nQUICH\xC9, Pet\xE9n, x");
            c.verificar(ansi.actualizados == 1 && grafo.cantidadDepartamentos() == 2 &&
                        grafo.buscarRuta("Petén", "Sololá")->metros == 130000,
                        "un archivo ANSI conserva las tildes y reconoce los mismos departamentos");
            c.verificar(json::parse(ansi.reporteJson)["rechazados"][0]["texto"] == "QUICHÉ, Petén, x",
                        "el reporte de un archivo ANSI también sale con tildes");

            c.verificar(contiene(motivoDe([&] { grafo.cargarRutasTxt(std::string("\xFF\xFEG\0u\0", 6)); }), "UTF-16"),
                        "un archivo UTF-16 se rechaza con una explicación");
            c.verificar(contiene(motivoDe([&] { grafo.cargarRutasTxt(""); }), "vacío") &&
                        contiene(motivoDe([&] { grafo.cargarRutasTxt("\xEF\xBB\xBF \r\n\r\n"); }), "vacío") &&
                        grafo.cantidadRutas() == 1,
                        "un archivo sin rutas se rechaza sin cambiar el grafo");
        }
    }

    void probarDijkstra(Contador &c) {
        std::cout << "\n-- Dijkstra: ruta mínima y cobertura --\n";
        GrafoDirigido grafo;
        cargarRedDelEnunciado(grafo);

        const RutaMinima conEscala = grafo.calcularRutaMinima("guatemala", "PETEN");
        c.verificar(conEscala.existe() && conEscala.texto() == "Guatemala → Sololá → Petén" &&
                    conEscala.distanciaMetros() == 425000,
                    "elegimos la ruta con escala (425 km) y no la directa (500 km)");
        const ParadaRuta *parada = conEscala.primera();
        c.verificar(conEscala.cantidadParadas() == 3 && parada->metrosAcumulados == 0 &&
                    parada->siguiente->metrosAcumulados == 125000 &&
                    parada->siguiente->siguiente->metrosAcumulados == 425000,
                    "cada parada trae su distancia acumulada");
        c.verificar(grafo.calcularRutaMinima("Escuintla", "Petén").texto() == "Escuintla → Petén",
                    "elegimos la directa (420 km) si las escalas suman más (485 km)");

        const RutaMinima contraria = grafo.calcularRutaMinima("Petén", "Guatemala");
        c.verificar(!contraria.existe() && contraria.texto().empty() && contraria.distanciaMetros() == 0 &&
                    contraria.origen() == "Petén" && contraria.destino() == "Guatemala",
                    "un destino al que solo se llega en sentido contrario no tiene cobertura");
        ruta(grafo, "Izabal", "Zacapa", 90);
        c.verificar(!grafo.calcularRutaMinima("Guatemala", "Zacapa").existe(), "tampoco uno en una red separada");

        const RutaMinima misma = grafo.calcularRutaMinima("Petén", "peten");
        c.verificar(misma.existe() && misma.cantidadParadas() == 1 && misma.distanciaMetros() == 0,
                    "el mismo departamento está cubierto con 0 km");
        c.verificar(contiene(motivoDe([&] { grafo.calcularRutaMinima("Guatemala", " Jutiapa "); }),
                             "\"Jutiapa\" no está en la red vial") &&
                    contiene(motivoDe([&] { grafo.calcularRutaMinima("Narnia", "Petén"); }), "\"Narnia\""),
                    "avisamos cuál departamento no está en la red");

        ruta(grafo, "Guatemala", "Petén", 400);
        c.verificar(grafo.calcularRutaMinima("Guatemala", "Petén").texto() == "Guatemala → Petén",
                    "al actualizar una distancia cambia la ruta óptima");
        ruta(grafo, "Petén", "Guatemala", 10);
        c.verificar(grafo.calcularRutaMinima("Petén", "Sololá").distanciaMetros() == 135000 &&
                    !grafo.calcularRutaMinima("Petén", "Escuintla").existe(),
                    "los ciclos no lo dejan dando vueltas");

        c.verificar(conEscala.texto() == "Guatemala → Sololá → Petén" && conEscala.distanciaMetros() == 425000,
                    "una ruta ya calculada no cambia con la red");
        RutaMinima copia = conEscala;
        c.verificar(copia.texto() == conEscala.texto() && copia.primera() != conEscala.primera(),
                    "copiar una ruta duplica sus paradas");
        copia = misma;
        const RutaMinima movida = std::move(copia);
        c.verificar(movida.texto() == "Petén" && conEscala.cantidadParadas() == 3, "podemos reasignarla y moverla");
    }

    // Comparamos Dijkstra con Floyd-Warshall, otro algoritmo que da la misma respuesta de otra forma.
    void probarAlAzar(Contador &c) {
        std::cout << "\n-- Dijkstra: redes al azar --\n";
        constexpr int TOTAL = 22;
        constexpr int REDES = 100;
        constexpr long long LEJOS = 1000000000000LL;
        // Semilla fija: si algo falla, se repite igual en la siguiente ejecución.
        std::mt19937 azar(20261224);

        const int departamentosAntes = NodoDepartamento::instanciasVivas();
        const int rutasAntes = NodoRuta::instanciasVivas();
        const int paradasAntes = ParadaRuta::instanciasVivas();
        bool distancias = true;
        bool caminos = true;
        int cubiertos = 0;
        int sinCobertura = 0;

        for (int red = 0; red < REDES; ++red) {
            GrafoDirigido grafo;
            auto minimas = new long long[TOTAL][TOTAL];
            for (int i = 0; i < TOTAL; ++i) {
                for (int j = 0; j < TOTAL; ++j) minimas[i][j] = i == j ? 0 : LEJOS;
            }
            // De 10 a 70 rutas: desde redes casi desconectadas hasta redes con muchos caminos.
            const int rutas = 10 + static_cast<int>(azar() % 61);
            for (int k = 0; k < rutas; ++k) {
                const int i = static_cast<int>(azar() % TOTAL);
                const int j = static_cast<int>(azar() % TOTAL);
                if (i == j) continue;
                const long long metros = 1 + static_cast<long long>(azar() % 500000);
                grafo.insertarRuta("D" + std::to_string(i), "D" + std::to_string(j), metros);
                minimas[i][j] = metros;
            }
            for (int k = 0; k < TOTAL; ++k) {
                for (int i = 0; i < TOTAL; ++i) {
                    for (int j = 0; j < TOTAL; ++j) {
                        const long long porK = minimas[i][k] + minimas[k][j];
                        if (porK < minimas[i][j]) minimas[i][j] = porK;
                    }
                }
            }

            for (int i = 0; i < TOTAL; ++i) {
                for (int j = 0; j < TOTAL; ++j) {
                    const std::string origen = "D" + std::to_string(i);
                    const std::string destino = "D" + std::to_string(j);
                    if (grafo.buscarDepartamento(origen) == nullptr || grafo.buscarDepartamento(destino) == nullptr) {
                        continue;
                    }
                    const RutaMinima minima = grafo.calcularRutaMinima(origen, destino);
                    const bool alcanzable = minimas[i][j] < LEJOS;
                    ++(alcanzable ? cubiertos : sinCobertura);
                    distancias = distancias && minima.existe() == alcanzable;
                    if (!minima.existe()) continue;
                    distancias = distancias && minima.distanciaMetros() == minimas[i][j];

                    // El camino empieza y termina donde debe, y cada tramo es una ruta real.
                    const ParadaRuta *parada = minima.primera();
                    caminos = caminos && parada->departamento == origen && parada->metrosAcumulados == 0;
                    for (; parada->siguiente != nullptr; parada = parada->siguiente) {
                        const NodoRuta *tramo = grafo.buscarRuta(parada->departamento, parada->siguiente->departamento);
                        caminos = caminos && tramo != nullptr &&
                                  parada->metrosAcumulados + tramo->metros == parada->siguiente->metrosAcumulados;
                    }
                    caminos = caminos && parada->departamento == destino;
                }
            }
            delete[] minimas;
        }

        c.verificar(distancias && cubiertos > 1000 && sinCobertura > 1000,
                    "la distancia coincide con Floyd-Warshall en " + std::to_string(REDES) + " redes (" +
                        std::to_string(cubiertos) + " pares con ruta y " + std::to_string(sinCobertura) + " sin ruta)");
        c.verificar(caminos, "cada camino usa rutas que existen y suma la distancia total");
        c.verificar(NodoDepartamento::instanciasVivas() == departamentosAntes && NodoRuta::instanciasVivas() == rutasAntes &&
                    ParadaRuta::instanciasVivas() == paradasAntes,
                    "se liberan todos los departamentos, rutas y paradas");

        GrafoDirigido grafo;
        cargarRedDelEnunciado(grafo);
        c.verificar(NodoDepartamento::instanciasVivas() - departamentosAntes == 4 &&
                    NodoRuta::instanciasVivas() - rutasAntes == 5,
                    "hay un nodo vivo por departamento y por ruta");
        grafo.limpiar();
        c.verificar(grafo.estaVacio() && grafo.cantidadRutas() == 0 && NodoRuta::instanciasVivas() == rutasAntes,
                    "limpiar libera toda la red");
        ruta(grafo, "Guatemala", "Petén", 500);
        c.verificar(grafo.calcularRutaMinima("Guatemala", "Petén").existe(), "el grafo se puede usar de nuevo");
    }

    void generarSvg(Contador &c, const std::string &dot, const std::string &nombre) {
        try {
            c.verificar(true, "SVG generado en " + GeneradorGraphviz::generarSvg(dot, nombre));
        } catch (const std::runtime_error &error) {
            const std::string rutaDot = GeneradorGraphviz::guardarDot(dot, nombre);
            std::cout << "  [AVISO] " << error.what() << "\n          Dejamos el DOT en " << rutaDot << "\n";
        }
    }

    void probarReportes(Contador &c) {
        std::cout << "\n-- Grafo: reportes de Graphviz --\n";
        GrafoDirigido grafo;
        c.verificar(contiene(grafo.generarDot(), "No hay rutas cargadas"), "el reporte de una red vacía lo indica");
        cargarRedDelEnunciado(grafo);

        const std::string red = grafo.generarDot();
        c.verificar(contiene(red, "Departamentos: 4 | Rutas: 5") && contar(red, " -> ") == 5,
                    "la red muestra los totales y una flecha por ruta");
        c.verificar(contiene(red, "D0 [label=\"Guatemala\"]") && contiene(red, "D0 -> D1 [label=\"125 km\"]"),
                    "cada departamento lleva su nombre y cada flecha su distancia en km");

        const std::string resaltada = grafo.generarDotRuta(grafo.calcularRutaMinima("Guatemala", "Petén"));
        c.verificar(contiene(resaltada, "Guatemala → Sololá → Petén\\nDistancia total: 425 km"),
                    "el título de la ruta muestra el camino y la distancia total");
        c.verificar(contar(resaltada, " -> ") == 5 && contar(resaltada, "penwidth=3.5") == 2 &&
                    contiene(resaltada, "D0 -> D1 [label=\"125 km\", color=\"#D9480F\"") &&
                    contiene(resaltada, "D1 -> D2 [label=\"300 km\", color=\"#D9480F\""),
                    "resaltamos solo los tramos de la ruta y conservamos toda la red");

        const std::string sinRuta = grafo.generarDotRuta(grafo.calcularRutaMinima("Petén", "Escuintla"));
        c.verificar(contiene(sinRuta, "Fuera de cobertura: no hay ruta de Petén a Escuintla") &&
                    contar(sinRuta, "penwidth=3.5") == 0,
                    "sin cobertura el reporte lo avisa y no resalta ninguna flecha");

        GrafoDirigido raro;
        raro.insertarRuta("La \"Capital\"", "Petén\\", 1000);
        c.verificar(contiene(raro.generarDot(), "La \\\"Capital\\\"") && contiene(raro.generarDot(), "Petén\\\\\""),
                    "escapamos las comillas y las barras de los nombres");

        generarSvg(c, red, "grafo_red");
        generarSvg(c, resaltada, "grafo_ruta");
    }
}

void probarGrafoDirigido(Contador &contador) {
    std::cout << "\n===== Grafo dirigido y Dijkstra =====\n";
    probarDistancias(contador);
    probarRutas(contador);
    probarCargaTxt(contador);
    probarDijkstra(contador);
    probarAlAzar(contador);
    probarReportes(contador);
}

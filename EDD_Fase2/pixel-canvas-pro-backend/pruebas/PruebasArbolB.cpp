// Pruebas del Árbol B del Marketplace (subfase 2.3): divisiones, préstamos, fusiones, búsqueda
// individual y por rango, y reporte de Graphviz.

#include <initializer_list>
#include <iostream>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>

#include "Pruebas.h"
#include "estructuras/ArbolB.h"
#include "graphviz/GeneradorGraphviz.h"

namespace {
    // Obras para publicar. El árbol solo apunta a ellas, así que deben vivir más que él.
    class ObrasDePrueba {
    public:
        static constexpr int TOTAL = 400;

        ObrasDePrueba() {
            for (int id = 1; id <= TOTAL; ++id) obras[id - 1] = new Obra(id, "Obra " + std::to_string(id), 1);
        }
        ~ObrasDePrueba() {
            for (const Obra *obra : obras) delete obra;
        }
        ObrasDePrueba(const ObrasDePrueba &) = delete;
        ObrasDePrueba &operator=(const ObrasDePrueba &) = delete;

        const Obra &operator[](int id) const {
            return *obras[id - 1];
        }

    private:
        Obra *obras[TOTAL];
    };

    // Los nodos entre corchetes con sus precios en quetzales, y los hijos entre paréntesis:
    // [30]([10 20] [40 50])
    std::string forma(const NodoB *nodo) {
        if (nodo == nullptr) return "vacío";
        std::string texto = "[";
        for (int i = 0; i < nodo->cantidadClaves; ++i) {
            texto += (i > 0 ? " " : "") + std::to_string(nodo->claves[i].precioCentavos / 100);
        }
        texto += "]";
        if (nodo->esHoja()) return texto;
        texto += "(";
        for (int i = 0; i <= nodo->cantidadClaves; ++i) {
            texto += (i > 0 ? " " : "") + forma(nodo->hijos[i]);
        }
        return texto + ")";
    }

    // Publicamos cada precio (en quetzales) con una obra cuyo id es ese mismo número.
    void publicar(ArbolB &arbol, const ObrasDePrueba &obras, std::initializer_list<int> precios) {
        for (int precio : precios) arbol.insertar(obras[precio], precio * 100LL);
    }

    bool quitar(ArbolB &arbol, int precio) {
        return arbol.eliminar(precio * 100LL, precio);
    }

    using Clave = std::pair<long long, int>;

    bool dentro(const Publicacion &clave, const Clave *minimo, const Clave *maximo) {
        const Clave actual{clave.precioCentavos, clave.idObra};
        return (minimo == nullptr || *minimo < actual) && (maximo == nullptr || actual < *maximo);
    }

    // Revisamos todas las reglas del Árbol B en un subárbol: cantidad de claves, orden dentro del
    // nodo y respecto a sus ancestros, un hijo más que claves, espacios sobrantes limpios y hojas al
    // mismo nivel. Devolvemos su altura, o -1 si alguna regla no se cumple.
    int alturaSiEsValido(const NodoB *nodo, bool esRaiz, const Clave *minimo, const Clave *maximo) {
        const int total = nodo->cantidadClaves;
        if (total > NodoB::MAXIMO_CLAVES || total < (esRaiz ? 1 : NodoB::MINIMO_CLAVES)) return -1;
        for (int i = 0; i < total; ++i) {
            const Publicacion &clave = nodo->claves[i];
            if (!dentro(clave, minimo, maximo) || clave.obra == nullptr || clave.obra->id != clave.idObra) return -1;
            if (i > 0) {
                const Clave anterior{nodo->claves[i - 1].precioCentavos, nodo->claves[i - 1].idObra};
                if (!dentro(clave, &anterior, nullptr)) return -1;
            }
        }
        for (int i = nodo->esHoja() ? 0 : total + 1; i <= NodoB::ORDEN; ++i) {
            if (nodo->hijos[i] != nullptr) return -1;
        }
        if (nodo->esHoja()) return 1;

        int alturaHijos = 0;
        for (int i = 0; i <= total; ++i) {
            if (nodo->hijos[i] == nullptr) return -1;
            Clave izquierda;
            Clave derecha;
            if (i > 0) izquierda = {nodo->claves[i - 1].precioCentavos, nodo->claves[i - 1].idObra};
            if (i < total) derecha = {nodo->claves[i].precioCentavos, nodo->claves[i].idObra};
            const int altura = alturaSiEsValido(nodo->hijos[i], false, i > 0 ? &izquierda : minimo,
                                                i < total ? &derecha : maximo);
            if (altura < 0 || (i > 0 && altura != alturaHijos)) return -1;
            alturaHijos = altura;
        }
        return alturaHijos + 1;
    }

    bool esValido(const ArbolB &arbol) {
        if (arbol.raiz() == nullptr) return arbol.cantidad() == 0 && arbol.altura() == 0;
        return alturaSiEsValido(arbol.raiz(), true, nullptr, nullptr) == arbol.altura();
    }

    // Ids de las obras del rango, en el orden en que las entrega el árbol.
    std::string idsEnRango(const ArbolB &arbol, long long minimo, long long maximo) {
        std::string texto;
        arbol.buscarPorRango(minimo, maximo, [&](const Publicacion &p) {
            texto += (texto.empty() ? "" : " ") + std::to_string(p.idObra);
        });
        return texto;
    }

    bool lanzaInvalido(ArbolB &arbol, const Obra &obra, long long precioCentavos) {
        try {
            arbol.insertar(obra, precioCentavos);
        } catch (const std::invalid_argument &) {
            return true;
        }
        return false;
    }

    bool contiene(const std::string &texto, const std::string &parte) {
        return texto.find(parte) != std::string::npos;
    }

    // ------------------------------------------------------------------------------------------

    void probarPrecios(Contador &c) {
        std::cout << "\n-- Árbol B: precios en quetzales --\n";
        c.verificar(formatearQuetzales(2500) == "Q25.00" && formatearQuetzales(2505) == "Q25.05" &&
                    formatearQuetzales(5) == "Q0.05" && formatearQuetzales(50) == "Q0.50",
                    "mostramos siempre dos decimales");
        c.verificar(formatearQuetzales(99999) == "Q999.99" && formatearQuetzales(125050) == "Q1,250.50" &&
                    formatearQuetzales(123456789) == "Q1,234,567.89",
                    "separamos los miles con comas");
        c.verificar(leerQuetzales("25") == 2500 && leerQuetzales(" 25.5 ") == 2550 && leerQuetzales("19.99") == 1999 &&
                    leerQuetzales("0") == 0 && leerQuetzales("100000000") == PRECIO_MAXIMO_CENTAVOS,
                    "leemos precios en quetzales sin perder centavos");
        bool todosRechazados = true;
        for (const char *texto : {"", " ", "-", "-5", "5.", ".5", "1.2.3", "1.999", "1,250", "Q5", "1e3",
                                  "100000000.01", "99999999999999999999999"}) {
            try {
                leerQuetzales(texto);
                todosRechazados = false;
            } catch (const std::invalid_argument &) {
            }
        }
        c.verificar(todosRechazados, "rechazamos precios mal escritos, negativos o demasiado grandes");
    }

    void probarInsercion(Contador &c, const ObrasDePrueba &obras) {
        std::cout << "\n-- Árbol B: inserción y división --\n";
        ArbolB arbol;
        c.verificar(arbol.estaVacio() && arbol.altura() == 0 && arbol.cantidadNodos() == 0 &&
                    arbol.buscar(1000, 1) == nullptr,
                    "el árbol empieza vacío");

        publicar(arbol, obras, {40, 10, 30, 20});
        c.verificar(forma(arbol.raiz()) == "[10 20 30 40]", "cuatro claves caben ordenadas en la raíz");
        publicar(arbol, obras, {50});
        c.verificar(forma(arbol.raiz()) == "[30]([10 20] [40 50])" && arbol.conteo().divisiones == 1,
                    "la quinta divide la raíz y sube la del medio");

        publicar(arbol, obras, {60, 70, 80});
        c.verificar(forma(arbol.raiz()) == "[30 60]([10 20] [40 50] [70 80])", "al dividir una hoja su clave media sube al padre");
        publicar(arbol, obras, {90, 100, 110, 120, 130, 140});
        c.verificar(forma(arbol.raiz()) == "[30 60 90 120]([10 20] [40 50] [70 80] [100 110] [130 140])" &&
                    arbol.altura() == 2,
                    "la raíz llega a 4 claves y 5 hijos");
        publicar(arbol, obras, {150, 160, 170});
        c.verificar(forma(arbol.raiz()) ==
                        "[90]([30 60]([10 20] [40 50] [70 80]) [120 150]([100 110] [130 140] [160 170]))" &&
                    arbol.altura() == 3 && arbol.cantidadNodos() == 9 && arbol.cantidad() == 17,
                    "una división que llega hasta la raíz agrega un nivel");
        c.verificar(esValido(arbol), "el árbol cumple todas las reglas del orden 5");

        c.verificar(lanzaInvalido(arbol, obras[1], 0) && lanzaInvalido(arbol, obras[1], -500),
                    "rechazamos un precio de cero o negativo");
        c.verificar(lanzaInvalido(arbol, obras[90], 9000) &&
                    arbol.motivoRechazo(obras[90], 9000) == "La obra ART-090 ya está publicada en Q90.00",
                    "rechazamos publicar dos veces la misma obra al mismo precio");
        c.verificar(arbol.cantidad() == 17 && esValido(arbol), "los rechazos no cambian el árbol");
    }

    void probarBusqueda(Contador &c, const ObrasDePrueba &obras) {
        std::cout << "\n-- Árbol B: búsqueda individual y por rango --\n";
        ArbolB arbol;
        c.verificar(arbol.buscarPorRango(0, ArbolB::SIN_PRECIO_MAXIMO, [](const Publicacion &) {}) == 0,
                    "buscar en un árbol vacío no revisa ningún nodo");

        // Diez obras a Q25.00, insertadas en desorden, entre otras más baratas y más caras.
        for (int id : {7, 3, 10, 1, 5, 9, 2, 8, 4, 6}) arbol.insertar(obras[id], 2500);
        for (int id = 11; id <= 15; ++id) arbol.insertar(obras[id], 2499);
        for (int id = 16; id <= 20; ++id) arbol.insertar(obras[id], 2501);

        const Publicacion *encontrada = arbol.buscar(2500, 8);
        c.verificar(encontrada != nullptr && encontrada->obra == &obras[8] && encontrada->precioCentavos == 2500,
                    "encontramos una obra entre varias del mismo precio");
        c.verificar(arbol.buscar(2500, 11) == nullptr && arbol.buscar(2499, 8) == nullptr,
                    "no la confundimos con otra del mismo precio ni con otro precio");
        c.verificar(idsEnRango(arbol, 2500, 2500) == "1 2 3 4 5 6 7 8 9 10",
                    "un rango de un solo precio trae a las diez, ordenadas por id");
        c.verificar(idsEnRango(arbol, 2499, 2500) == "11 12 13 14 15 1 2 3 4 5 6 7 8 9 10",
                    "el mínimo y el máximo están incluidos y un centavo cuenta");
        c.verificar(idsEnRango(arbol, 2501, ArbolB::SIN_PRECIO_MAXIMO) == "16 17 18 19 20", "podemos buscar sin precio máximo");
        c.verificar(idsEnRango(arbol, 1, 2498).empty() && idsEnRango(arbol, 2502, 9000).empty(),
                    "un rango sin obras no devuelve nada");

        bool lanzo = false;
        try {
            arbol.buscarPorRango(200, 100, [](const Publicacion &) {});
        } catch (const std::invalid_argument &) {
            lanzo = true;
        }
        c.verificar(lanzo, "rechazamos un mínimo mayor que el máximo");

        ArbolB grande;
        for (int id = 1; id <= ObrasDePrueba::TOTAL; ++id) grande.insertar(obras[id], id * 100LL);
        int visitadas = 0;
        const int revisados = grande.buscarPorRango(20000, 20400, [&](const Publicacion &) { ++visitadas; });
        c.verificar(visitadas == 5 && revisados <= 2 * grande.altura() + 2,
                    "para 5 de 400 obras revisamos " + std::to_string(revisados) + " de " +
                        std::to_string(grande.cantidadNodos()) + " nodos");
    }

    void probarEliminacion(Contador &c, const ObrasDePrueba &obras) {
        std::cout << "\n-- Árbol B: préstamo, fusión y eliminación --\n";
        {
            ArbolB arbol;
            c.verificar(!quitar(arbol, 10), "eliminar en un árbol vacío devuelve false");
            publicar(arbol, obras, {10, 20, 30, 40, 50, 25});
            c.verificar(quitar(arbol, 40) && forma(arbol.raiz()) == "[25]([10 20] [30 50])" &&
                        arbol.conteo().prestamos == 1,
                        "el hermano izquierdo presta su clave mayor a través del padre");
            publicar(arbol, obras, {60});
            c.verificar(quitar(arbol, 10) && forma(arbol.raiz()) == "[30]([20 25] [50 60])" &&
                        arbol.conteo().prestamos == 2,
                        "el hermano derecho presta su clave menor a través del padre");
            c.verificar(quitar(arbol, 60) && forma(arbol.raiz()) == "[20 25 30 50]" && arbol.conteo().fusiones == 1 &&
                        arbol.altura() == 1,
                        "si ningún hermano puede prestar, se fusionan y el árbol pierde un nivel");
            c.verificar(!quitar(arbol, 60) && !arbol.eliminar(2000, 25) && arbol.cantidad() == 4,
                        "eliminar una publicación que no existe devuelve false y no cambia nada");
            for (int precio : {30, 20, 50, 25}) quitar(arbol, precio);
            c.verificar(arbol.estaVacio() && arbol.cantidad() == 0, "al quitar la última el árbol queda vacío");
            publicar(arbol, obras, {10});
            c.verificar(forma(arbol.raiz()) == "[10]", "el árbol se puede usar de nuevo después de vaciarlo");
        }
        {
            ArbolB arbol;
            for (int precio = 10; precio <= 170; precio += 10) publicar(arbol, obras, {precio});
            c.verificar(quitar(arbol, 90) && esValido(arbol) && arbol.altura() == 2 &&
                        forma(arbol.raiz()) == "[30 80 120 150]([10 20] [40 50 60 70] [100 110] [130 140] [160 170])",
                        "quitar la raíz sube a su predecesora y la fusión llega hasta arriba");
        }
        {
            // El nodo interno derecho tiene 3 claves y le presta una al izquierdo, junto con un hijo.
            ArbolB arbol;
            for (int precio = 10; precio <= 200; precio += 10) publicar(arbol, obras, {precio});
            c.verificar(forma(arbol.raiz()) == "[90]([30 60]([10 20] [40 50] [70 80]) "
                                               "[120 150 180]([100 110] [130 140] [160 170] [190 200]))",
                        "preparamos un nodo interno con una clave de sobra a la derecha");
            c.verificar(quitar(arbol, 10) && esValido(arbol) &&
                        forma(arbol.raiz()) == "[120]([60 90]([20 30 40 50] [70 80] [100 110]) "
                                               "[150 180]([130 140] [160 170] [190 200]))",
                        "un nodo interno presta una clave y también su primer hijo");
        }
        {
            // El mismo caso en espejo: insertamos de mayor a menor.
            ArbolB arbol;
            for (int precio = 200; precio >= 10; precio -= 10) publicar(arbol, obras, {precio});
            c.verificar(quitar(arbol, 200) && esValido(arbol) &&
                        forma(arbol.raiz()) == "[90]([30 60]([10 20] [40 50] [70 80]) "
                                               "[120 150]([100 110] [130 140] [160 170 180 190]))",
                        "en el otro sentido presta su último hijo");
        }
    }

    // Miles de operaciones al azar comparadas con un std::set, que nos sirve de respuesta correcta.
    void probarAlAzar(Contador &c, const ObrasDePrueba &obras) {
        std::cout << "\n-- Árbol B: operaciones al azar --\n";
        const int nodosAntes = NodoB::instanciasVivas();
        // Semilla fija: si algo falla, se repite igual en la siguiente ejecución.
        std::mt19937 azar(20261224);
        auto numero = [&azar](int minimo, int maximo) {
            return minimo + static_cast<int>(azar() % static_cast<unsigned>(maximo - minimo + 1));
        };

        ArbolB arbol;
        std::set<Clave> esperado;
        // Precio de cada obra publicada; 0 si no está en venta.
        long long precios[ObrasDePrueba::TOTAL + 1] = {};
        bool valido = true;
        bool resultados = true;
        bool rangos = true;
        int alturaMaxima = 0;

        const int operaciones = 6000;
        for (int i = 0; i < operaciones; ++i) {
            // Por tramos publicamos más de lo que quitamos y luego al revés, para crecer y encoger.
            const bool creciendo = (i / 1000) % 2 == 0;
            const bool publicarAhora = numero(1, 100) <= (creciendo ? 75 : 25);
            const int id = numero(1, ObrasDePrueba::TOTAL);
            if (publicarAhora && precios[id] == 0) {
                // Solo 60 precios distintos para 400 obras: hay muchos empates.
                precios[id] = numero(1, 60) * 125LL;
                arbol.insertar(obras[id], precios[id]);
                esperado.insert({precios[id], id});
            } else if (!publicarAhora) {
                const long long precio = precios[id] == 0 ? 125 : precios[id];
                resultados = resultados && arbol.eliminar(precio, id) == (esperado.erase({precio, id}) == 1);
                precios[id] = 0;
            }
            valido = valido && esValido(arbol) && arbol.cantidad() == static_cast<int>(esperado.size());
            if (arbol.altura() > alturaMaxima) alturaMaxima = arbol.altura();

            if (i % 20 == 0) {
                const long long minimo = numero(0, 61) * 125LL;
                const long long maximo = minimo + numero(0, 20) * 125LL;
                auto siguiente = esperado.lower_bound({minimo, 0});
                arbol.buscarPorRango(minimo, maximo, [&](const Publicacion &p) {
                    rangos = rangos && siguiente != esperado.end() && *siguiente == Clave{p.precioCentavos, p.idObra};
                    if (siguiente != esperado.end()) ++siguiente;
                });
                rangos = rangos && (siguiente == esperado.end() || siguiente->first > maximo);
            }
        }

        const ConteoArbolB conteo = arbol.conteo();
        c.verificar(valido, "el árbol cumple todas las reglas después de cada una de las " +
                                std::to_string(operaciones) + " operaciones");
        c.verificar(resultados, "cada eliminación responde si la obra estaba publicada");
        c.verificar(rangos, "300 búsquedas por rango traen justo las obras esperadas y en orden");
        c.verificar(alturaMaxima >= 4 && conteo.divisiones > 100 && conteo.prestamos > 100 && conteo.fusiones > 100,
                    "pasamos por todos los casos (altura " + std::to_string(alturaMaxima) + ", " +
                        std::to_string(conteo.divisiones) + " divisiones, " + std::to_string(conteo.prestamos) +
                        " préstamos y " + std::to_string(conteo.fusiones) + " fusiones)");

        bool todas = true;
        auto siguiente = esperado.begin();
        arbol.recorrer([&](const Publicacion &p) {
            todas = todas && siguiente != esperado.end() && *siguiente == Clave{p.precioCentavos, p.idObra} &&
                    arbol.buscar(p.precioCentavos, p.idObra) == &p;
            if (siguiente != esperado.end()) ++siguiente;
        });
        c.verificar(todas && siguiente == esperado.end() && !esperado.empty(),
                    "el recorrido completo coincide y cada obra se encuentra por su clave");
        c.verificar(NodoB::instanciasVivas() - nodosAntes == arbol.cantidadNodos(), "las fusiones liberaron sus nodos");

        arbol.limpiar();
        c.verificar(arbol.estaVacio() && arbol.conteo().divisiones == 0 && NodoB::instanciasVivas() == nodosAntes,
                    "limpiar libera todos los nodos y reinicia los contadores");
    }

    void probarReporte(Contador &c) {
        std::cout << "\n-- Árbol B: reporte de Graphviz --\n";
        const Obra obras[] = {
            {10, "Dinosaur Pixel Art", 1}, {50, "Concept Art - Spaceship", 1}, {75, "Avatar - Fan Art", 2},
            {100, "Retro Cityscape", 2},   {110, "Mindbending Fractals", 1},   {120, "Abstract Flow", 3},
            {150, "Pixel Art <Underwater> & \"Co\"", 3}, {200, "Circuit Dreams", 2}, {250, "Steampunk Clock", 1},
            {300, "Cyberpunk Alley", 3},   {350, "Epic Battlefield", 2},       {400, "Bosque de Hadas", 1},
        };
        const long long precios[] = {1500, 1800, 2250, 2500, 3200, 2000, 2300, 3000, 2500, 2800, 2600, 125050};

        ArbolB arbol;
        c.verificar(contiene(arbol.generarDot(), "No hay obras en venta"), "el reporte de un árbol vacío lo indica");
        for (int i = 0; i < 12; ++i) arbol.insertar(obras[i], precios[i]);

        const std::string dot = arbol.generarDot();
        c.verificar(contiene(dot, "Orden: 5 | Obras en venta: 12 | Nodos: " + std::to_string(arbol.cantidadNodos()) +
                                      " | Altura: 2"),
                    "el título muestra el orden, las obras, los nodos y la altura");
        c.verificar(contiene(dot, "ART-100</B><BR/>Obra: 'Retro Cityscape'<BR/>Precio: Q25.00") &&
                    contiene(dot, "Precio: Q1,250.50") && !contiene(dot, "USD") && !contiene(dot, "$"),
                    "cada clave muestra el id, la obra y el precio en quetzales");
        c.verificar(contiene(dot, "PORT=\"p0\"") && contiene(dot, "PORT=\"p4\"") && !contiene(dot, "PORT=\"p5\""),
                    "debajo van los punteros P0 a P4");
        int aristas = 0;
        for (std::size_t i = dot.find(" -> "); i != std::string::npos; i = dot.find(" -> ", i + 1)) ++aristas;
        c.verificar(aristas == arbol.cantidadNodos() - 1, "hay una arista por cada nodo que no es la raíz");
        c.verificar(contiene(dot, "Pixel Art &lt;Underwater&gt; &amp; &quot;Co&quot;"), "escapamos los símbolos de los nombres");

        try {
            c.verificar(true, "SVG generado en " + GeneradorGraphviz::generarSvg(dot, "arbol_b"));
        } catch (const std::runtime_error &error) {
            const std::string rutaDot = GeneradorGraphviz::guardarDot(dot, "arbol_b");
            std::cout << "  [AVISO] " << error.what() << "\n          Dejamos el DOT en " << rutaDot << "\n";
        }
    }
}

void probarArbolB(Contador &contador) {
    std::cout << "\n===== Árbol B del Marketplace =====\n";
    const ObrasDePrueba obras;
    probarPrecios(contador);
    probarInsercion(contador, obras);
    probarBusqueda(contador, obras);
    probarEliminacion(contador, obras);
    probarAlAzar(contador, obras);
    probarReporte(contador);
}

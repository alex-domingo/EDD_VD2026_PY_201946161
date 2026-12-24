// Pruebas de la situación comercial de una obra y de los eventos de la bitácora AVL (Fase 2.5).
// Aquí usamos las estructuras directamente; las reglas de publicar y comprar llegan en la 2.6.

#include <iostream>
#include <stdexcept>
#include <string>

#include <json.hpp>

#include "Pruebas.h"
#include "estructuras/ArbolAVL.h"
#include "estructuras/ListaDeListas.h"
#include "graphviz/GeneradorGraphviz.h"
#include "modelos/Usuario.h"

namespace {
    // Devolvemos el mensaje del error que lanza la función (vacío si no lanza ese tipo de error).
    template <typename Excepcion, typename Funcion>
    std::string mensajeDe(Funcion funcion) {
        try {
            funcion();
        } catch (const Excepcion &error) {
            return error.what();
        }
        return "";
    }

    bool contiene(const std::string &texto, const std::string &parte) {
        return texto.find(parte) != std::string::npos;
    }

    // Creamos una obra y la llevamos hasta Aceptado o Rechazado, como lo hace el sistema.
    Obra &obraEvaluada(ListaDeListas &lista, int idArtista, const std::string &nombre, EstadoObra resultado) {
        Obra *obra = lista.agregarObra(idArtista, nombre);
        lista.cambiarEstado(obra->id, EstadoObra::EnRevision);
        lista.cambiarEstado(obra->id, resultado);
        return *obra;
    }

    // Resumimos la forma del árbol: id, altura y FE de cada nodo en preorden.
    std::string formaDe(const ArbolAVL &arbol) {
        std::string forma;
        arbol.preorden([&](const NodoAVL &nodo) {
            forma += std::to_string(nodo.idObra) + ":" + std::to_string(nodo.altura) + ":" +
                     std::to_string(nodo.factorEquilibrio()) + " ";
        });
        return forma;
    }

    int contarEventos(const NodoAVL &nodo) {
        int total = 0;
        for (const NodoEvento *evento = nodo.primerEvento; evento != nullptr; evento = evento->siguiente) ++total;
        return total;
    }

    // ------------------------------------------------------------------------------------------

    void probarCambiosDeSituacion(Contador &c) {
        std::cout << "\n-- Situación comercial de la obra --\n";
        ListaDeListas lista;
        lista.agregarArtista(1, "Jens");

        Obra &obra = obraEvaluada(lista, 1, "Volcán", EstadoObra::Aceptado);
        c.verificar(obra.situacion == SituacionComercial::SinPublicar && obra.precioCentavos == 0 &&
                    obra.departamentoOrigen.empty(),
                    "una obra nueva está sin publicar, sin precio y sin departamento");

        c.verificar(!mensajeDe<std::invalid_argument>([&] { obra.publicar(0, "Petén"); }).empty() &&
                    !mensajeDe<std::invalid_argument>([&] { obra.publicar(-100, "Petén"); }).empty(),
                    "rechazamos un precio de cero o negativo");
        c.verificar(!mensajeDe<std::invalid_argument>([&] { obra.publicar(2500, "  "); }).empty(),
                    "rechazamos un departamento vacío");
        c.verificar(!mensajeDe<std::logic_error>([&] { obra.marcarVendida(); }).empty() &&
                    !mensajeDe<std::logic_error>([&] { obra.marcarRetirada(); }).empty(),
                    "una obra sin publicar no se vende ni se retira");
        c.verificar(obra.situacion == SituacionComercial::SinPublicar && obra.precioCentavos == 0,
                    "los intentos rechazados no cambian la obra");

        obra.publicar(2500, "Petén");
        c.verificar(obra.situacion == SituacionComercial::EnVenta && obra.precioCentavos == 2500 &&
                    obra.departamentoOrigen == "Petén",
                    "publicar guarda el precio en centavos y el departamento de origen");
        c.verificar(!mensajeDe<std::logic_error>([&] { obra.publicar(9900, "Sololá"); }).empty() &&
                    obra.precioCentavos == 2500 && obra.departamentoOrigen == "Petén",
                    "no publicamos dos veces, y el segundo intento no cambia el precio");

        obra.marcarVendida();
        c.verificar(obra.situacion == SituacionComercial::Vendida && obra.estado == EstadoObra::Aceptado,
                    "una obra vendida sigue Aceptada");
        c.verificar(obra.precioCentavos == 2500 && obra.departamentoOrigen == "Petén",
                    "la obra vendida conserva su precio y su departamento");
        c.verificar(!mensajeDe<std::logic_error>([&] { obra.marcarVendida(); }).empty() &&
                    !mensajeDe<std::logic_error>([&] { obra.marcarRetirada(); }).empty() &&
                    !mensajeDe<std::logic_error>([&] { obra.publicar(100, "Petén"); }).empty(),
                    "una obra vendida no se vende otra vez, ni se retira, ni se publica");

        Obra &retirada = obraEvaluada(lista, 1, "Lago", EstadoObra::Aceptado);
        retirada.publicar(1000, "Sololá");
        retirada.marcarRetirada();
        const std::string mensaje = mensajeDe<std::logic_error>([&] { retirada.publicar(1000, "Sololá"); });
        c.verificar(retirada.situacion == SituacionComercial::Retirada && contiene(mensaje, "ART-002") &&
                    contiene(mensaje, "Retirada"),
                    "una obra retirada no se vuelve a publicar, y el mensaje dice por qué");

        Obra &rechazada = obraEvaluada(lista, 1, "Boceto", EstadoObra::Rechazado);
        Obra *borrador = lista.agregarObra(1, "Sin terminar");
        c.verificar(!mensajeDe<std::logic_error>([&] { rechazada.publicar(1000, "Petén"); }).empty() &&
                    !mensajeDe<std::logic_error>([&] { borrador->publicar(1000, "Petén"); }).empty(),
                    "solo se publican obras aceptadas");

        c.verificar(situacionATexto(SituacionComercial::SinPublicar) == "Sin publicar" &&
                    situacionATexto(SituacionComercial::EnVenta) == "En venta" &&
                    situacionAClave(SituacionComercial::SinPublicar) == "SIN_PUBLICAR" &&
                    situacionAClave(SituacionComercial::EnVenta) == "EN_VENTA" &&
                    situacionAClave(SituacionComercial::Vendida) == "VENDIDA" &&
                    situacionAClave(SituacionComercial::Retirada) == "RETIRADA",
                    "cada situación tiene su texto y su clave para el JSON");
    }

    void probarEventos(Contador &c) {
        std::cout << "\n-- Eventos de la bitácora --\n";
        ArbolAVL arbol;
        for (int id = 1; id <= 6; ++id) {
            arbol.insertar(id, "Obra " + std::to_string(id), id == 3 ? EstadoObra::Rechazado : EstadoObra::Aceptado, 1);
        }
        const NodoAVL *primera = arbol.buscar(1);
        c.verificar(contarEventos(*primera) == 1 && primera->ultimoEvento->tipo == TipoEvento::Aprobada &&
                    arbol.buscar(3)->ultimoEvento->tipo == TipoEvento::Rechazada,
                    "al evaluar una obra su primer evento es Aprobada o Rechazada");

        const std::string formaAntes = formaDe(arbol);
        const int rotacionesAntes = arbol.rotaciones().total();
        const NodoAVL *vendida = arbol.registrarVenta(1, "Jens", "Alejandra");
        c.verificar(vendida == primera && vendida->ultimoEvento->texto == "vendida de Jens a Alejandra",
                    "la venta agrega \"vendida de Jens a Alejandra\" al nodo que ya existía");
        c.verificar(contarEventos(*vendida) == 2 && vendida->primerEvento->tipo == TipoEvento::Aprobada &&
                    vendida->estado == EstadoObra::Aceptado,
                    "el nodo conserva la aprobación en su historial y sigue Aceptado");
        const NodoAVL *eliminada = arbol.registrarRetiro(5);
        c.verificar(eliminada->idObra == 5 && eliminada->ultimoEvento->texto == "El admin ha eliminado la obra",
                    "el retiro agrega \"El admin ha eliminado la obra\"");
        c.verificar(formaDe(arbol) == formaAntes && arbol.rotaciones().total() == rotacionesAntes &&
                    arbol.cantidad() == 6,
                    "la venta y el retiro no cambian nodos, alturas, FE ni rotaciones");

        c.verificar(contiene(mensajeDe<std::invalid_argument>([&] { arbol.registrarVenta(1, "Jens", "Pablo"); }),
                             "ya se vendió") &&
                    contiene(mensajeDe<std::invalid_argument>([&] { arbol.registrarRetiro(1); }), "ya se vendió"),
                    "una obra vendida no recibe otra venta ni un retiro");
        c.verificar(!mensajeDe<std::invalid_argument>([&] { arbol.registrarVenta(5, "Jens", "Pablo"); }).empty(),
                    "una obra eliminada por el administrador no se vende");
        c.verificar(contiene(mensajeDe<std::invalid_argument>([&] { arbol.registrarVenta(3, "Jens", "Pablo"); }),
                             "rechazada"),
                    "una obra rechazada no se vende");
        c.verificar(contiene(mensajeDe<std::invalid_argument>([&] { arbol.registrarRetiro(99); }), "ART-099"),
                    "una obra que no está en la bitácora no recibe eventos");
        c.verificar(!mensajeDe<std::invalid_argument>([&] { arbol.registrarVenta(2, " ", "Pablo"); }).empty() &&
                    !mensajeDe<std::invalid_argument>([&] { arbol.registrarVenta(2, "Jens", ""); }).empty(),
                    "una venta sin artista o sin comprador se rechaza");
        c.verificar(contarEventos(*arbol.buscar(1)) == 2 && contarEventos(*arbol.buscar(2)) == 1 &&
                    contarEventos(*arbol.buscar(3)) == 1 && contarEventos(*arbol.buscar(5)) == 2,
                    "los eventos rechazados no se agregan");
        c.verificar(arbol.contarPorUltimoEvento(TipoEvento::Aprobada) == 3 &&
                    arbol.contarPorUltimoEvento(TipoEvento::Rechazada) == 1 &&
                    arbol.contarPorUltimoEvento(TipoEvento::Vendida) == 1 &&
                    arbol.contarPorUltimoEvento(TipoEvento::Eliminada) == 1 &&
                    arbol.contarPorEstado(EstadoObra::Aceptado) == 5,
                    "contamos por último evento sin dejar de contar las vendidas como aceptadas");

        // Una inserción posterior rota nodos completos: los eventos viajan con su nodo.
        for (int id = 7; id <= 15; ++id) {
            arbol.insertar(id, "Obra " + std::to_string(id), EstadoObra::Aceptado, 1);
        }
        c.verificar(arbol.rotaciones().total() > rotacionesAntes &&
                    arbol.buscar(1)->ultimoEvento->tipo == TipoEvento::Vendida &&
                    arbol.buscar(5)->ultimoEvento->tipo == TipoEvento::Eliminada,
                    "los eventos siguen en su obra después de nuevas rotaciones");

        const nlohmann::json obras = nlohmann::json::parse(arbol.recorridoJson(Recorrido::Inorden));
        c.verificar(obras[0]["eventos"].size() == 2 && obras[0]["eventos"][0]["tipo"] == "APROBADA" &&
                    obras[0]["eventos"][1]["tipo"] == "VENDIDA" &&
                    obras[0]["eventos"][1]["texto"] == "vendida de Jens a Alejandra" &&
                    obras[2]["eventos"][0]["tipo"] == "RECHAZADA" && obras[4]["eventos"][1]["tipo"] == "ELIMINADA",
                    "el JSON trae los eventos de cada obra, del más antiguo al más reciente");
    }

    void probarSemaforoYMemoria(Contador &c) {
        std::cout << "\n-- Venta, semáforo e historial --\n";
        const int nodosAntes = NodoAVL::instanciasVivas();
        const int eventosAntes = NodoEvento::instanciasVivas();
        {
            ListaDeListas lista;
            ArbolAVL bitacora;
            const Usuario jens(1, "Jens", "jens@pixelcanvas.com", "jens123", Rol::Artista,
                               lista.agregarArtista(1, "Jens"));
            // Con 3 aprobadas el semáforo está justo en el límite entre amarillo y azul.
            for (int i = 1; i <= 3; ++i) {
                Obra &obra = obraEvaluada(lista, 1, "Obra " + std::to_string(i), EstadoObra::Aceptado);
                bitacora.registrarEvaluacion(obra);
                obra.publicar(1000 * i, "Guatemala");
            }
            lista.buscarObra(1)->marcarVendida();
            bitacora.registrarVenta(1, jens.nombre, "Alejandra");
            lista.buscarObra(2)->marcarRetirada();
            bitacora.registrarRetiro(2);
            c.verificar(jens.obrasAprobadas() == 3 && jens.semaforo() == Semaforo::Azul,
                        "vender o retirar una obra no le quita color al semáforo del artista");

            lista.eliminarArtista(1);
            c.verificar(bitacora.buscar(1)->ultimoEvento->texto == "vendida de Jens a Alejandra" &&
                        bitacora.cantidad() == 3,
                        "el historial sigue completo aunque se elimine al artista");
            c.verificar(NodoEvento::instanciasVivas() - eventosAntes == 5, "3 evaluaciones, 1 venta y 1 retiro son 5 eventos");

            bitacora.limpiar();
            c.verificar(NodoEvento::instanciasVivas() == eventosAntes, "limpiar la bitácora libera también los eventos");
            bitacora.insertar(9, "Última", EstadoObra::Aceptado, 1);
            bitacora.registrarRetiro(9);
        }
        c.verificar(NodoAVL::instanciasVivas() == nodosAntes && NodoEvento::instanciasVivas() == eventosAntes,
                    "destruir la bitácora no deja nodos ni eventos en memoria");
    }

    void probarReporte(Contador &c) {
        std::cout << "\n-- Reporte de la bitácora con eventos --\n";
        ArbolAVL arbol;
        const char *nombres[] = {"Amanecer", "Volcán", "Lago", "Quetzal", "Cohete", "Hongo", "Paisaje"};
        for (int id = 1; id <= 7; ++id) {
            arbol.insertar(id, nombres[id - 1], id == 3 ? EstadoObra::Rechazado : EstadoObra::Aceptado, 1);
        }
        arbol.registrarVenta(2, "Jens", "Alejandra");
        arbol.registrarVenta(7, "Valeria", "Ana \"Pixel\" Paz");
        arbol.registrarRetiro(6);

        const std::string dot = arbol.generarDot();
        c.verificar(contiene(dot, "A2 [fillcolor=\"" + colorEvento(TipoEvento::Vendida) +
                                  "\", label=\"ART-002\\nVolcán\\nAceptado\\nvendida de Jens a Alejandra\\nFE: 0"),
                    "el nodo de una obra vendida muestra la venta y cambia de color");
        c.verificar(contiene(dot, "A6 [fillcolor=\"" + colorEvento(TipoEvento::Eliminada)) &&
                    contiene(dot, "Hongo\\nAceptado\\nEl admin ha eliminado la obra\\nFE: "),
                    "el nodo de una obra eliminada muestra el retiro y cambia de color");
        c.verificar(contiene(dot, "ART-001\\nAmanecer\\nAceptado\\nFE: 0") &&
                    contiene(dot, "A1 [fillcolor=\"" + colorEstadoBitacora(EstadoObra::Aceptado)) &&
                    contiene(dot, "A3 [fillcolor=\"" + colorEstadoBitacora(EstadoObra::Rechazado)),
                    "las obras sin venta ni retiro se ven como en la Fase 1");
        c.verificar(contiene(dot, "Vendidas: 2 | Eliminadas por el admin: 1"),
                    "el título cuenta las ventas y los retiros");
        c.verificar(contiene(dot, "Ana \\\"Pixel\\\" Paz"), "escapamos las comillas de los nombres del evento");

        try {
            const std::string ruta = GeneradorGraphviz::generarSvg(dot, "avl_ventas_y_retiros");
            c.verificar(true, "SVG generado en " + ruta);
        } catch (const std::runtime_error &error) {
            const std::string rutaDot = GeneradorGraphviz::guardarDot(dot, "avl_ventas_y_retiros");
            std::cout << "  [AVISO] " << error.what() << "\n          Dejamos el DOT en " << rutaDot << "\n";
        }
    }
}

void probarSituacionComercial(Contador &contador) {
    std::cout << "\n===== Situación comercial y eventos de la bitácora =====\n";
    probarCambiosDeSituacion(contador);
    probarEventos(contador);
    probarSemaforoYMemoria(contador);
    probarReporte(contador);
}

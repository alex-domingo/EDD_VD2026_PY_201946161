// Pruebas integrales de la Fase 2 (subfase 2.10). Usamos el mismo escenario que carga --datos-prueba
// para recorrer una venta de punta a punta: publicar, filtrar, cotizar, comprar, retirar y bloquear.
// La primera parte revisa los datos, la segunda las estructuras y la memoria, y la tercera el flujo
// por la API REST. Son los mismos pasos de datos-prueba/FLUJO_DE_PRUEBA.md.

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>

#include <json.hpp>

#include "ClienteApiPruebas.h"
#include "FotoMemoria.h"
#include "Pruebas.h"
#include "api/ServidorApi.h"
#include "graphviz/GeneradorGraphviz.h"
#include "servicios/EscenarioPrueba.h"

namespace {
    using json = nlohmann::json;
    using pruebas_api::ClienteApi;
    using pruebas_api::Respuesta;
    using pruebas_api::tokenDe;

    const int ADMIN = SistemaPixelCanvas::ID_ADMINISTRADOR;
    const int VALERIA = 50;
    const std::string JENS = "1234567890101";
    const std::string ALEJANDRA = "2345678901202";

    // Obras del escenario que usamos en las ventas.
    const int HONGO_DEL_BOSQUE = 2; // Q45.00, la más barata.
    const int COHETE_NOCTURNO = 6;  // Aceptada, pero sin publicar: la publicamos en las pruebas.
    const long long PRECIO_COHETE = 18000;

    std::string leerDatos(const std::string &archivo) {
        return EscenarioPrueba::leerArchivo(EscenarioPrueba::directorioPredeterminado() + "/" + archivo);
    }

    bool contiene(const std::string &texto, const std::string &parte) {
        return texto.find(parte) != std::string::npos;
    }

    // Tipo del error que lanza la operación, o una cadena vacía si no falla.
    template <typename Funcion>
    std::string errorDe(Funcion funcion) {
        try {
            funcion();
        } catch (const ErrorSistema &error) {
            return tipoErrorAClave(error.tipo());
        }
        return "";
    }

    // Todo lo que una compra rechazada no debe cambiar.
    std::string estadoDe(const SistemaPixelCanvas &sistema) {
        return sistema.marketplace().generarDot() + sistema.bitacora().recorridoJson(Recorrido::Preorden) +
               sistema.obrasJson(ADMIN) + std::to_string(sistema.compras().cantidad());
    }

    // ---------------------------------------------------------------------------------------------
    // 1. Los datos de ejemplo
    // ---------------------------------------------------------------------------------------------

    void probarDatos(Contador &c) {
        std::cout << "\n-- Integrales Fase 2: clientes, rutas y publicaciones de datos-prueba --\n";
        SistemaPixelCanvas sistema;
        const ResumenEscenario resumen = EscenarioPrueba::cargar(sistema);

        c.verificar(resumen.clientes.total == 11 && resumen.clientes.insertados == 9 &&
                    resumen.clientes.rechazados == 2,
                    "clientes.json trae 11 registros: 9 entran y 2 se rechazan (DPI repetido y DPI corto)");
        const MetricasTablaHash antes = sistema.clientes().metricas();
        c.verificar(antes.cantidad == 9 && antes.capacidad == 11 && antes.colisiones == 4 && antes.cadenaMasLarga == 3,
                    "los 9 clientes dejan 4 colisiones en las 11 casillas, con una cadena de 3");
        sistema.cargarClientesJson(ADMIN, leerDatos("clientes_rehash.json"));
        const MetricasTablaHash despues = sistema.clientes().metricas();
        c.verificar(despues.cantidad == 12 && despues.capacidad == 23 &&
                    sistema.clientes().buscar(JENS) != nullptr && sistema.clientes().buscar(ALEJANDRA) != nullptr,
                    "clientes_rehash.json agrega 3, la tabla crece de 11 a 23 casillas y los anteriores se encuentran");

        const GrafoDirigido &red = sistema.redVial();
        c.verificar(resumen.rutas.total == 64 && resumen.rutas.insertados == 63 && resumen.rutas.rechazados == 1 &&
                    red.cantidadDepartamentos() == 22 && red.cantidadRutas() == 63,
                    "rutas.txt conecta los 22 departamentos con 63 rutas y rechaza la distancia negativa");
        int paresSinRuta = 0;
        bool soloFaltaIzabal = true;
        red.recorrerDepartamentos([&](const NodoDepartamento &origen) {
            red.recorrerDepartamentos([&](const NodoDepartamento &destino) {
                if (red.calcularRutaMinima(origen.nombre, destino.nombre).existe()) return;
                ++paresSinRuta;
                soloFaltaIzabal = soloFaltaIzabal && destino.nombre == "Izabal";
            });
        });
        c.verificar(soloFaltaIzabal && paresSinRuta == 21,
                    "Izabal es el único destino sin cobertura, y no se llega desde ningún otro departamento");
        c.verificar(red.calcularRutaMinima("Izabal", "Guatemala").distanciaMetros() == 324000,
                    "de Izabal sí salen rutas: a Guatemala hay 324 km");
        const RutaMinima aRetalhuleu = red.calcularRutaMinima("Petén", "Retalhuleu");
        c.verificar(red.buscarRuta("Petén", "Retalhuleu")->metros == 668000 &&
                    aRetalhuleu.distanciaMetros() == 550000 && aRetalhuleu.cantidadParadas() == 6,
                    "de Petén a Retalhuleu, Dijkstra prefiere 550 km con escalas a los 668 km de la ruta directa");

        const ArbolB &mercado = sistema.marketplace();
        c.verificar(resumen.obrasEnVenta == 7 && mercado.cantidad() == 7 && mercado.altura() == 2 &&
                    mercado.cantidadNodos() == 3 && mercado.conteo().divisiones == 1,
                    "las 7 publicaciones dividen el Árbol B una vez: una raíz con dos hojas");
        std::string orden;
        mercado.recorrer([&orden](const Publicacion &publicacion) {
            orden += (orden.empty() ? "" : " ") + std::to_string(publicacion.idObra);
        });
        c.verificar(orden == "2 5 7 1 3 4 8", "el catálogo sale por precio y, si empatan (ART-003 y ART-004), por id");
        c.verificar(sistema.obtenerObra(ADMIN, COHETE_NOCTURNO).situacion == SituacionComercial::SinPublicar &&
                    sistema.obtenerObra(ADMIN, 9).situacion == SituacionComercial::SinPublicar,
                    "quedan dos obras aceptadas sin publicar para hacerlo desde la interfaz");
    }

    // Los datos de la Fase 2 son opcionales y un dato equivocado se explica.
    void probarEscenariosPropios(Contador &c) {
        std::cout << "\n-- Integrales Fase 2: carpetas de datos propias --\n";
        namespace fs = std::filesystem;
        const fs::path carpeta = fs::temp_directory_path() / "pixel_canvas_escenario_prueba";
        fs::create_directories(carpeta);
        auto escribir = [&carpeta](const std::string &archivo, const std::string &contenido) {
            std::ofstream(carpeta / archivo, std::ios::binary) << contenido;
        };
        auto mensajeDe = [&carpeta] {
            try {
                SistemaPixelCanvas sistema;
                EscenarioPrueba::cargar(sistema, carpeta.string());
            } catch (const std::exception &error) {
                return std::string(error.what());
            }
            return std::string();
        };

        escribir("usuarios.json", R"([{"id": 1, "nombre": "Ana", "correo": "ana@pixel.com", "contrasena": "x"}])");
        escribir("escenario.json", R"({"usuarios": "usuarios.json", "obras": [], "evaluaciones": []})");
        c.verificar(mensajeDe().empty(), "un escenario de la Fase 1, sin clientes ni rutas, también se carga");
        escribir("escenario.json", R"({"usuarios": "usuarios.json", "obras": [], "evaluaciones": [],
            "publicaciones": [{"obra": "X9", "precio": "10", "departamento": "Petén"}]})");
        c.verificar(contiene(mensajeDe(), "La publicación de X9"),
                    "publicar una obra que no está en el escenario explica cuál es");
        escribir("escenario.json", R"({"usuarios": "usuarios.json", "obras": [], "evaluaciones": [],
            "rutas": "no-existe.txt"})");
        c.verificar(contiene(mensajeDe(), "no-existe.txt"), "si falta el archivo de rutas, el error dice cuál");

        std::error_code ignorado;
        fs::remove_all(carpeta, ignorado);
    }

    // ---------------------------------------------------------------------------------------------
    // 2. Una venta completa: qué cambia en cada estructura y qué memoria se libera
    // ---------------------------------------------------------------------------------------------

    void probarVentaYMemoria(Contador &c) {
        std::cout << "\n-- Integrales Fase 2: ventas, retiros y fugas de memoria --\n";
        const FotoMemoria inicio;
        {
            SistemaPixelCanvas sistema;
            EscenarioPrueba::cargar(sistema);
            const ArbolB &mercado = sistema.marketplace();
            const FotoMemoria cargado;
            c.verificar(cargado.clientes - inicio.clientes == 9 && cargado.departamentos - inicio.departamentos == 22 &&
                        cargado.rutas - inicio.rutas == 63 && cargado.nodosB - inicio.nodosB == 3 &&
                        cargado.compras == inicio.compras,
                        "el escenario crea 9 clientes, 22 departamentos, 63 rutas y 3 nodos del Árbol B");

            sistema.publicarObra(VALERIA, COHETE_NOCTURNO, PRECIO_COHETE, "guatemala");
            const FotoMemoria publicada;
            c.verificar(mercado.conteo().divisiones == 2 && mercado.cantidadNodos() == 4 &&
                        publicada.nodosB - cargado.nodosB == 1 && publicada.obras == cargado.obras,
                        "publicar ART-006 divide otra vez el Árbol B, que apunta a la obra sin copiarla");

            const std::string estadoAntes = estadoDe(sistema);
            c.verificar(errorDe([&] { sistema.comprarObra(JENS, COHETE_NOCTURNO, "Izabal"); }) == "FUERA_DE_COBERTURA" &&
                        estadoDe(sistema) == estadoAntes && FotoMemoria() == publicada,
                        "una compra sin cobertura no cambia ninguna estructura ni deja nodos sueltos");
            sistema.cotizarEnvio(JENS, COHETE_NOCTURNO, "San Marcos");
            c.verificar(FotoMemoria() == publicada, "cotizar libera la ruta que calculó");

            const ConteoRotaciones rotaciones = sistema.bitacora().rotaciones();
            const Compra &compra = sistema.comprarObra(JENS, COHETE_NOCTURNO, "San Marcos");
            const FotoMemoria vendida;
            c.verificar(compra.ruta.texto() == "Guatemala → Sacatepéquez → Chimaltenango → Sololá → Quetzaltenango → San Marcos" &&
                        compra.ruta.distanciaMetros() == 269000,
                        "la compra guarda la ruta más corta a San Marcos: 269 km en 6 paradas");
            c.verificar(mercado.conteo().fusiones == 1 && mercado.cantidad() == 7 && mercado.cantidadNodos() == 3,
                        "la venta saca la obra del Árbol B y fusiona dos hojas");
            c.verificar(vendida.compras - publicada.compras == 1 && vendida.paradas - publicada.paradas == 6 &&
                        vendida.eventos - publicada.eventos == 1 && publicada.nodosB - vendida.nodosB == 1 &&
                        vendida.nodosAvl == publicada.nodosAvl,
                        "la venta crea una compra, sus 6 paradas y un evento, y libera un nodo del Árbol B");
            c.verificar(sistema.bitacora().buscar(COHETE_NOCTURNO)->ultimoEvento->texto ==
                            "vendida de Valeria Ríos a Jens Pablo" &&
                        sistema.bitacora().rotaciones().total() == rotaciones.total() &&
                        sistema.buscarUsuario(ADMIN, VALERIA).semaforo() == Semaforo::Verde,
                        "la bitácora anota la venta sin rotar, y Valeria sigue en verde");
            c.verificar(errorDe([&] { sistema.comprarObra(ALEJANDRA, COHETE_NOCTURNO, "Petén"); }) == "CONFLICTO",
                        "la misma obra no se vende dos veces");

            sistema.retirarPublicacion(ADMIN, HONGO_DEL_BOSQUE);
            c.verificar(mercado.conteo().prestamos == 1 && mercado.cantidad() == 6 && mercado.cantidadNodos() == 3 &&
                        sistema.bitacora().buscar(HONGO_DEL_BOSQUE)->ultimoEvento->texto == "El admin ha eliminado la obra",
                        "retirar ART-002 obliga a un préstamo entre hojas y queda en la bitácora");

            // A Valeria le quedan 4 obras en venta. Salen del Árbol B antes de liberar su cartera.
            const FotoMemoria antesDeEliminar;
            sistema.eliminarUsuario(ADMIN, VALERIA);
            const FotoMemoria sinValeria;
            c.verificar(mercado.cantidad() == 2 && mercado.altura() == 1 && mercado.cantidadNodos() == 1 &&
                        antesDeEliminar.nodosB - sinValeria.nodosB == 2,
                        "eliminar a Valeria retira sus 4 publicaciones y el Árbol B vuelve a un solo nodo");
            c.verificar(antesDeEliminar.obras - sinValeria.obras == 6 &&
                        sinValeria.eventos - antesDeEliminar.eventos == 4 &&
                        sinValeria.compras == antesDeEliminar.compras,
                        "se liberan sus 6 obras, y la bitácora y la compra de Jens se conservan");
            c.verificar(json::parse(sistema.comprasJson(JENS))[0].value("nombreArtista", "") == "Valeria Ríos",
                        "la compra sigue mostrando a la artista aunque su cuenta ya no exista");
        }
        c.verificar(FotoMemoria() == inicio, "al destruir el sistema no queda ningún nodo vivo de la Fase 2");
    }

    // ---------------------------------------------------------------------------------------------
    // 3. El flujo de calificación por la API REST
    // ---------------------------------------------------------------------------------------------

    std::string entrar(ClienteApi &api, const std::string &correo, const std::string &contrasena) {
        return tokenDe(api.post("/api/auth/login", {{"correo", correo}, {"contrasena", contrasena}}));
    }

    Respuesta entrarComoCliente(ClienteApi &api, const std::string &dpi, const std::string &contrasena) {
        return api.post("/api/auth/login-cliente", {{"dpi", dpi}, {"contrasena", contrasena}});
    }

    bool esSvg(const Respuesta &respuesta, const std::string &texto) {
        return respuesta.estado == 200 && contiene(respuesta.cuerpo, "<svg") && contiene(respuesta.cuerpo, texto);
    }

    void probarFlujoPorApi(Contador &c) {
        std::cout << "\n-- Integrales Fase 2: flujo de calificación por la API --\n";
        ServidorApi servidor("127.0.0.1", 0);
        EscenarioPrueba::cargar(servidor.sistemaParaPrecarga());
        std::thread hilo([&servidor] { servidor.iniciar(); });
        servidor.esperarListo();
        {
            ClienteApi api(servidor.obtenerPuerto());
            const std::string admin = entrar(api, "pixeladmin@pixelart.org", "VD2026");
            const std::string valeria = entrar(api, "valeria@pixelcanvas.com", "valeria123");
            const std::string jens = tokenDe(entrarComoCliente(api, JENS, "sisaleedd2026"));
            const std::string alejandra = tokenDe(entrarComoCliente(api, ALEJANDRA, "alejandra123"));
            c.verificar(!admin.empty() && !valeria.empty() && !jens.empty() && !alejandra.empty(),
                        "el administrador, la artista y dos clientes entran con los datos de ejemplo");

            // Publicar
            c.verificar(api.get("/api/departamentos", valeria).datos.size() == 22,
                        "la artista elige entre los 22 departamentos que cargó el administrador");
            const Respuesta publicada = api.post("/api/obras/6/publicar",
                                                 {{"precio", "180"}, {"departamento", "Guatemala"}}, valeria);
            c.verificar(publicada.estado == 200 && publicada.datos.value("situacion", "") == "EN_VENTA",
                        "Valeria publica ART-006 en Q180.00 desde Guatemala");

            // Filtrar
            const Respuesta filtrado = api.get("/api/marketplace?minimo=150.50&maximo=180", jens);
            c.verificar(filtrado.datos.size() == 3 && filtrado.datos[0].value("id", 0) == 3 &&
                        filtrado.datos[1].value("id", 0) == 4 && filtrado.datos[2].value("id", 0) == 6,
                        "el filtro de Q150.50 a Q180.00 encuentra las dos que empatan y la recién publicada");

            // Cotizar y comprar
            c.verificar(api.get("/api/marketplace/6/envio?destino=Izabal", jens).esError(409, "FUERA_DE_COBERTURA"),
                        "con destino a Izabal, el cliente recibe el aviso de fuera de cobertura");
            c.verificar(api.get("/api/marketplace/5/envio?destino=Retalhuleu", jens).datos.value("distanciaTexto", "") ==
                            "550 km",
                        "ART-005 viaja de Petén a Retalhuleu por el camino de 550 km");
            const Respuesta compra = api.post("/api/marketplace/6/comprar", {{"destino", "san marcos"}}, jens);
            c.verificar(compra.estado == 201 && compra.datos["ruta"].value("distanciaTexto", "") == "269 km",
                        "Jens compra ART-006 con envío a San Marcos: 269 km");
            c.verificar(api.post("/api/marketplace/6/comprar", {{"destino", "Petén"}}, alejandra).esError(409, "CONFLICTO"),
                        "Alejandra ya no puede comprar la misma obra");

            // Retirar
            c.verificar(api.borrar("/api/marketplace/2", admin).estado == 200 &&
                        api.post("/api/obras/2/publicar", {{"precio", "50"}, {"departamento", "Petén"}}, valeria)
                                .esError(409, "CONFLICTO"),
                        "el administrador retira ART-002 y Valeria no la puede volver a publicar");
            const std::string bitacora = api.get("/api/recorridos/avl/in", admin).cuerpo;
            c.verificar(contiene(bitacora, "vendida de Valeria Ríos a Jens Pablo") &&
                        contiene(bitacora, "El admin ha eliminado la obra"),
                        "la bitácora muestra la venta y el retiro con los textos del enunciado");

            // Bloquear
            c.verificar(api.post("/api/clientes/" + JENS + "/bloquear", json::object(), admin)
                                .datos.value("sesionesCerradas", 0) == 1 &&
                        api.get("/api/compras", jens).esError(401, "SESION_INVALIDA") &&
                        entrarComoCliente(api, JENS, "sisaleedd2026").esError(403, "CUENTA_BLOQUEADA"),
                        "al bloquear a Jens se cierra su sesión y el login le avisa del bloqueo");
            c.verificar(api.get("/api/marketplace", alejandra).datos.size() == 6,
                        "Alejandra sigue con su sesión y ve las 6 obras que quedan en venta");
            api.post("/api/clientes/" + JENS + "/desbloquear", json::object(), admin);
            const std::string jensOtraVez = tokenDe(entrarComoCliente(api, JENS, "sisaleedd2026"));
            c.verificar(api.get("/api/compras", jensOtraVez).datos.size() == 1,
                        "al desbloquearlo, Jens entra y conserva su compra");

            if (GeneradorGraphviz::graphvizDisponible()) {
                c.verificar(esSvg(api.get("/api/reportes/arbol-b", admin), "Q150.50") &&
                            esSvg(api.get("/api/reportes/tabla-hash", admin), "Jens Pablo") &&
                            esSvg(api.get("/api/reportes/red-vial", admin), "Huehuetenango") &&
                            esSvg(api.get("/api/reportes/compra/1", jensOtraVez), "San Marcos") &&
                            esSvg(api.get("/api/reportes/avl", admin), "Jens Pablo"),
                            "los reportes de la Fase 2 se generan con los datos de ejemplo");
            } else {
                std::cout << "  [AVISO] Graphviz no está instalado: no probamos los reportes SVG\n";
            }
        }
        servidor.detener();
        hilo.join();
    }
}

void probarIntegralesFase2(Contador &contador) {
    std::cout << "\n===== Fase 2.10: pruebas integrales de la Fase 2 =====\n";
    try {
        probarDatos(contador);
        probarEscenariosPropios(contador);
        probarVentaYMemoria(contador);
        probarFlujoPorApi(contador);
    } catch (const std::exception &error) {
        contador.verificar(false, std::string("las pruebas de la Fase 2 terminan sin excepciones: ") + error.what());
    }
}

// Pruebas integrales (Fase 11). Usamos los archivos de EDD_Fase2/datos-prueba para recorrer el
// sistema de punta a punta: carga masiva, lienzos de varias capas, semáforos, las cuatro rotaciones
// del AVL, el flujo completo por la API REST y la revisión de fugas de memoria al eliminar.

#include <iostream>
#include <string>
#include <thread>

#include <json.hpp>

#include "ClienteApiPruebas.h"
#include "Pruebas.h"
#include "api/GestorSesiones.h"
#include "api/ServidorApi.h"
#include "estructuras/ArbolB.h"
#include "estructuras/GrafoDirigido.h"
#include "estructuras/ListaCompras.h"
#include "estructuras/TablaHash.h"
#include "graphviz/GeneradorGraphviz.h"
#include "servicios/EscenarioPrueba.h"

namespace {
    using json = nlohmann::json;
    using pruebas_api::ClienteApi;
    using pruebas_api::Respuesta;
    using pruebas_api::tokenDe;

    const int ADMIN = SistemaPixelCanvas::ID_ADMINISTRADOR;
    // Artistas del escenario: Valeria termina con 6 aprobadas, Marco con 3 y Lucía con 0.
    const int VALERIA = 50;
    const int MARCO = 25;
    const int LUCIA = 75;
    const int ANDREA = 12;

    std::string rutaDatos(const std::string &archivo) {
        return EscenarioPrueba::directorioPredeterminado() + "/" + archivo;
    }

    std::string leerDatos(const std::string &archivo) {
        return EscenarioPrueba::leerArchivo(rutaDatos(archivo));
    }

    // Píxeles finales del lienzo de cada archivo (las capas se aplastan: la de mayor id_capa gana).
    int pixelesDe(const std::string &archivo) {
        if (archivo == "lienzo_hongo.json") return 92;
        return 256; // El paisaje y el cohete cubren su lienzo completo de 16 x 16.
    }

    // Revisamos que un recorrido del AVL esté balanceado: todos los FE entre -1 y 1.
    bool todosBalanceados(const json &elementos) {
        if (!elementos.is_array()) return false;
        for (const json &nodo : elementos) {
            const int fe = nodo.value("factorEquilibrio", 99);
            if (fe < -1 || fe > 1) return false;
        }
        return true;
    }

    bool idsAscendentes(const json &elementos) {
        if (!elementos.is_array()) return false;
        for (std::size_t i = 1; i < elementos.size(); ++i) {
            if (elementos[i - 1].value("id", 0) >= elementos[i].value("id", 0)) return false;
        }
        return true;
    }

    // ---------------------------------------------------------------------------------------------
    // 1. Los archivos de datos-prueba/
    // ---------------------------------------------------------------------------------------------

    void probarArchivosDePrueba(Contador &c) {
        std::cout << "\n-- Integrales: archivos de datos-prueba --\n";
        const json usuarios = json::parse(leerDatos("usuarios.json"), nullptr, false);
        c.verificar(usuarios.is_array() && usuarios.size() >= 10, "usuarios.json tiene al menos 10 usuarios");

        // Buscamos en el propio archivo el id repetido y el correo repetido (sin importar mayúsculas).
        bool idRepetido = false;
        bool correoRepetido = false;
        for (std::size_t i = 0; usuarios.is_array() && i < usuarios.size(); ++i) {
            for (std::size_t j = 0; j < i; ++j) {
                idRepetido = idRepetido || usuarios[i].value("id", -1) == usuarios[j].value("id", -2);
                correoRepetido = correoRepetido || normalizarCorreo(usuarios[i].value("correo", "")) ==
                                                       normalizarCorreo(usuarios[j].value("correo", "-"));
            }
        }
        c.verificar(idRepetido, "usuarios.json incluye un id repetido a propósito");
        c.verificar(correoRepetido, "usuarios.json incluye un correo repetido a propósito");

        // Paisaje: capas en desorden (3, 1, 4, 2) para comprobar que se aplican por id_capa.
        MatrizDispersa paisaje;
        paisaje.cargarDesdeJson(leerDatos("lienzo_paisaje.json"));
        const json capasPaisaje = json::parse(leerDatos("lienzo_paisaje.json"));
        c.verificar(capasPaisaje.size() == 4 && capasPaisaje[0].value("id_capa", 0) == 3,
                    "el paisaje trae 4 capas y vienen en desorden");
        c.verificar(paisaje.cantidadPixeles() == 256 && paisaje.alto() == 16 && paisaje.ancho() == 16,
                    "el paisaje queda en 256 píxeles de 16 x 16");
        c.verificar(paisaje.obtenerColor(2, 11) == "#F4D03F", "el sol (capa 2) tapa al cielo (capa 1)");
        c.verificar(paisaje.obtenerColor(14, 0) == "#27AE60",
                    "el pasto (capa 4) tapa a la montaña (capa 3) aunque la capa 4 venga antes en el archivo");

        MatrizDispersa hongo;
        hongo.cargarDesdeJson(leerDatos("lienzo_hongo.json"));
        c.verificar(hongo.cantidadPixeles() == 92 && hongo.alto() == 12 && hongo.ancho() == 12,
                    "el hongo queda en 92 píxeles de 12 x 12");
        c.verificar(hongo.obtenerColor(2, 3) == "#FFFFFF" && hongo.obtenerColor(0, 4) == "#E74C3C",
                    "las manchas (capa 2) pintan encima del sombrero (capa 1)");
        c.verificar(hongo.obtenerColor(7, 4) == "#2C3E50", "los ojos (capa 3) quedan sobre el tallo");
        c.verificar(hongo.obtenerColor(11, 0).empty(), "el hongo deja celdas vacías (la matriz es dispersa)");

        MatrizDispersa cohete;
        cohete.cargarDesdeJson(leerDatos("lienzo_cohete.json"));
        c.verificar(cohete.cantidadPixeles() == 256, "el cohete llena su lienzo con el fondo de la capa 1");
        c.verificar(cohete.obtenerColor(0, 1) == "#F7DC6F" && cohete.obtenerColor(13, 7) == "#E67E22",
                    "las estrellas (capa 2) y el fuego (capa 4) quedan encima del fondo");
    }

    // ---------------------------------------------------------------------------------------------
    // 2. El escenario completo sobre el sistema: semáforos y rotaciones del AVL
    // ---------------------------------------------------------------------------------------------

    void probarEscenario(Contador &c) {
        std::cout << "\n-- Integrales: escenario de datos-prueba sobre el sistema --\n";
        SistemaPixelCanvas sistema;
        const ResumenEscenario resumen = EscenarioPrueba::cargar(sistema);

        c.verificar(resumen.usuarios.total == 14 && resumen.usuarios.insertados == 12 &&
                    resumen.usuarios.rechazados == 2,
                    "la carga masiva lee 14 registros, inserta 12 y rechaza 2");
        c.verificar(resumen.usuarios.reporteJson.find("Ya existe un usuario con id 37") != std::string::npos,
                    "el rechazo por id repetido trae su motivo");
        c.verificar(resumen.usuarios.reporteJson.find("valeria@pixelcanvas.com ya está registrado") !=
                    std::string::npos,
                    "el rechazo por correo repetido trae su motivo (aunque venga en mayúsculas)");
        c.verificar(sistema.usuarios().cantidad() == 13 && sistema.carteras().cantidadArtistas() == 12,
                    "el BST tiene 13 usuarios y la cabecera 12 carteras");
        c.verificar(resumen.obrasCreadas == 13 && resumen.obrasEvaluadas == 11 && resumen.obrasEnRevision == 1 &&
                    resumen.obrasEnBorrador == 1,
                    "el escenario crea 13 obras: 11 evaluadas, 1 en revisión y 1 en borrador");

        // Semáforos con 0, 3 y 6 obras aprobadas.
        const Usuario &valeria = sistema.buscarUsuario(ADMIN, VALERIA);
        const Usuario &marco = sistema.buscarUsuario(ADMIN, MARCO);
        const Usuario &lucia = sistema.buscarUsuario(ADMIN, LUCIA);
        c.verificar(valeria.obrasAprobadas() == 6 && valeria.semaforo() == Semaforo::Verde,
                    "Valeria tiene 6 obras aprobadas y semáforo verde");
        c.verificar(marco.obrasAprobadas() == 3 && marco.semaforo() == Semaforo::Azul,
                    "Marco tiene 3 aprobadas (y 1 rechazada) y semáforo azul");
        c.verificar(lucia.obrasAprobadas() == 0 && lucia.semaforo() == Semaforo::Amarillo,
                    "Lucía tiene 0 aprobadas y semáforo amarillo");
        c.verificar(sistema.carteras().contarObras(LUCIA, EstadoObra::Rechazado) == 1 &&
                    sistema.carteras().contarObras(LUCIA, EstadoObra::EnRevision) == 1 &&
                    sistema.carteras().contarObras(LUCIA, EstadoObra::Borrador) == 1,
                    "la cartera de Lucía tiene una obra en cada estado que no es Aceptado");
        c.verificar(sistema.buscarUsuario(ADMIN, ANDREA).semaforo() == Semaforo::Amarillo,
                    "un artista sin obras empieza en amarillo");

        // Bitácora AVL: las 11 evaluaciones provocan una rotación de cada tipo.
        const ArbolAVL &avl = sistema.bitacora();
        const ConteoRotaciones &rotaciones = avl.rotaciones();
        c.verificar(avl.cantidad() == 11 && avl.contarPorEstado(EstadoObra::Aceptado) == 9 &&
                    avl.contarPorEstado(EstadoObra::Rechazado) == 2,
                    "la bitácora guarda las 11 evaluadas: 9 aceptadas y 2 rechazadas");
        c.verificar(rotaciones.simpleDerecha == 1, "ocurre la rotación simple a la derecha (izquierda-izquierda)");
        c.verificar(rotaciones.simpleIzquierda == 1, "ocurre la rotación simple a la izquierda (derecha-derecha)");
        c.verificar(rotaciones.dobleIzquierdaDerecha == 1, "ocurre la rotación doble izquierda-derecha");
        c.verificar(rotaciones.dobleDerechaIzquierda == 1, "ocurre la rotación doble derecha-izquierda");
        c.verificar(avl.altura() == 4, "con 11 nodos el AVL queda de altura 4");

        std::string preorden;
        bool balanceado = true;
        avl.preorden([&preorden, &balanceado](const NodoAVL &nodo) {
            preorden += (preorden.empty() ? "" : " ") + std::to_string(nodo.idObra);
            balanceado = balanceado && nodo.factorEquilibrio() >= -1 && nodo.factorEquilibrio() <= 1;
        });
        c.verificar(balanceado, "todos los nodos de la bitácora tienen FE entre -1 y 1");
        c.verificar(preorden == "5 3 2 1 4 9 7 6 8 10 11", "el preorden de la bitácora es el esperado");
        int anterior = 0;
        bool ordenado = true;
        avl.inorden([&anterior, &ordenado](const NodoAVL &nodo) {
            ordenado = ordenado && nodo.idObra > anterior;
            anterior = nodo.idObra;
        });
        c.verificar(ordenado, "el inorden de la bitácora sale ordenado por id de obra");
        c.verificar(resumen.bitacora.find("3. ART-003 (V3) Aceptado: rotación simple a la derecha") !=
                        std::string::npos &&
                    resumen.bitacora.find("11. ART-008 (M2) Aceptado: rotación doble derecha-izquierda") !=
                        std::string::npos,
                    "el resumen del escenario dice qué rotación provocó cada evaluación");

        // Cada obra conserva el lienzo de su archivo.
        c.verificar(sistema.obtenerObra(ADMIN, 1).lienzo->cantidadPixeles() == 256 &&
                    sistema.obtenerObra(ADMIN, 2).lienzo->cantidadPixeles() == 92,
                    "las obras importadas conservan los píxeles de sus lienzos");

        if (GeneradorGraphviz::graphvizDisponible()) {
            const ReporteGraphviz bitacora = sistema.reporteBitacora(ADMIN);
            const ReporteGraphviz carteras = sistema.reporteCarteras(ADMIN);
            const ReporteGraphviz arbol = sistema.reporteUsuarios(ADMIN);
            // Graphviz escapa el guion de ART-011 en el SVG, así que buscamos nombres de obras y artistas.
            c.verificar(bitacora.svg.find("Cohete sin terminar") != std::string::npos &&
                        carteras.svg.find("Lucía Paz") != std::string::npos &&
                        arbol.svg.find("Clara Núñez") != std::string::npos,
                        "los reportes Graphviz del escenario incluyen los datos de prueba");
        } else {
            std::cout << "  [AVISO] Graphviz no está instalado: no generamos los reportes del escenario\n";
        }
    }

    // ---------------------------------------------------------------------------------------------
    // 3. Flujo completo por la API REST, con el servidor precargado
    // ---------------------------------------------------------------------------------------------

    std::string login(ClienteApi &api, const std::string &correo, const std::string &contrasena) {
        return tokenDe(api.post("/api/auth/login", {{"correo", correo}, {"contrasena", contrasena}}));
    }

    json usuarioDeSesion(ClienteApi &api, const std::string &token) {
        const Respuesta sesion = api.get("/api/auth/sesion", token);
        return sesion.datos.is_object() && sesion.datos.contains("usuario") ? sesion.datos["usuario"] : json();
    }

    // El artista crea una obra importando un lienzo de datos-prueba y la envía; el administrador la
    // evalúa. Devolvemos el id de la obra o -1 si algo falló.
    int publicarObra(ClienteApi &api, int idArtista, const std::string &tokenArtista, const std::string &tokenAdmin,
                     const std::string &nombre, const std::string &archivoLienzo, const std::string &decision) {
        const Respuesta creada = api.post("/api/artistas/" + std::to_string(idArtista) + "/obras",
                                          {{"nombre", nombre}, {"lienzo", json::parse(leerDatos(archivoLienzo))}},
                                          tokenArtista);
        if (creada.estado != 201 || creada.datos.value("pixeles", 0) != pixelesDe(archivoLienzo)) return -1;
        const int idObra = creada.datos.value("id", -1);
        const std::string ruta = "/api/obras/" + std::to_string(idObra);
        if (api.post(ruta + "/enviar", json::object(), tokenArtista).estado != 200) return -1;
        if (api.post(ruta + "/evaluar", {{"decision", decision}}, tokenAdmin).estado != 200) return -1;
        return idObra;
    }

    void probarFlujoPorApi(Contador &c) {
        std::cout << "\n-- Integrales: flujo completo por la API con el escenario precargado --\n";
        ServidorApi servidor("127.0.0.1", 0);
        EscenarioPrueba::cargar(servidor.sistemaParaPrecarga());
        std::thread hilo([&servidor] { servidor.iniciar(); });
        servidor.esperarListo();
        ClienteApi api(servidor.obtenerPuerto());

        c.verificar(api.get("/api/salud").datos.value("usuarios", 0) == 13,
                    "el servidor arranca con los 13 usuarios del escenario");
        const std::string tokenAdmin = login(api, "pixeladmin@pixelart.org", "VD2026");
        const std::string tokenValeria = login(api, "valeria@pixelcanvas.com", "valeria123");
        const std::string tokenMarco = login(api, "marco@pixelcanvas.com", "marco123");
        const std::string tokenLucia = login(api, "lucia.paz@pixelcanvas.com", "lucia123");
        c.verificar(!tokenAdmin.empty() && !tokenValeria.empty() && !tokenMarco.empty() && !tokenLucia.empty(),
                    "el administrador y los artistas de usuarios.json inician sesión");

        c.verificar(usuarioDeSesion(api, tokenValeria).value("semaforo", "") == "VERDE",
                    "la API muestra a Valeria en verde");
        c.verificar(usuarioDeSesion(api, tokenMarco).value("semaforo", "") == "AZUL",
                    "la API muestra a Marco en azul");
        c.verificar(usuarioDeSesion(api, tokenLucia).value("semaforo", "") == "AMARILLO",
                    "la API muestra a Lucía en amarillo");

        const Respuesta galeriaLucia = api.get("/api/artistas/" + std::to_string(LUCIA) + "/obras", tokenLucia);
        c.verificar(galeriaLucia.estado == 200 && galeriaLucia.datos.is_array() && galeriaLucia.datos.size() == 3,
                    "Lucía ve sus 3 obras en la galería");
        const Respuesta pendientes = api.get("/api/obras?estado=EN_REVISION", tokenAdmin);
        c.verificar(pendientes.datos.is_array() && pendientes.datos.size() == 1 &&
                    pendientes.datos[0].value("codigo", "") == "ART-012",
                    "el administrador tiene una obra pendiente de revisión (ART-012)");

        // Lucía cruza de amarillo a azul: 1 y 2 aprobadas siguen en amarillo, la tercera la pasa a azul.
        c.verificar(api.post("/api/obras/12/evaluar", {{"decision", "ACEPTADO"}}, tokenAdmin).estado == 200,
                    "el administrador acepta la obra pendiente de Lucía");
        c.verificar(api.post("/api/obras/13/enviar", json::object(), tokenLucia).estado == 200 &&
                    api.post("/api/obras/13/evaluar", {{"decision", "ACEPTADO"}}, tokenAdmin).estado == 200,
                    "Lucía envía su borrador y el administrador lo acepta");
        const json lucia2 = usuarioDeSesion(api, tokenLucia);
        c.verificar(lucia2.value("obrasAprobadas", 0) == 2 && lucia2.value("semaforo", "") == "AMARILLO",
                    "con 2 aprobadas Lucía sigue en amarillo");
        const int obraLucia = publicarObra(api, LUCIA, tokenLucia, tokenAdmin, "Cohete de Lucía",
                                           "lienzo_cohete.json", "ACEPTADO");
        const json lucia3 = usuarioDeSesion(api, tokenLucia);
        c.verificar(obraLucia > 0 && lucia3.value("obrasAprobadas", 0) == 3 && lucia3.value("semaforo", "") == "AZUL",
                    "con 3 aprobadas Lucía pasa a azul");

        // Marco cruza de azul a verde: 4 y 5 siguen en azul, la sexta lo pasa a verde.
        const int obraMarco1 = publicarObra(api, MARCO, tokenMarco, tokenAdmin, "Hongo nocturno",
                                            "lienzo_hongo.json", "ACEPTADO");
        const int obraMarco2 = publicarObra(api, MARCO, tokenMarco, tokenAdmin, "Valle de Marco",
                                            "lienzo_paisaje.json", "ACEPTADO");
        const json marco5 = usuarioDeSesion(api, tokenMarco);
        c.verificar(obraMarco1 > 0 && obraMarco2 > 0 && marco5.value("obrasAprobadas", 0) == 5 &&
                    marco5.value("semaforo", "") == "AZUL",
                    "con 5 aprobadas Marco sigue en azul");
        const int obraMarco3 = publicarObra(api, MARCO, tokenMarco, tokenAdmin, "Cohete de Marco",
                                            "lienzo_cohete.json", "ACEPTADO");
        const json marco6 = usuarioDeSesion(api, tokenMarco);
        c.verificar(obraMarco3 > 0 && marco6.value("obrasAprobadas", 0) == 6 && marco6.value("semaforo", "") == "VERDE",
                    "con 6 aprobadas Marco pasa a verde");

        // Una obra rechazada entra a la bitácora pero no cuenta para el semáforo.
        const int rechazada = publicarObra(api, MARCO, tokenMarco, tokenAdmin, "Borrón", "lienzo_hongo.json",
                                           "RECHAZADO");
        c.verificar(rechazada > 0 && usuarioDeSesion(api, tokenMarco).value("obrasAprobadas", 0) == 6,
                    "una obra rechazada no suma al semáforo");

        const Respuesta inorden = api.get("/api/recorridos/avl/in", tokenAdmin);
        const json &elementos = inorden.datos.is_object() ? inorden.datos["elementos"] : json();
        c.verificar(inorden.estado == 200 && elementos.is_array() && elementos.size() == 18,
                    "la bitácora suma 18 evaluaciones (11 del escenario y 7 por la API)");
        c.verificar(idsAscendentes(elementos) && todosBalanceados(elementos),
                    "el AVL sigue ordenado y balanceado después de las evaluaciones por la API");

        const Respuesta exportada = api.get("/api/obras/" + std::to_string(obraMarco2) + "/exportar", tokenMarco);
        int pixelesExportados = 0;
        for (const json &capa : exportada.datos.is_array() ? exportada.datos : json::array()) {
            pixelesExportados += static_cast<int>(capa.value("pixeles", json::array()).size());
        }
        c.verificar(exportada.estado == 200 && pixelesExportados == 256,
                    "exportar el paisaje devuelve sus 256 píxeles en formato de capas");

        if (GeneradorGraphviz::graphvizDisponible()) {
            bool reportesOk = true;
            for (const char *ruta : {"/api/reportes/bst", "/api/reportes/avl", "/api/reportes/lista"}) {
                const Respuesta svg = api.get(ruta, tokenAdmin);
                reportesOk = reportesOk && svg.estado == 200 && svg.cuerpo.find("<svg") != std::string::npos;
            }
            const Respuesta matriz = api.get("/api/reportes/matriz/1?formato=json", tokenValeria);
            reportesOk = reportesOk && matriz.estado == 200 &&
                         matriz.datos.value("svg", "").find("<svg") != std::string::npos;
            c.verificar(reportesOk, "los cuatro reportes Graphviz se generan con los datos de prueba");
        } else {
            std::cout << "  [AVISO] Graphviz no está instalado: no probamos los reportes SVG\n";
        }

        // Eliminamos a Valeria (tiene dos hijos en el BST): su cartera se libera, la bitácora no.
        const Respuesta eliminada = api.borrar("/api/usuarios/" + std::to_string(VALERIA), tokenAdmin);
        c.verificar(eliminada.estado == 200 && eliminada.datos.value("obrasLiberadas", 0) == 6 &&
                    eliminada.datos.value("sesionesCerradas", 0) == 1,
                    "eliminar a Valeria libera sus 6 obras y cierra su sesión");
        c.verificar(login(api, "valeria@pixelcanvas.com", "valeria123").empty(),
                    "Valeria ya no puede iniciar sesión");
        c.verificar(api.get("/api/recorridos/avl/in", tokenAdmin).datos["elementos"].size() == 18,
                    "la bitácora conserva las obras de Valeria (es un historial)");
        const Respuesta usuarios = api.get("/api/usuarios", tokenAdmin);
        c.verificar(usuarios.datos.is_array() && usuarios.datos.size() == 12 && idsAscendentes(usuarios.datos),
                    "el BST queda con 12 usuarios y sigue en orden");
        c.verificar(api.get("/api/obras/1", tokenAdmin).esError(404, "NO_ENCONTRADO"),
                    "las obras de Valeria ya no están en la Lista de Listas");

        servidor.detener();
        hilo.join();
    }

    // ---------------------------------------------------------------------------------------------
    // 4. Fugas de memoria: contamos los nodos vivos antes y después de cada eliminación
    // ---------------------------------------------------------------------------------------------

    // Foto de los contadores de instancias de cada tipo de nodo.
    struct FotoMemoria {
        int celdas = NodoCelda::instanciasVivas();
        int cabeceras = NodoCabecera::instanciasVivas();
        int matrices = MatrizDispersa::instanciasVivas();
        int obras = Obra::instanciasVivas();
        int nodosObra = NodoObra::instanciasVivas();
        int artistas = NodoArtista::instanciasVivas();
        int usuarios = NodoUsuario::instanciasVivas();
        int nodosAvl = NodoAVL::instanciasVivas();
        int eventos = NodoEvento::instanciasVivas();
        int sesiones = NodoSesion::instanciasVivas();
        int clientes = NodoCliente::instanciasVivas();
        int nodosB = NodoB::instanciasVivas();
        int departamentos = NodoDepartamento::instanciasVivas();
        int rutas = NodoRuta::instanciasVivas();
        int paradas = ParadaRuta::instanciasVivas();
        int compras = NodoCompra::instanciasVivas();

        bool operator==(const FotoMemoria &) const = default;

        int total() const {
            return celdas + cabeceras + matrices + obras + nodosObra + artistas + usuarios + nodosAvl + eventos +
                   sesiones + clientes + nodosB + departamentos + rutas + paradas + compras;
        }
    };

    // Celdas y cabeceras (filas + columnas con píxeles) que ocupa el lienzo de una obra.
    int celdasDe(const Obra &obra) {
        return obra.lienzo->cantidadPixeles();
    }

    int cabecerasDe(const Obra &obra) {
        return obra.lienzo->cantidadFilasConPixeles() + obra.lienzo->cantidadColumnasConPixeles();
    }

    void probarMemoria(Contador &c) {
        std::cout << "\n-- Integrales: fugas de memoria al eliminar usuarios y obras --\n";
        const FotoMemoria inicio;
        {
            SistemaPixelCanvas sistema;
            EscenarioPrueba::cargar(sistema);
            const FotoMemoria cargado;
            c.verificar(cargado.usuarios - inicio.usuarios == 13 && cargado.artistas - inicio.artistas == 12,
                        "el escenario crea 13 nodos del BST y 12 de la cabecera");
            c.verificar(cargado.obras - inicio.obras == 13 && cargado.nodosObra - inicio.nodosObra == 13 &&
                        cargado.matrices - inicio.matrices == 13,
                        "cada una de las 13 obras tiene su nodo y su Matriz Dispersa");
            int celdasEsperadas = 0;
            sistema.carteras().recorrerObras([&celdasEsperadas](const NodoArtista &, const Obra &obra) {
                celdasEsperadas += celdasDe(obra);
            });
            c.verificar(cargado.celdas - inicio.celdas == celdasEsperadas,
                        "las celdas vivas coinciden con los píxeles de todos los lienzos (" +
                            std::to_string(celdasEsperadas) + ")");
            c.verificar(cargado.nodosAvl - inicio.nodosAvl == 11, "la bitácora tiene 11 nodos vivos");
            c.verificar(cargado.eventos - inicio.eventos == 11, "cada nodo de la bitácora empieza con un evento");

            // Eliminar una obra en borrador libera su nodo, la obra, su matriz, celdas y cabeceras.
            const Obra &boceto = sistema.obtenerObra(LUCIA, 13);
            const int celdasBoceto = celdasDe(boceto);
            const int cabecerasBoceto = cabecerasDe(boceto);
            sistema.eliminarObra(LUCIA, 13);
            const FotoMemoria sinBoceto;
            c.verificar(cargado.nodosObra - sinBoceto.nodosObra == 1 && cargado.obras - sinBoceto.obras == 1 &&
                        cargado.matrices - sinBoceto.matrices == 1,
                        "eliminar una obra libera su nodo, la obra y su Matriz Dispersa");
            c.verificar(cargado.celdas - sinBoceto.celdas == celdasBoceto &&
                        cargado.cabeceras - sinBoceto.cabeceras == cabecerasBoceto,
                        "eliminar una obra libera sus " + std::to_string(celdasBoceto) + " celdas y " +
                            std::to_string(cabecerasBoceto) + " cabeceras");

            // Guardar encima de un lienzo reemplaza los nodos viejos en lugar de acumularlos.
            const int idNueva = sistema.crearObra(LUCIA, "Pruebas de memoria").id;
            const FotoMemoria enBlanco;
            sistema.guardarLienzo(LUCIA, idNueva, leerDatos("lienzo_hongo.json"));
            sistema.guardarLienzo(LUCIA, idNueva, leerDatos("lienzo_paisaje.json"));
            const FotoMemoria guardado;
            c.verificar(guardado.celdas - enBlanco.celdas == 256 && guardado.cabeceras - enBlanco.cabeceras == 32,
                        "guardar dos veces deja solo las celdas del último lienzo (no se acumulan)");
            c.verificar(guardado.matrices == enBlanco.matrices,
                        "la matriz temporal del guardado se libera al terminar");

            // Una importación que falla a la mitad no deja nada en memoria.
            const std::string lienzoRoto =
                R"([{"id_capa": 1, "pixeles": [{"fila": 0, "columna": 0, "color": "#FF0000"}]},
                    {"id_capa": 2, "pixeles": [{"fila": 1, "columna": 1, "color": "rojo"}]}])";
            bool rechazado = false;
            try {
                sistema.crearObra(LUCIA, "Lienzo roto", lienzoRoto);
            } catch (const ErrorSistema &) {
                rechazado = true;
            }
            c.verificar(rechazado && FotoMemoria() == guardado,
                        "un lienzo que falla a la mitad no deja obras, matrices ni celdas sueltas");

            // Pintar y borrar un píxel aislado (fuera del 16 x 16) crea y libera la celda y sus dos cabeceras.
            const FotoMemoria antesDePixel;
            sistema.pintarPixel(LUCIA, idNueva, 40, 40, "#123456");
            const FotoMemoria conPixel;
            sistema.borrarPixel(LUCIA, idNueva, 40, 40);
            c.verificar(conPixel.celdas - antesDePixel.celdas == 1 && conPixel.cabeceras - antesDePixel.cabeceras == 2 &&
                        FotoMemoria() == antesDePixel,
                        "borrar un píxel libera su celda y las cabeceras que quedan vacías");

            // Eliminar a Valeria (dos hijos en el BST) libera su nodo, su cartera y sus 6 lienzos.
            int celdasValeria = 0;
            int cabecerasValeria = 0;
            sistema.carteras().recorrerObras([&](const NodoArtista &artista, const Obra &obra) {
                if (artista.idArtista != VALERIA) return;
                celdasValeria += celdasDe(obra);
                cabecerasValeria += cabecerasDe(obra);
            });
            const NodoUsuario *raiz = sistema.usuarios().raiz();
            const NodoUsuario *nodoValeria = raiz != nullptr ? raiz->derecho : nullptr;
            c.verificar(nodoValeria != nullptr && nodoValeria->usuario.id == VALERIA &&
                        nodoValeria->izquierdo != nullptr && nodoValeria->derecho != nullptr,
                        "Valeria tiene dos hijos en el BST (el caso más difícil de eliminar)");
            const FotoMemoria antesDeEliminar;
            c.verificar(sistema.eliminarUsuario(ADMIN, VALERIA) == 6, "eliminar a Valeria libera sus 6 obras");
            const FotoMemoria sinValeria;
            c.verificar(antesDeEliminar.usuarios - sinValeria.usuarios == 1 &&
                        antesDeEliminar.artistas - sinValeria.artistas == 1,
                        "se libera su nodo del BST y su nodo de la cabecera");
            c.verificar(antesDeEliminar.obras - sinValeria.obras == 6 &&
                        antesDeEliminar.nodosObra - sinValeria.nodosObra == 6 &&
                        antesDeEliminar.matrices - sinValeria.matrices == 6,
                        "se liberan sus 6 obras con sus nodos y sus matrices");
            c.verificar(antesDeEliminar.celdas - sinValeria.celdas == celdasValeria &&
                        antesDeEliminar.cabeceras - sinValeria.cabeceras == cabecerasValeria,
                        "se liberan las " + std::to_string(celdasValeria) + " celdas y " +
                            std::to_string(cabecerasValeria) + " cabeceras de sus lienzos");
            c.verificar(sinValeria.nodosAvl == antesDeEliminar.nodosAvl,
                        "la bitácora conserva sus nodos: guarda copias, no punteros");
            c.verificar(sistema.usuarios().cantidad() == 12 && sistema.usuarios().buscar(VALERIA) == nullptr,
                        "el BST queda con 12 usuarios sin Valeria");

            // Un artista sin obras (hoja del BST) también se libera por completo.
            sistema.eliminarUsuario(ADMIN, ANDREA);
            const FotoMemoria sinAndrea;
            c.verificar(sinValeria.usuarios - sinAndrea.usuarios == 1 && sinValeria.artistas - sinAndrea.artistas == 1 &&
                        sinValeria.obras == sinAndrea.obras,
                        "eliminar a un artista sin obras libera su nodo y su cartera vacía");
        }
        c.verificar(FotoMemoria() == inicio, "al destruir el sistema no queda ningún nodo vivo");

        {
            GestorSesiones sesiones;
            const std::string token = sesiones.crearSesion(Rol::Artista, "1");
            sesiones.crearSesion(Rol::Artista, "1");
            sesiones.crearSesion(Rol::Artista, "2");
            sesiones.cerrarSesion(token);
            sesiones.cerrarSesionesDe(Rol::Artista, "1");
            c.verificar(NodoSesion::instanciasVivas() - inicio.sesiones == 1,
                        "cerrar sesiones libera sus nodos (queda solo la del usuario 2)");
        }
        c.verificar(FotoMemoria() == inicio, "al destruir el gestor de sesiones no queda ningún nodo vivo");
    }
}

void probarIntegrales(Contador &contador) {
    std::cout << "\n===== Fase 11: pruebas integrales con datos de prueba =====\n";
    std::cout << "  Datos de prueba en " << EscenarioPrueba::directorioPredeterminado() << "\n";
    try {
        probarArchivosDePrueba(contador);
        probarEscenario(contador);
        probarFlujoPorApi(contador);
        probarMemoria(contador);
    } catch (const std::exception &error) {
        // Si falta un archivo de datos-prueba no queremos que el programa termine sin resultado.
        contador.verificar(false, std::string("las pruebas integrales terminan sin excepciones: ") + error.what());
    }
}

void probarSinNodosVivos(Contador &contador) {
    std::cout << "\n-- Memoria al terminar todas las pruebas --\n";
    const FotoMemoria final;
    contador.verificar(final.total() == 0,
                       "después de todas las fases no queda ningún nodo vivo (" + std::to_string(final.total()) + ")");
}

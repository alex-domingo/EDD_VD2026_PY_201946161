// Pruebas de la API REST (Fase 7). Levantamos ServidorApi en un hilo, en un puerto libre, y le
// hacemos peticiones HTTP reales con el cliente de cpp-httplib, igual que lo hará Angular.
// Revisamos los códigos de estado, el formato de error, los tokens y el flujo completo de una obra.

#include <chrono>
#include <iostream>
#include <string>
#include <thread>

#include <httplib.h>
#include <json.hpp>

#include "ClienteApiPruebas.h"
#include "Pruebas.h"
#include "api/ServidorApi.h"
#include "graphviz/GeneradorGraphviz.h"

namespace {
    using json = nlohmann::json;
    using pruebas_api::ClienteApi;
    using pruebas_api::Respuesta;
    using pruebas_api::tokenDe;

    json lienzoDeUnPixel(int fila, int columna, const std::string &color = "#FF0000") {
        return json::array({{{"id_capa", 1}, {"pixeles", json::array({{{"fila", fila}, {"columna", columna},
                                                                       {"color", color}}})}}});
    }

    // ----- Grupos de pruebas -----

    void probarSaludYCors(Contador &c, ClienteApi &api) {
        std::cout << "\n-- API: salud, CORS y rutas inexistentes --\n";
        const Respuesta salud = api.get("/api/salud");
        c.verificar(salud.estado == 200 && salud.datos.value("estado", "") == "ok", "GET /api/salud responde ok");
        c.verificar(salud.datos.value("usuarios", 0) == 1, "al arrancar solo existe el administrador");

        const Respuesta preflight = api.enviar("OPTIONS", "/api/usuarios", "", "",
                                               {{"Origin", "http://localhost:4200"},
                                                {"Access-Control-Request-Method", "POST"}});
        c.verificar(preflight.estado == 204, "el preflight OPTIONS responde 204 sin pedir token");
        c.verificar(preflight.cabecera("Access-Control-Allow-Origin") == "http://localhost:4200",
                    "CORS permite el origen de Angular");
        c.verificar(preflight.cabecera("Access-Control-Allow-Headers").find("Authorization") != std::string::npos,
                    "CORS permite la cabecera Authorization");

        const Respuesta ajeno = api.enviar("GET", "/api/salud", "", "", {{"Origin", "http://malicioso.com"}});
        c.verificar(ajeno.cabecera("Access-Control-Allow-Origin").empty(), "CORS no responde a otros orígenes");

        const Respuesta inexistente = api.get("/api/no-existe");
        c.verificar(inexistente.esError(404, "RUTA_NO_ENCONTRADA"), "una ruta inexistente responde 404 en JSON");
    }

    void probarSesion(Contador &c, ClienteApi &api, std::string &tokenAdmin, std::string &tokenAna, int &idAna) {
        std::cout << "\n-- API: login, registro y tokens --\n";
        const Respuesta malas = api.post("/api/auth/login", {{"correo", "pixeladmin@pixelart.org"},
                                                             {"contrasena", "otra"}});
        c.verificar(malas.esError(401, "CREDENCIALES_INVALIDAS"), "login con contraseña incorrecta responde 401");

        const Respuesta sinCampo = api.post("/api/auth/login", {{"correo", "pixeladmin@pixelart.org"}});
        c.verificar(sinCampo.esError(400, "DATOS_INVALIDOS"), "login sin contraseña responde 400");

        const Respuesta roto = api.enviar("POST", "/api/auth/login", "{correo: sin comillas");
        c.verificar(roto.esError(400, "DATOS_INVALIDOS"), "un cuerpo que no es JSON responde 400");

        const Respuesta admin = api.post("/api/auth/login", {{"correo", "PixelAdmin@PixelArt.org"},
                                                             {"contrasena", "VD2026"}});
        tokenAdmin = tokenDe(admin);
        c.verificar(admin.estado == 200 && tokenAdmin.size() == GestorSesiones::LONGITUD_TOKEN,
                    "login del administrador devuelve un token de 32 caracteres");
        c.verificar(admin.datos["usuario"].value("rol", "") == "ADMIN", "el login devuelve el rol ADMIN");
        c.verificar(!admin.datos["usuario"].contains("contrasena"), "la respuesta nunca incluye la contraseña");

        const Respuesta registro = api.post("/api/auth/registro", {{"nombre", "Ana Pixel"},
                                                                   {"correo", "ana@pixel.com"},
                                                                   {"contrasena", "123"}});
        tokenAna = tokenDe(registro);
        idAna = registro.datos.is_object() ? registro.datos["usuario"].value("id", -1) : -1;
        c.verificar(registro.estado == 201 && !tokenAna.empty(), "el registro autónomo responde 201 con token");
        c.verificar(idAna == 1 && registro.datos["usuario"].value("semaforo", "") == "AMARILLO",
                    "el artista nuevo recibe el id 1 y semáforo amarillo");
        c.verificar(tokenAna != tokenAdmin, "cada sesión tiene un token distinto");

        const Respuesta repetido = api.post("/api/auth/registro", {{"nombre", "Otra Ana"},
                                                                   {"correo", "ANA@pixel.com"},
                                                                   {"contrasena", "x"}});
        c.verificar(repetido.esError(409, "CONFLICTO"), "registrar un correo repetido responde 409");

        const Respuesta sinToken = api.get("/api/auth/sesion");
        c.verificar(sinToken.esError(401, "SIN_SESION"), "una ruta protegida sin token responde 401");
        const Respuesta tokenFalso = api.get("/api/auth/sesion", "token-que-no-existe");
        c.verificar(tokenFalso.esError(401, "SESION_INVALIDA"), "un token inventado responde 401");

        const Respuesta yo = api.get("/api/auth/sesion", tokenAna);
        c.verificar(yo.estado == 200 && yo.datos["usuario"].value("id", -1) == idAna,
                    "GET /api/auth/sesion devuelve al dueño del token");

        // Una segunda sesión de Ana que cerramos para comprobar el logout.
        const std::string tokenTemporal = tokenDe(api.post("/api/auth/login", {{"correo", "ana@pixel.com"},
                                                                               {"contrasena", "123"}}));
        const Respuesta salida = api.post("/api/auth/logout", json::object(), tokenTemporal);
        c.verificar(salida.estado == 200, "POST /api/auth/logout cierra la sesión");
        c.verificar(api.get("/api/auth/sesion", tokenTemporal).estado == 401, "el token cerrado ya no sirve");
        c.verificar(api.get("/api/auth/sesion", tokenAna).estado == 200, "las otras sesiones siguen abiertas");
    }

    void probarCuenta(Contador &c, ClienteApi &api, const std::string &tokenAdmin, const std::string &tokenAna) {
        std::cout << "\n-- API: gestión de cuenta --\n";
        const Respuesta cambio = api.put("/api/cuenta", {{"nombre", "Ana María"}}, tokenAna);
        c.verificar(cambio.estado == 200 && cambio.datos["usuario"].value("nombre", "") == "Ana María",
                    "PUT /api/cuenta cambia el nombre del artista");
        c.verificar(api.put("/api/cuenta", json::object(), tokenAna).esError(400, "DATOS_INVALIDOS"),
                    "PUT /api/cuenta sin cambios responde 400");
        c.verificar(api.put("/api/cuenta", {{"nombre", "Otro"}}, tokenAdmin).esError(403, "SIN_PERMISO"),
                    "las credenciales del administrador no se cambian (403)");
    }

    void probarUsuarios(Contador &c, ClienteApi &api, const std::string &tokenAdmin, const std::string &tokenAna) {
        std::cout << "\n-- API: gestión de usuarios (administrador) --\n";
        c.verificar(api.get("/api/usuarios", tokenAna).esError(403, "SIN_PERMISO"),
                    "un artista no puede listar usuarios (403)");

        const Respuesta manual = api.post("/api/usuarios", {{"id", 50}, {"nombre", "Bruno"},
                                                            {"correo", "bruno@pixel.com"},
                                                            {"contrasena", "abc"}}, tokenAdmin);
        c.verificar(manual.estado == 201 && manual.datos.value("id", -1) == 50,
                    "POST /api/usuarios registra manualmente con el id indicado");
        c.verificar(api.post("/api/usuarios", {{"id", 50}, {"nombre", "Bruno 2"}, {"correo", "b2@pixel.com"},
                                               {"contrasena", "abc"}}, tokenAdmin).esError(409, "CONFLICTO"),
                    "un id repetido responde 409");
        c.verificar(api.post("/api/usuarios", {{"id", "cincuenta"}, {"nombre", "X"}, {"correo", "x@pixel.com"},
                                               {"contrasena", "abc"}}, tokenAdmin).esError(400, "DATOS_INVALIDOS"),
                    "un id que no es entero responde 400");

        const json archivo = json::array({
            {{"id", 180}, {"nombre", "Jens Pablo"}, {"correo", "jens@example.com"}, {"contrasena", "12345"}},
            {{"id", 20}, {"nombre", "Carla"}, {"correo", "carla@example.com"}, {"contrasena", "c"}},
            {{"id", 50}, {"nombre", "Repetido"}, {"correo", "rep@example.com"}, {"contrasena", "r"}},
        });
        const Respuesta carga = api.enviar("POST", "/api/usuarios/carga-masiva", archivo.dump(), tokenAdmin);
        c.verificar(carga.estado == 200 && carga.datos.value("insertados", -1) == 2,
                    "la carga masiva inserta los dos usuarios válidos");
        c.verificar(carga.datos.contains("rechazados") && carga.datos["rechazados"].size() == 1,
                    "la carga masiva reporta el id repetido como rechazado");
        c.verificar(api.enviar("POST", "/api/usuarios/carga-masiva", "no es json", tokenAdmin)
                        .esError(400, "DATOS_INVALIDOS"),
                    "una carga masiva que no es JSON responde 400");

        const Respuesta lista = api.get("/api/usuarios", tokenAdmin);
        c.verificar(lista.estado == 200 && lista.datos.is_array() && lista.datos.size() == 5,
                    "GET /api/usuarios lista a los 5 usuarios");
        bool ordenados = lista.datos.is_array();
        for (std::size_t i = 1; ordenados && i < lista.datos.size(); ++i) {
            ordenados = lista.datos[i - 1].value("id", 0) < lista.datos[i].value("id", 0);
        }
        c.verificar(ordenados, "la lista sale en inorden (ids ascendentes)");
        // La tabla de usuarios del panel muestra aprobadas/total: la lista trae los mismos campos que /buscar.
        c.verificar(lista.datos.is_array() && !lista.datos.empty() && lista.datos[0].contains("totalObras") &&
                    lista.datos[0]["totalObras"].is_null() && lista.datos.back().value("totalObras", -1) == 0,
                    "la lista incluye totalObras (null para el administrador, 0 sin obras)");

        c.verificar(api.get("/api/usuarios/buscar?id=180", tokenAdmin).datos.value("nombre", "") == "Jens Pablo",
                    "buscar por id encuentra al usuario de la carga masiva");
        c.verificar(api.get("/api/usuarios/buscar?correo=CARLA@example.com", tokenAdmin).datos.value("id", -1) == 20,
                    "buscar por correo no distingue mayúsculas");
        c.verificar(api.get("/api/usuarios/buscar?id=999", tokenAdmin).esError(404, "NO_ENCONTRADO"),
                    "buscar un id inexistente responde 404");
        c.verificar(api.get("/api/usuarios/buscar", tokenAdmin).esError(400, "DATOS_INVALIDOS"),
                    "buscar sin id ni correo responde 400");
        c.verificar(api.get("/api/usuarios/20", tokenAdmin).datos.value("correo", "") == "carla@example.com",
                    "GET /api/usuarios/:id devuelve al usuario");
        c.verificar(api.get("/api/usuarios/abc", tokenAdmin).esError(400, "DATOS_INVALIDOS"),
                    "un id de ruta que no es número responde 400");

        // Eliminar a un artista cierra sus sesiones.
        const std::string tokenJens = tokenDe(api.post("/api/auth/login", {{"correo", "jens@example.com"},
                                                                           {"contrasena", "12345"}}));
        c.verificar(!tokenJens.empty(), "el usuario de la carga masiva puede iniciar sesión");
        const Respuesta eliminado = api.borrar("/api/usuarios/180", tokenAdmin);
        c.verificar(eliminado.estado == 200 && eliminado.datos.value("sesionesCerradas", 0) == 1,
                    "DELETE /api/usuarios/:id elimina y cierra su sesión");
        c.verificar(api.get("/api/auth/sesion", tokenJens).estado == 401, "el token del usuario eliminado ya no sirve");
        c.verificar(api.borrar("/api/usuarios/0", tokenAdmin).esError(403, "SIN_PERMISO"),
                    "el administrador no se puede eliminar (403)");
        c.verificar(api.borrar("/api/usuarios/20", tokenAna).esError(403, "SIN_PERMISO"),
                    "un artista no puede eliminar usuarios (403)");
    }

    void probarObras(Contador &c, ClienteApi &api, const std::string &tokenAdmin, const std::string &tokenAna,
                     int idAna) {
        std::cout << "\n-- API: galería, lienzo y evaluación --\n";
        const std::string galeriaAna = "/api/artistas/" + std::to_string(idAna) + "/obras";
        const std::string tokenBruno = tokenDe(api.post("/api/auth/login", {{"correo", "bruno@pixel.com"},
                                                                            {"contrasena", "abc"}}));

        const Respuesta creada = api.post(galeriaAna, {{"nombre", "Atardecer"}, {"lienzo", lienzoDeUnPixel(2, 3)}},
                                          tokenAna);
        const int idObra = creada.datos.is_object() ? creada.datos.value("id", -1) : -1;
        c.verificar(creada.estado == 201 && creada.datos.value("codigo", "") == "ART-001",
                    "POST /api/artistas/:id/obras importa un lienzo y responde 201");
        c.verificar(creada.datos.value("estado", "") == "BORRADOR" && creada.datos.value("pixeles", 0) == 1,
                    "la obra nueva queda en Borrador con su píxel");

        const Respuesta enBlanco = api.post(galeriaAna, {{"nombre", "Boceto"}, {"filas", 8}, {"columnas", 10}},
                                            tokenAna);
        const int idBoceto = enBlanco.datos.is_object() ? enBlanco.datos.value("id", -1) : -1;
        c.verificar(enBlanco.estado == 201 && enBlanco.datos.value("alto", 0) == 8 &&
                    enBlanco.datos.value("ancho", 0) == 10,
                    "una obra sin lienzo empieza en blanco con el tamaño pedido");

        c.verificar(api.post(galeriaAna, {{"nombre", "Ajena"}}, tokenBruno).esError(403, "SIN_PERMISO"),
                    "nadie crea obras en la galería de otro artista (403)");
        c.verificar(api.post(galeriaAna, {{"nombre", "Mala"}, {"lienzo", "[{\"id_capa\": 1}"}}, tokenAna)
                        .esError(400, "DATOS_INVALIDOS"),
                    "un lienzo JSON roto responde 400");

        const Respuesta galeria = api.get(galeriaAna, tokenAna);
        c.verificar(galeria.estado == 200 && galeria.cuerpo.find("Atardecer") != std::string::npos,
                    "GET /api/artistas/:id/obras muestra la galería");
        c.verificar(api.get(galeriaAna, tokenBruno).esError(403, "SIN_PERMISO"),
                    "un artista no ve la galería de otro (403)");
        c.verificar(api.get(galeriaAna, tokenAdmin).estado == 200, "el administrador ve cualquier galería");

        const std::string rutaObra = "/api/obras/" + std::to_string(idObra);
        const Respuesta detalle = api.get(rutaObra, tokenAna);
        c.verificar(detalle.estado == 200 && detalle.datos.contains("lienzo") && detalle.datos.value("editable", false),
                    "GET /api/obras/:id trae el lienzo y dice que es editable");
        c.verificar(api.get(rutaObra, tokenBruno).esError(403, "SIN_PERMISO"), "otro artista no ve la obra (403)");
        c.verificar(api.get("/api/obras/999", tokenAna).esError(404, "NO_ENCONTRADO"),
                    "una obra inexistente responde 404");

        // Edición del lienzo.
        const Respuesta pintado = api.post(rutaObra + "/pixel", {{"fila", 0}, {"columna", 0}, {"color", "#00ff00"}},
                                           tokenAna);
        c.verificar(pintado.estado == 200 && pintado.datos.value("color", "") == "#00FF00" &&
                    pintado.datos.value("pixeles", 0) == 2,
                    "POST /api/obras/:id/pixel pinta y normaliza el color");
        c.verificar(api.post(rutaObra + "/pixel", {{"fila", 0}, {"columna", 0}, {"color", "verde"}}, tokenAna)
                        .esError(400, "DATOS_INVALIDOS"),
                    "un color inválido responde 400");
        const Respuesta borrado = api.borrar(rutaObra + "/pixel?fila=0&columna=0", tokenAna);
        c.verificar(borrado.estado == 200 && borrado.datos.value("pixeles", 0) == 1,
                    "DELETE /api/obras/:id/pixel borra el píxel");
        c.verificar(api.borrar(rutaObra + "/pixel?fila=0", tokenAna).esError(400, "DATOS_INVALIDOS"),
                    "borrar un píxel sin columna responde 400");

        json dosPixeles = lienzoDeUnPixel(1, 1, "#0000FF");
        dosPixeles[0]["pixeles"].push_back({{"fila", 4}, {"columna", 4}, {"color", "#FFFFFF"}});
        const Respuesta guardado = api.put(rutaObra + "/pixeles", dosPixeles, tokenAna);
        c.verificar(guardado.estado == 200 && guardado.datos.value("pixeles", 0) == 2,
                    "PUT /api/obras/:id/pixeles reemplaza el lienzo completo");
        const Respuesta guardadoEnObjeto = api.put(rutaObra + "/pixeles", {{"lienzo", lienzoDeUnPixel(2, 2)}},
                                                   tokenAna);
        c.verificar(guardadoEnObjeto.estado == 200 && guardadoEnObjeto.datos.value("pixeles", 0) == 1,
                    "PUT /api/obras/:id/pixeles también acepta { \"lienzo\": [...] }");

        const Respuesta exportado = api.get(rutaObra + "/exportar", tokenAna);
        c.verificar(exportado.estado == 200 && exportado.datos.is_array() &&
                    exportado.cuerpo.find("\"id_capa\"") != std::string::npos,
                    "GET /api/obras/:id/exportar devuelve el formato de capas del enunciado");
        c.verificar(exportado.cabecera("Content-Disposition").find("ART-001.json") != std::string::npos,
                    "la exportación sugiere el archivo ART-001.json");

        // Ciclo de vida: enviar, evaluar y bitácora.
        c.verificar(api.post("/api/obras/" + std::to_string(idBoceto) + "/enviar", json::object(), tokenAna)
                        .esError(409, "CONFLICTO"),
                    "no se envía a revisión un lienzo vacío (409)");
        c.verificar(api.post(rutaObra + "/evaluar", {{"decision", "ACEPTADO"}}, tokenAdmin).esError(409, "CONFLICTO"),
                    "no se evalúa una obra en Borrador (409)");
        const Respuesta enviada = api.post(rutaObra + "/enviar", json::object(), tokenAna);
        c.verificar(enviada.estado == 200 && enviada.datos.value("estado", "") == "EN_REVISION",
                    "POST /api/obras/:id/enviar la deja En Revisión");
        c.verificar(api.put(rutaObra + "/pixeles", lienzoDeUnPixel(0, 0), tokenAna).esError(409, "CONFLICTO"),
                    "una obra En Revisión ya no se edita (409)");
        c.verificar(api.borrar(rutaObra, tokenAna).esError(409, "CONFLICTO"),
                    "una obra En Revisión no se elimina (409)");

        const Respuesta pendientes = api.get("/api/obras?estado=EN_REVISION", tokenAdmin);
        c.verificar(pendientes.estado == 200 && pendientes.datos.is_array() && pendientes.datos.size() == 1,
                    "GET /api/obras?estado=EN_REVISION lista la obra pendiente");
        c.verificar(api.get("/api/obras?estado=PUBLICADO", tokenAdmin).esError(400, "DATOS_INVALIDOS"),
                    "un estado desconocido responde 400");
        c.verificar(api.get("/api/obras", tokenAdmin).datos.size() == 2, "GET /api/obras lista todas las obras");
        c.verificar(api.get("/api/obras", tokenAna).esError(403, "SIN_PERMISO"),
                    "un artista no supervisa todas las obras (403)");

        c.verificar(api.post(rutaObra + "/evaluar", {{"decision", "ACEPTADO"}}, tokenAna).esError(403, "SIN_PERMISO"),
                    "un artista no puede evaluar (403)");
        c.verificar(api.post(rutaObra + "/evaluar", {{"decision", "BORRADOR"}}, tokenAdmin)
                        .esError(400, "DATOS_INVALIDOS"),
                    "una decisión que no es Aceptado ni Rechazado responde 400");
        const Respuesta evaluada = api.post(rutaObra + "/evaluar", {{"decision", "aceptado"}}, tokenAdmin);
        c.verificar(evaluada.estado == 200 && evaluada.datos["obra"].value("estado", "") == "ACEPTADO",
                    "POST /api/obras/:id/evaluar acepta la obra");
        c.verificar(evaluada.datos["bitacora"].value("ordenEvaluacion", 0) == 1,
                    "la evaluación devuelve el nodo que entró al AVL");
        c.verificar(api.post(rutaObra + "/evaluar", {{"decision", "RECHAZADO"}}, tokenAdmin).esError(409, "CONFLICTO"),
                    "una obra no se evalúa dos veces (409)");
        c.verificar(api.get("/api/auth/sesion", tokenAna).datos["usuario"].value("obrasAprobadas", 0) == 1,
                    "el semáforo de Ana ya cuenta una obra aprobada");

        const Respuesta eliminada = api.borrar("/api/obras/" + std::to_string(idBoceto), tokenAna);
        c.verificar(eliminada.estado == 200, "DELETE /api/obras/:id elimina un borrador");
        c.verificar(api.get("/api/obras/" + std::to_string(idBoceto), tokenAna).estado == 404,
                    "el borrador eliminado ya no existe");
    }

    void probarRecorridosYReportes(Contador &c, ClienteApi &api, const std::string &tokenAdmin,
                                   const std::string &tokenAna) {
        std::cout << "\n-- API: recorridos y reportes --\n";
        const Respuesta preorden = api.get("/api/recorridos/bst/pre", tokenAdmin);
        c.verificar(preorden.estado == 200 && preorden.datos.value("recorrido", "") == "Preorden" &&
                    preorden.datos["elementos"].size() == 4,
                    "GET /api/recorridos/bst/pre devuelve los 4 usuarios");
        c.verificar(preorden.datos["elementos"][0].value("id", -1) == 0, "el preorden empieza en la raíz (admin)");
        const Respuesta avl = api.get("/api/recorridos/avl/in", tokenAdmin);
        c.verificar(avl.estado == 200 && avl.datos["elementos"].size() == 1, "GET /api/recorridos/avl/in lista la bitácora");
        c.verificar(api.get("/api/recorridos/bst/lateral", tokenAdmin).esError(400, "DATOS_INVALIDOS"),
                    "un recorrido desconocido responde 400");
        c.verificar(api.get("/api/recorridos/matriz/in", tokenAdmin).esError(404, "NO_ENCONTRADO"),
                    "una estructura sin recorridos responde 404");
        c.verificar(api.get("/api/recorridos/bst/in", tokenAna).esError(403, "SIN_PERMISO"),
                    "un artista no ve los recorridos (403)");
        c.verificar(api.get("/api/reportes/bst", tokenAna).esError(403, "SIN_PERMISO"),
                    "un artista no genera el reporte del BST (403)");

        if (!GeneradorGraphviz::graphvizDisponible()) {
            std::cout << "  [AVISO] Graphviz no está instalado: no probamos los reportes SVG de la API\n";
            return;
        }
        const char *const reportes[] = {"/api/reportes/bst", "/api/reportes/avl", "/api/reportes/lista"};
        for (const char *ruta : reportes) {
            const Respuesta svg = api.get(ruta, tokenAdmin);
            c.verificar(svg.estado == 200 && svg.cabecera("Content-Type").find("image/svg+xml") == 0 &&
                        svg.cuerpo.find("<svg") != std::string::npos,
                        std::string("GET ") + ruta + " devuelve un SVG");
        }
        const Respuesta matriz = api.get("/api/reportes/matriz/1?formato=json", tokenAna);
        c.verificar(matriz.estado == 200 && matriz.datos.value("svg", "").find("<svg") != std::string::npos &&
                    !matriz.datos.value("rutaDot", "").empty(),
                    "el dueño genera el reporte de su lienzo con ?formato=json");
    }

    // Cuerpo de "nueva obra" con un lienzo de lado x lado escrito con sangría, como un archivo real.
    std::string cuerpoObraPesada(const std::string &nombre, int lado) {
        std::string texto = "{\"nombre\": \"" + nombre + "\", \"lienzo\": [\n  {\n    \"id_capa\": 1,\n"
                            "    \"pixeles\": [\n";
        texto.reserve(static_cast<std::size_t>(lado) * lado * 64);
        for (int f = 0; f < lado; ++f) {
            for (int c = 0; c < lado; ++c) {
                texto += "            {\"fila\": " + std::to_string(f) + ", \"columna\": " + std::to_string(c) +
                         ", \"color\": \"" + ((f + c) % 2 == 0 ? "#1F77B4" : "#FF7F0E") + "\"}";
                texto += (f == lado - 1 && c == lado - 1) ? "\n" : ",\n";
            }
        }
        texto += "    ]\n  }\n]}";
        return texto;
    }

    // Límite del tamaño de las peticiones: un lienzo de ~30 MB entra; más de 64 MB responde 413.
    void probarLienzosPesados(Contador &c, ClienteApi &api, const std::string &tokenAna, int idAna) {
        std::cout << "\n-- API: lienzos pesados y límite de 64 MB --\n";
        const std::string rutaObras = "/api/artistas/" + std::to_string(idAna) + "/obras";
        const std::string cuerpo = cuerpoObraPesada("Lienzo de calificación", 700);
        c.verificar(cuerpo.size() >= 30u * 1000u * 1000u && cuerpo.size() < ServidorApi::TAMANO_MAXIMO_PETICION,
                    "el cuerpo de prueba pesa " + std::to_string(cuerpo.size() / (1024 * 1024)) + " MB");
        const auto inicio = std::chrono::steady_clock::now();
        const Respuesta creada = api.enviar("POST", rutaObras, cuerpo, tokenAna);
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() -
                                                                              inicio).count();
        std::cout << "  Crear la obra de 30 MB (subir, cargar y responder): " << ms << " ms\n";
        c.verificar(creada.estado == 201 && creada.datos.value("pixeles", 0) == 700 * 700 &&
                    creada.datos.value("alto", 0) == 700 && creada.datos.value("ancho", 0) == 700,
                    "POST de un lienzo de ~30 MB crea la obra con sus 490000 píxeles");
        const int idPesada = creada.datos.value("id", -1);

        // Guardar (PUT) el mismo lienzo pesado también entra.
        const std::size_t inicioLienzo = cuerpo.find('[');
        const std::string soloLienzo = cuerpo.substr(inicioLienzo, cuerpo.size() - inicioLienzo - 1);
        const Respuesta guardada = api.enviar("PUT", "/api/obras/" + std::to_string(idPesada) + "/pixeles",
                                              soloLienzo, tokenAna);
        c.verificar(guardada.estado == 200, "PUT /api/obras/:id/pixeles guarda el lienzo de ~30 MB");

        // Más de 64 MB: cpp-httplib corta la petición y respondemos 413 con nuestro formato de error.
        const std::string enorme = "{\"nombre\": \"Enorme\", \"relleno\": \"" +
                                   std::string(ServidorApi::TAMANO_MAXIMO_PETICION, 'a') + "\"}";
        const Respuesta rechazada = api.enviar("POST", rutaObras, enorme, tokenAna);
        c.verificar(rechazada.esError(413, "PETICION_DEMASIADO_GRANDE") &&
                    rechazada.datos.value("error", "").find("64 MB") != std::string::npos,
                    "una petición de más de 64 MB responde 413 PETICION_DEMASIADO_GRANDE");

        // Filas y columnas: el nuevo máximo es 1024.
        c.verificar(api.post(rutaObras, {{"nombre", "Máxima"}, {"filas", 1024}, {"columnas", 1024}}, tokenAna).estado == 201,
                    "una obra en blanco de 1024 x 1024 se puede crear");
        c.verificar(api.post(rutaObras, {{"nombre", "Excesiva"}, {"filas", 1025}, {"columnas", 10}}, tokenAna)
                        .esError(400, "DATOS_INVALIDOS"),
                    "más de 1024 filas responde 400");

        if (GeneradorGraphviz::graphvizDisponible()) {
            // Un lienzo de 120 x 120 ya pasa a la vista compacta: Graphviz la dibuja como PNG dentro del SVG.
            const Respuesta mediana = api.enviar("POST", rutaObras, cuerpoObraPesada("Mediana", 120), tokenAna);
            const Respuesta reporte = api.get("/api/reportes/matriz/" + std::to_string(mediana.datos.value("id", -1)) +
                                              "?formato=json", tokenAna);
            const std::string svg = reporte.datos.value("svg", "");
            c.verificar(reporte.estado == 200 && svg.find("<svg") != std::string::npos &&
                        svg.find("data:image/png;base64,") != std::string::npos,
                        "el reporte de un lienzo grande sale como SVG con la imagen PNG de Graphviz");
            api.borrar("/api/obras/" + std::to_string(mediana.datos.value("id", -1)), tokenAna);
        }
    }
}

void probarServidorApi(Contador &contador) {
    std::cout << "\n===== Fase 7: API REST =====\n";

    // Puerto 0: el sistema operativo nos da uno libre, así no chocamos con el backend abierto en 8080.
    ServidorApi servidor("127.0.0.1", 0);
    std::thread hilo([&servidor] { servidor.iniciar(); });
    servidor.esperarListo();
    std::cout << "  Servidor de pruebas en el puerto " << servidor.obtenerPuerto() << "\n";

    ClienteApi api(servidor.obtenerPuerto());
    std::string tokenAdmin;
    std::string tokenAna;
    int idAna = -1;

    probarSaludYCors(contador, api);
    probarSesion(contador, api, tokenAdmin, tokenAna, idAna);
    probarCuenta(contador, api, tokenAdmin, tokenAna);
    probarUsuarios(contador, api, tokenAdmin, tokenAna);
    probarObras(contador, api, tokenAdmin, tokenAna, idAna);
    probarRecorridosYReportes(contador, api, tokenAdmin, tokenAna);
    probarLienzosPesados(contador, api, tokenAna, idAna);

    servidor.detener();
    hilo.join();
}

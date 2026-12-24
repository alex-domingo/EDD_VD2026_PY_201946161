// Pruebas de las rutas de la Fase 2.7: clientes, red vial, Marketplace y sus reportes. Usamos un
// servidor propio con peticiones HTTP reales, igual que en PruebasServidorApi.cpp. Las reglas de
// negocio ya se prueban en PruebasMarketplace.cpp; aquí revisamos en cada ruta el caso correcto, el
// rol equivocado y los datos inválidos.

#include <iostream>
#include <string>
#include <thread>

#include "ClienteApiPruebas.h"
#include "Pruebas.h"
#include "api/ServidorApi.h"
#include "graphviz/GeneradorGraphviz.h"

namespace {
    using json = nlohmann::json;
    using pruebas_api::ClienteApi;
    using pruebas_api::Respuesta;
    using pruebas_api::tokenDe;

    const std::string ALEJANDRA = "1234567890101";
    const std::string PABLO = "2345678901202";

    struct Tokens {
        std::string admin;
        std::string jens;
        std::string valeria;
        std::string alejandra;
        std::string pablo;
    };

    bool esSvg(const Respuesta &respuesta) {
        return respuesta.estado == 200 && respuesta.cabecera("Content-Type").find("image/svg+xml") == 0 &&
               respuesta.cuerpo.find("<svg") != std::string::npos;
    }

    Respuesta entrarComoCliente(ClienteApi &api, const std::string &dpi, const std::string &contrasena) {
        return api.post("/api/auth/login-cliente", {{"dpi", dpi}, {"contrasena", contrasena}});
    }

    std::string rutaDe(const std::string &base, int id, const std::string &accion = "") {
        return base + "/" + std::to_string(id) + accion;
    }

    // Creamos, enviamos y aceptamos una obra de Jens por la API. Devolvemos su id.
    int obraAceptada(ClienteApi &api, const Tokens &t, const std::string &nombre) {
        const json lienzo = json::parse(
            R"([{"id_capa": 1, "pixeles": [{"fila": 0, "columna": 0, "color": "#FF0000"}]}])");
        const int id = api.post("/api/artistas/1/obras", {{"nombre", nombre}, {"lienzo", lienzo}}, t.jens)
                           .datos.value("id", -1);
        api.post(rutaDe("/api/obras", id, "/enviar"), json::object(), t.jens);
        api.post(rutaDe("/api/obras", id, "/evaluar"), {{"decision", "ACEPTADO"}}, t.admin);
        return id;
    }

    int obraEnVenta(ClienteApi &api, const Tokens &t, const std::string &nombre, const json &precio) {
        const int id = obraAceptada(api, t, nombre);
        api.post(rutaDe("/api/obras", id, "/publicar"), {{"precio", precio}, {"departamento", "Guatemala"}}, t.jens);
        return id;
    }

    // ------------------------------------------------------------------------------------------

    void probarClientes(Contador &c, ClienteApi &api, Tokens &t) {
        std::cout << "\n-- API: carga masiva y login de clientes --\n";
        const std::string archivo = R"([
            {"dpi": "1234567890101", "nombre": "Alejandra", "password": "ale123"},
            {"dpi": "2345678901202", "nombre": "Pablo", "password": "pablo123"},
            {"dpi": "123", "nombre": "Corto", "password": "x"}])";
        c.verificar(api.enviar("POST", "/api/clientes/carga-masiva", archivo).esError(401, "SIN_SESION"),
                    "la carga de clientes sin token responde 401");
        c.verificar(api.enviar("POST", "/api/clientes/carga-masiva", archivo, t.jens).esError(403, "SIN_PERMISO"),
                    "un artista no carga clientes (403)");
        const Respuesta carga = api.enviar("POST", "/api/clientes/carga-masiva", archivo, t.admin);
        c.verificar(carga.estado == 200 && carga.datos.value("insertados", 0) == 2 &&
                    carga.datos.value("cantidadRechazados", 0) == 1,
                    "POST /api/clientes/carga-masiva inserta dos y rechaza el DPI corto");
        c.verificar(api.enviar("POST", "/api/clientes/carga-masiva", "no es json", t.admin)
                            .esError(400, "DATOS_INVALIDOS") &&
                    api.enviar("POST", "/api/clientes/carga-masiva", "", t.admin).esError(400, "DATOS_INVALIDOS"),
                    "un archivo de clientes roto o vacío responde 400");

        const Respuesta login = entrarComoCliente(api, "1234 56789 0101", "ale123");
        t.alejandra = tokenDe(login);
        c.verificar(login.estado == 200 && !t.alejandra.empty() && login.datos["usuario"].value("rol", "") == "CLIENTE" &&
                    login.datos["usuario"].value("dpi", "") == ALEJANDRA,
                    "POST /api/auth/login-cliente acepta el DPI con espacios y devuelve token y rol");
        c.verificar(login.cuerpo.find("ale123") == std::string::npos, "la respuesta nunca incluye la contraseña");
        t.pablo = tokenDe(entrarComoCliente(api, PABLO, "pablo123"));
        c.verificar(entrarComoCliente(api, ALEJANDRA, "mal").esError(401, "CREDENCIALES_INVALIDAS") &&
                    entrarComoCliente(api, "9999999999999", "mal").esError(401, "CREDENCIALES_INVALIDAS"),
                    "una contraseña incorrecta y un DPI inexistente responden 401");
        c.verificar(api.post("/api/auth/login-cliente", {{"contrasena", "ale123"}}).esError(400, "DATOS_INVALIDOS"),
                    "el login de cliente sin DPI responde 400");

        const Respuesta sesion = api.get("/api/auth/sesion", t.alejandra);
        c.verificar(sesion.estado == 200 && sesion.datos["usuario"].value("nombre", "") == "Alejandra",
                    "GET /api/auth/sesion también sirve para clientes");
        const std::string temporal = tokenDe(entrarComoCliente(api, ALEJANDRA, "ale123"));
        c.verificar(api.post("/api/auth/logout", json::object(), temporal).estado == 200 &&
                    api.get("/api/auth/sesion", temporal).esError(401, "SESION_INVALIDA") &&
                    api.get("/api/auth/sesion", t.alejandra).estado == 200,
                    "el logout de un cliente cierra solo esa sesión");
        c.verificar(api.get("/api/usuarios", t.alejandra).esError(403, "SIN_PERMISO") &&
                    api.put("/api/cuenta", {{"nombre", "X"}}, t.alejandra).esError(403, "SIN_PERMISO"),
                    "un cliente no entra a las rutas del administrador ni de los artistas (403)");

        const Respuesta lista = api.get("/api/clientes", t.admin);
        c.verificar(lista.estado == 200 && lista.datos.size() == 2 && lista.datos[0].contains("casilla") &&
                    lista.datos[0].contains("bloqueado") && lista.cuerpo.find("pablo123") == std::string::npos,
                    "GET /api/clientes lista a los clientes con su casilla y sin contraseñas");
        const Respuesta metricas = api.get("/api/clientes/metricas", t.admin);
        int repartidos = 0;
        for (const json &cantidad : metricas.datos["distribucion"]) repartidos += cantidad.get<int>();
        c.verificar(metricas.estado == 200 && metricas.datos.value("cantidad", 0) == 2 &&
                    metricas.datos.value("capacidad", 0) == 11 && metricas.datos["distribucion"].size() == 11 &&
                    repartidos == 2,
                    "GET /api/clientes/metricas trae el factor de carga y la distribución por casilla");
        c.verificar(api.get("/api/clientes", t.jens).esError(403, "SIN_PERMISO") &&
                    api.get("/api/clientes", t.alejandra).esError(403, "SIN_PERMISO") &&
                    api.get("/api/clientes/metricas", t.jens).esError(403, "SIN_PERMISO") &&
                    api.get("/api/clientes/metricas", t.alejandra).esError(403, "SIN_PERMISO"),
                    "solo el administrador ve los clientes y las métricas (403)");
    }

    void probarBloqueo(Contador &c, ClienteApi &api, Tokens &t) {
        std::cout << "\n-- API: bloqueo de clientes --\n";
        const std::string ruta = "/api/clientes/" + PABLO;
        const std::string segundaSesion = tokenDe(entrarComoCliente(api, PABLO, "pablo123"));
        c.verificar(api.post(ruta + "/bloquear", json::object(), t.jens).esError(403, "SIN_PERMISO") &&
                    api.post(ruta + "/bloquear", json::object(), t.alejandra).esError(403, "SIN_PERMISO") &&
                    api.get("/api/auth/sesion", t.pablo).estado == 200,
                    "solo el administrador bloquea, y un intento rechazado no cierra sesiones (403)");

        const Respuesta bloqueo = api.post(ruta + "/bloquear", json::object(), t.admin);
        c.verificar(bloqueo.estado == 200 && bloqueo.datos["cliente"].value("bloqueado", false) &&
                    bloqueo.datos.value("sesionesCerradas", 0) == 2,
                    "POST /api/clientes/:dpi/bloquear cierra las dos sesiones abiertas del cliente");
        c.verificar(api.get("/api/marketplace", t.pablo).esError(401, "SESION_INVALIDA") &&
                    api.get("/api/compras", segundaSesion).esError(401, "SESION_INVALIDA"),
                    "los tokens del cliente bloqueado dejan de servir");
        c.verificar(api.get("/api/auth/sesion", t.alejandra).estado == 200, "las sesiones de otros clientes siguen abiertas");
        c.verificar(entrarComoCliente(api, PABLO, "pablo123").esError(403, "CUENTA_BLOQUEADA") &&
                    entrarComoCliente(api, PABLO, "mal").esError(401, "CREDENCIALES_INVALIDAS"),
                    "el login avisa del bloqueo solo con la contraseña correcta");
        c.verificar(api.get("/api/clientes/metricas", t.admin).datos.value("bloqueados", 0) == 1,
                    "las métricas cuentan al cliente bloqueado");
        c.verificar(api.post(ruta + "/bloquear", json::object(), t.admin).datos.value("sesionesCerradas", -1) == 0,
                    "bloquear dos veces no es un error");

        c.verificar(api.post(ruta + "/desbloquear", json::object(), t.jens).esError(403, "SIN_PERMISO"),
                    "un artista no desbloquea clientes (403)");
        const Respuesta desbloqueo = api.post(ruta + "/desbloquear", json::object(), t.admin);
        t.pablo = tokenDe(entrarComoCliente(api, PABLO, "pablo123"));
        c.verificar(desbloqueo.estado == 200 && !desbloqueo.datos["cliente"].value("bloqueado", true) && !t.pablo.empty(),
                    "al desbloquearlo el cliente vuelve a entrar");
        c.verificar(api.post("/api/clientes/9999999999999/bloquear", json::object(), t.admin).esError(404, "NO_ENCONTRADO") &&
                    api.post("/api/clientes/abc/desbloquear", json::object(), t.admin).esError(404, "NO_ENCONTRADO"),
                    "bloquear o desbloquear un DPI que no existe responde 404");
    }

    void probarRedVial(Contador &c, ClienteApi &api, const Tokens &t) {
        std::cout << "\n-- API: red vial --\n";
        const std::string archivo = "Guatemala, Petén, 500\r\nGuatemala, Sololá, 125\r\nIzabal, Guatemala, 290\r\n"
                                    "Petén, Izabal, -5\r\n";
        c.verificar(api.enviar("POST", "/api/rutas/carga-masiva", archivo, t.jens).esError(403, "SIN_PERMISO") &&
                    api.enviar("POST", "/api/rutas/carga-masiva", archivo, t.alejandra).esError(403, "SIN_PERMISO"),
                    "solo el administrador carga rutas (403)");
        const Respuesta carga = api.enviar("POST", "/api/rutas/carga-masiva", archivo, t.admin);
        c.verificar(carga.estado == 200 && carga.datos.value("insertados", 0) == 3 &&
                    carga.datos["rechazados"].size() == 1 && carga.datos["rechazados"][0].value("linea", 0) == 4,
                    "POST /api/rutas/carga-masiva inserta tres rutas y reporta la línea con distancia negativa");
        c.verificar(api.enviar("POST", "/api/rutas/carga-masiva", "", t.admin).esError(400, "DATOS_INVALIDOS"),
                    "un archivo de rutas vacío responde 400");
        const Respuesta ansi = api.enviar("POST", "/api/rutas/carga-masiva", "Sacatep\xE9quez, Guatemala, 45", t.admin);
        const json departamentos = json::array({"Guatemala", "Petén", "Sololá", "Izabal", "Sacatepéquez"});
        c.verificar(ansi.datos.value("insertados", 0) == 1 &&
                    api.get("/api/departamentos", t.admin).datos == departamentos,
                    "un archivo ANSI llega sin dañar las tildes");
        c.verificar(api.get("/api/departamentos", t.jens).datos == departamentos &&
                    api.get("/api/departamentos", t.alejandra).datos == departamentos,
                    "GET /api/departamentos sirve al artista y al cliente");
        c.verificar(api.get("/api/departamentos").esError(401, "SIN_SESION"),
                    "GET /api/departamentos sin token responde 401");

        const json manual = {{"origen", "solola"}, {"destino", "PETÉN"}, {"distancia", 300.5}};
        c.verificar(api.post("/api/rutas", manual, t.jens).esError(403, "SIN_PERMISO") &&
                    api.post("/api/rutas", manual, t.alejandra).esError(403, "SIN_PERMISO"),
                    "solo el administrador registra rutas (403)");
        const Respuesta nueva = api.post("/api/rutas", manual, t.admin);
        c.verificar(nueva.estado == 201 && nueva.datos.value("nueva", false) &&
                    nueva.datos.value("origen", "") == "Sololá" && nueva.datos.value("destino", "") == "Petén" &&
                    nueva.datos.value("distanciaMetros", 0) == 300500,
                    "POST /api/rutas registra la ruta con los nombres de la red y la distancia exacta");
        const Respuesta repetida = api.post("/api/rutas", {{"origen", "Sololá"}, {"destino", "Petén"},
                                                           {"distancia", "300"}}, t.admin);
        c.verificar(repetida.estado == 200 && !repetida.datos.value("nueva", true) &&
                    repetida.datos.value("distanciaTexto", "") == "300 km",
                    "repetir una ruta responde 200 y actualiza su distancia, que también puede venir como texto");
        for (const json &distancia : {json(0), json(-5), json("doce"), json(true), json(nullptr)}) {
            c.verificar(api.post("/api/rutas", {{"origen", "Petén"}, {"destino", "Jalapa"}, {"distancia", distancia}},
                                 t.admin).esError(400, "DATOS_INVALIDOS"),
                        "una distancia " + distancia.dump() + " responde 400");
        }
        c.verificar(api.post("/api/rutas", {{"origen", "Petén"}, {"destino", "peten"}, {"distancia", 5}}, t.admin)
                            .esError(400, "DATOS_INVALIDOS") &&
                    api.post("/api/rutas", {{"destino", "Petén"}, {"distancia", 5}}, t.admin)
                            .esError(400, "DATOS_INVALIDOS"),
                    "una ruta al mismo departamento o sin origen responde 400");
        c.verificar(api.get("/api/departamentos", t.admin).datos == departamentos,
                    "las rutas rechazadas no crean departamentos");
    }

    void probarPublicarYCatalogo(Contador &c, ClienteApi &api, const Tokens &t) {
        std::cout << "\n-- API: publicar y catálogo --\n";
        const int cara = obraAceptada(api, t, "Volcán");
        const std::string publicar = rutaDe("/api/obras", cara, "/publicar");
        const json datos = {{"precio", 19.99}, {"departamento", "guatemala"}};
        c.verificar(api.post(publicar, datos, t.valeria).esError(403, "SIN_PERMISO") &&
                    api.post(publicar, datos, t.admin).esError(403, "SIN_PERMISO") &&
                    api.post(publicar, datos, t.alejandra).esError(403, "SIN_PERMISO"),
                    "solo el dueño publica su obra (403)");
        for (const json &precio : {json(0), json(-1), json(1.999), json("caro"), json(nullptr)}) {
            c.verificar(api.post(publicar, {{"precio", precio}, {"departamento", "Guatemala"}}, t.jens)
                            .esError(400, "DATOS_INVALIDOS"),
                        "un precio " + precio.dump() + " responde 400");
        }
        c.verificar(api.post(publicar, {{"precio", 5}, {"departamento", "Jalapa"}}, t.jens)
                            .esError(400, "DATOS_INVALIDOS") &&
                    api.post(publicar, {{"precio", 5}}, t.jens).esError(400, "DATOS_INVALIDOS"),
                    "un departamento fuera de la red vial o sin indicar responde 400");
        const Respuesta publicada = api.post(publicar, datos, t.jens);
        c.verificar(publicada.estado == 200 && publicada.datos.value("situacion", "") == "EN_VENTA" &&
                    publicada.datos.value("precioCentavos", 0) == 1999 &&
                    publicada.datos.value("departamentoOrigen", "") == "Guatemala",
                    "POST /api/obras/:id/publicar la pone en venta en Q19.99 exactos");
        c.verificar(api.post(publicar, datos, t.jens).esError(409, "CONFLICTO"), "publicarla otra vez responde 409");
        c.verificar(api.post("/api/obras/999/publicar", datos, t.jens).esError(404, "NO_ENCONTRADO"),
                    "publicar una obra que no existe responde 404");

        const int barata = obraEnVenta(api, t, "Barata", "5.50");
        const int privada = obraAceptada(api, t, "Privada");
        const Respuesta todo = api.get("/api/marketplace", t.alejandra);
        c.verificar(todo.estado == 200 && todo.datos.size() == 2 && todo.datos[0].value("id", 0) == barata &&
                    todo.datos[1].value("id", 0) == cara,
                    "GET /api/marketplace trae el catálogo de menor a mayor precio");
        c.verificar(api.get("/api/marketplace", t.admin).datos == todo.datos &&
                    api.get("/api/marketplace", t.jens).datos == todo.datos,
                    "el administrador y los artistas ven el mismo catálogo");
        c.verificar(api.get("/api/marketplace").esError(401, "SIN_SESION"), "el catálogo sin token responde 401");
        c.verificar(api.get("/api/marketplace?minimo=5.50&maximo=10", t.alejandra).datos.size() == 1 &&
                    api.get("/api/marketplace?minimo=5.51", t.alejandra).datos.size() == 1 &&
                    api.get("/api/marketplace?maximo=19.99", t.alejandra).datos.size() == 2 &&
                    api.get("/api/marketplace?minimo=0&maximo=", t.alejandra).datos.size() == 2,
                    "el rango va en quetzales, incluye los extremos y cada límite es opcional");
        c.verificar(api.get("/api/marketplace?minimo=10&maximo=5", t.alejandra).esError(400, "DATOS_INVALIDOS") &&
                    api.get("/api/marketplace?minimo=-1", t.alejandra).esError(400, "DATOS_INVALIDOS") &&
                    api.get("/api/marketplace?maximo=abc", t.alejandra).esError(400, "DATOS_INVALIDOS"),
                    "un rango al revés, negativo o con letras responde 400");

        c.verificar(api.get(rutaDe("/api/marketplace", cara), t.alejandra).datos["lienzo"].size() == 1 &&
                    api.get(rutaDe("/api/marketplace", cara), t.valeria).datos["lienzo"].size() == 1 &&
                    api.get(rutaDe("/api/marketplace", cara), t.admin).datos["lienzo"].size() == 1,
                    "GET /api/marketplace/:id trae el lienzo para cualquier cuenta");
        c.verificar(api.get(rutaDe("/api/marketplace", privada), t.alejandra).esError(403, "SIN_PERMISO") &&
                    api.get(rutaDe("/api/marketplace", privada), t.valeria).esError(403, "SIN_PERMISO"),
                    "una obra sin publicar no se ve (403)");
        c.verificar(api.get("/api/marketplace/abc", t.alejandra).esError(400, "DATOS_INVALIDOS") &&
                    api.get("/api/marketplace/999", t.alejandra).esError(404, "NO_ENCONTRADO"),
                    "un id con letras responde 400 y uno que no existe, 404");
    }

    void probarCompra(Contador &c, ClienteApi &api, const Tokens &t) {
        std::cout << "\n-- API: cotizar, comprar y retirar --\n";
        const int obra = obraEnVenta(api, t, "Lago", 40);
        const std::string envio = rutaDe("/api/marketplace", obra, "/envio");
        const std::string comprar = rutaDe("/api/marketplace", obra, "/comprar");
        const json destino = {{"destino", "peten"}};

        c.verificar(api.get(envio + "?destino=peten", t.jens).esError(403, "SIN_PERMISO") &&
                    api.post(comprar, destino, t.admin).esError(403, "SIN_PERMISO") &&
                    api.get("/api/compras", t.jens).esError(403, "SIN_PERMISO"),
                    "cotizar, comprar y ver compras es solo para clientes (403)");
        const Respuesta cotizacion = api.get(envio + "?destino=Pet%C3%A9n", t.alejandra);
        c.verificar(cotizacion.estado == 200 && cotizacion.datos.value("distanciaMetros", 0) == 425000 &&
                    cotizacion.datos["paradas"].size() == 3,
                    "GET /api/marketplace/:id/envio elige la ruta por Sololá, más corta que la directa");
        c.verificar(api.get(envio, t.alejandra).esError(400, "DATOS_INVALIDOS") &&
                    api.get(envio + "?destino=Jalapa", t.alejandra).esError(400, "DATOS_INVALIDOS") &&
                    api.post(comprar, json::object(), t.alejandra).esError(400, "DATOS_INVALIDOS"),
                    "sin destino, o con uno fuera de la red, responde 400");
        c.verificar(api.get(envio + "?destino=Izabal", t.alejandra).esError(409, "FUERA_DE_COBERTURA") &&
                    api.post(comprar, {{"destino", "Izabal"}}, t.alejandra).esError(409, "FUERA_DE_COBERTURA"),
                    "un destino sin ruta responde 409 FUERA_DE_COBERTURA");
        c.verificar(api.get("/api/compras", t.alejandra).datos == json::array() &&
                    api.get("/api/marketplace?minimo=40&maximo=40", t.alejandra).datos.size() == 1,
                    "después de los rechazos la obra sigue en venta y no hay compras");

        const Respuesta compra = api.post(comprar, destino, t.alejandra);
        const int idCompra = compra.datos.value("id", -1);
        c.verificar(compra.estado == 201 && compra.datos.value("precioTexto", "") == "Q40.00" &&
                    compra.datos["ruta"].value("destino", "") == "Petén",
                    "POST /api/marketplace/:id/comprar responde 201 con la compra y su ruta");
        c.verificar(api.post(comprar, destino, t.pablo).esError(409, "CONFLICTO") &&
                    api.post("/api/marketplace/999/comprar", destino, t.pablo).esError(404, "NO_ENCONTRADO"),
                    "una obra vendida responde 409 y una que no existe, 404");
        c.verificar(api.get("/api/marketplace?minimo=40&maximo=40", t.alejandra).datos.empty(),
                    "la obra vendida sale del catálogo");
        c.verificar(api.get("/api/compras", t.alejandra).datos.size() == 1 &&
                    api.get("/api/compras", t.pablo).datos.empty(),
                    "GET /api/compras trae solo las compras de quien pregunta");
        c.verificar(api.get(rutaDe("/api/marketplace", obra), t.alejandra).estado == 200 &&
                    api.get(rutaDe("/api/marketplace", obra), t.pablo).esError(403, "SIN_PERMISO"),
                    "quien compró sigue viendo la obra; los demás clientes no");
        c.verificar(api.get("/api/recorridos/avl/in", t.admin).cuerpo.find("de Jens a Alejandra") != std::string::npos,
                    "la bitácora registra la venta de Jens a Alejandra");

        const int retirada = obraEnVenta(api, t, "Retirada", 77);
        const std::string rutaRetirada = rutaDe("/api/marketplace", retirada);
        c.verificar(api.borrar(rutaRetirada, t.jens).esError(403, "SIN_PERMISO") &&
                    api.borrar(rutaRetirada, t.alejandra).esError(403, "SIN_PERMISO"),
                    "solo el administrador retira publicaciones (403)");
        const Respuesta retiro = api.borrar(rutaRetirada, t.admin);
        c.verificar(retiro.estado == 200 && retiro.datos["bitacora"]["ultimoEvento"].value("tipo", "") == "ELIMINADA" &&
                    retiro.datos["bitacora"]["ultimoEvento"].value("texto", "") == "El admin ha eliminado la obra",
                    "DELETE /api/marketplace/:id la retira y devuelve el evento de la bitácora");
        c.verificar(api.borrar(rutaRetirada, t.admin).esError(409, "CONFLICTO") &&
                    api.borrar("/api/marketplace/abc", t.admin).esError(400, "DATOS_INVALIDOS") &&
                    api.post(rutaDe("/api/obras", retirada, "/publicar"),
                             {{"precio", 5}, {"departamento", "Petén"}}, t.jens).esError(409, "CONFLICTO"),
                    "no se retira dos veces ni se vuelve a publicar");

        std::cout << "\n-- API: reportes de la Fase 2 --\n";
        const std::string reporteCompra = rutaDe("/api/reportes/compra", idCompra);
        const std::string reportes[] = {"/api/reportes/arbol-b", "/api/reportes/tabla-hash", "/api/reportes/red-vial"};
        for (const std::string &ruta : reportes) {
            c.verificar(api.get(ruta, t.jens).esError(403, "SIN_PERMISO") &&
                        api.get(ruta, t.alejandra).esError(403, "SIN_PERMISO"),
                        "GET " + ruta + " es solo del administrador (403)");
        }
        c.verificar(api.get(reporteCompra, t.admin).esError(403, "SIN_PERMISO") &&
                    api.get(reporteCompra, t.pablo).esError(404, "NO_ENCONTRADO") &&
                    api.get("/api/reportes/compra/abc", t.alejandra).esError(400, "DATOS_INVALIDOS"),
                    "la ruta de una compra solo la ve quien compró");
        if (!GeneradorGraphviz::graphvizDisponible()) {
            std::cout << "  [AVISO] Graphviz no está instalado: no probamos los reportes SVG de la Fase 2\n";
            return;
        }
        for (const std::string &ruta : reportes) {
            c.verificar(esSvg(api.get(ruta, t.admin)), "GET " + ruta + " devuelve un SVG");
        }
        c.verificar(esSvg(api.get(reporteCompra, t.alejandra)), "GET /api/reportes/compra/:id dibuja la ruta del envío");
        c.verificar(!api.get(reporteCompra + "?formato=json", t.alejandra).datos.value("rutaDot", "").empty(),
                    "los reportes nuevos también aceptan ?formato=json");
    }
}

void probarApiMarketplace(Contador &contador) {
    std::cout << "\n===== Fase 2.7: API de clientes, red vial y Marketplace =====\n";

    ServidorApi servidor("127.0.0.1", 0);
    std::thread hilo([&servidor] { servidor.iniciar(); });
    servidor.esperarListo();

    {
        ClienteApi api(servidor.obtenerPuerto());
        Tokens tokens;
        tokens.admin = tokenDe(api.post("/api/auth/login", {{"correo", "pixeladmin@pixelart.org"},
                                                            {"contrasena", "VD2026"}}));
        // Jens recibe el id 1 y Valeria el 2.
        tokens.jens = tokenDe(api.post("/api/auth/registro", {{"nombre", "Jens"}, {"correo", "jens@pixel.com"},
                                                              {"contrasena", "jens123"}}));
        tokens.valeria = tokenDe(api.post("/api/auth/registro", {{"nombre", "Valeria"}, {"correo", "valeria@pixel.com"},
                                                                 {"contrasena", "vale123"}}));

        probarClientes(contador, api, tokens);
        probarBloqueo(contador, api, tokens);
        probarRedVial(contador, api, tokens);
        probarPublicarYCatalogo(contador, api, tokens);
        probarCompra(contador, api, tokens);
    }

    servidor.detener();
    hilo.join();
}

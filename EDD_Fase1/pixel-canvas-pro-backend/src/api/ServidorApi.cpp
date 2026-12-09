#include "api/ServidorApi.h"

#include <utility>

#include <json.hpp>

using json = nlohmann::json;

namespace {
    // Orígenes desde los que aceptamos peticiones del navegador: el servidor de desarrollo de Angular.
    // Incluimos las dos formas de escribir la dirección local porque el navegador las trata como orígenes distintos.
    const char *const ORIGENES_PERMITIDOS[] = {
        "http://localhost:4200",
        "http://127.0.0.1:4200",
    };

    bool esOrigenPermitido(const std::string &origen) {
        for (const char *permitido : ORIGENES_PERMITIDOS) {
            if (origen == permitido) {
                return true;
            }
        }
        return false;
    }

    // Escribimos siempre las respuestas JSON con el mismo tipo de contenido y codificación.
    void responderJson(httplib::Response &respuesta, const json &cuerpo, int estado = 200) {
        respuesta.status = estado;
        respuesta.set_content(cuerpo.dump(), "application/json; charset=utf-8");
    }
}

ServidorApi::ServidorApi(std::string host, int puerto)
    : host(std::move(host)), puerto(puerto) {
    configurarCors();
    configurarErrores();
    registrarRutas();
}

bool ServidorApi::iniciar() {
    return servidor.listen(host, puerto);
}

void ServidorApi::detener() {
    servidor.stop();
}

const std::string &ServidorApi::obtenerHost() const {
    return host;
}

int ServidorApi::obtenerPuerto() const {
    return puerto;
}

void ServidorApi::configurarCors() {
    // Después de cada ruta agregamos las cabeceras CORS, pero solo si el origen es uno de los permitidos.
    servidor.set_post_routing_handler([](const httplib::Request &peticion, httplib::Response &respuesta) {
        const std::string origen = peticion.get_header_value("Origin");
        if (!esOrigenPermitido(origen)) {
            return;
        }
        respuesta.set_header("Access-Control-Allow-Origin", origen);
        respuesta.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
        respuesta.set_header("Access-Control-Allow-Headers", "Content-Type, Authorization");
        respuesta.set_header("Access-Control-Max-Age", "600");
        // Avisamos a cachés intermedias que la respuesta cambia según el origen.
        respuesta.set_header("Vary", "Origin");
    });

    // El navegador manda una petición OPTIONS (preflight) antes de un POST/PUT/DELETE con JSON.
    // Respondemos 204 sin cuerpo; las cabeceras CORS las agrega el manejador de arriba.
    servidor.Options(R"(/api/.*)", [](const httplib::Request &, httplib::Response &respuesta) {
        respuesta.status = 204;
    });
}

void ServidorApi::configurarErrores() {
    // Si ninguna ruta coincide o una ruta devuelve un error sin cuerpo,
    // respondemos con nuestro formato estándar { "error": "..." }.
    servidor.set_error_handler([](const httplib::Request &peticion, httplib::Response &respuesta) {
        if (!respuesta.body.empty()) {
            return;
        }
        std::string mensaje = "Error " + std::to_string(respuesta.status);
        if (respuesta.status == 404) {
            mensaje = "No existe la ruta " + peticion.method + " " + peticion.path;
        }
        responderJson(respuesta, json{{"error", mensaje}}, respuesta.status);
    });

    // Si una ruta lanza una excepción, la convertimos en un 500 en lugar de tumbar el servidor.
    servidor.set_exception_handler([](const httplib::Request &, httplib::Response &respuesta,
                                      const std::exception_ptr &excepcion) {
        std::string mensaje = "Error interno del servidor";
        try {
            std::rethrow_exception(excepcion);
        } catch (const std::exception &e) {
            mensaje += std::string(": ") + e.what();
        } catch (...) {
        }
        responderJson(respuesta, json{{"error", mensaje}}, 500);
    });
}

void ServidorApi::registrarRutas() {
    servidor.Get("/api/salud", manejarSalud);
    // En la Fase 7 registraremos aquí el resto de rutas de la API.
}

void ServidorApi::manejarSalud(const httplib::Request &, httplib::Response &respuesta) {
    responderJson(respuesta, json{
        {"estado", "ok"},
        {"servicio", "PixelCanvas Pro"},
        {"version", "0.1.0"},
    });
}

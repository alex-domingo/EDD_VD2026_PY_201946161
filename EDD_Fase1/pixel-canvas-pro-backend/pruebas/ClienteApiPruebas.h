#ifndef PIXEL_CANVAS_PRO_CLIENTE_API_PRUEBAS_H
#define PIXEL_CANVAS_PRO_CLIENTE_API_PRUEBAS_H

// Cliente HTTP pequeño para las pruebas de la API. Lo compartimos entre las pruebas de la Fase 7
// (PruebasServidorApi.cpp) y las pruebas integrales de la Fase 11 (PruebasIntegrales.cpp).

#include <string>

#include <httplib.h>
#include <json.hpp>

namespace pruebas_api {
using json = nlohmann::json;

// Lo que nos interesa de cada respuesta. Si la conexión falla, estado queda en 0.
struct Respuesta {
    int estado = 0;
    std::string cuerpo;
    json datos;
    httplib::Headers cabeceras;

    std::string cabecera(const std::string &nombre) const {
        const auto encontrada = cabeceras.find(nombre);
        return encontrada == cabeceras.end() ? "" : encontrada->second;
    }

    // Errores con el formato { "error": "...", "tipo": "..." }.
    bool esError(int estadoEsperado, const std::string &tipoEsperado) const {
        return estado == estadoEsperado && datos.is_object() && datos.contains("error") &&
               datos.value("tipo", "") == tipoEsperado;
    }
};

// Cliente pequeño que arma la petición con el token y el JSON.
class ClienteApi {
public:
    explicit ClienteApi(int puerto) : cliente("127.0.0.1", puerto) {
    }

    Respuesta enviar(const std::string &metodo, const std::string &ruta, const std::string &cuerpo = "",
                     const std::string &token = "", const httplib::Headers &extra = {}) {
        httplib::Request peticion;
        peticion.method = metodo;
        peticion.path = ruta;
        peticion.headers = extra;
        if (!token.empty()) {
            peticion.set_header("Authorization", "Bearer " + token);
        }
        if (!cuerpo.empty()) {
            peticion.body = cuerpo;
            peticion.set_header("Content-Type", "application/json");
        }

        Respuesta respuesta;
        const httplib::Result resultado = cliente.send(peticion);
        if (!resultado) {
            return respuesta;
        }
        respuesta.estado = resultado->status;
        respuesta.cuerpo = resultado->body;
        respuesta.cabeceras = resultado->headers;
        respuesta.datos = json::parse(resultado->body, nullptr, false);
        return respuesta;
    }

    Respuesta get(const std::string &ruta, const std::string &token = "") {
        return enviar("GET", ruta, "", token);
    }

    Respuesta post(const std::string &ruta, const json &cuerpo, const std::string &token = "") {
        return enviar("POST", ruta, cuerpo.dump(), token);
    }

    Respuesta put(const std::string &ruta, const json &cuerpo, const std::string &token = "") {
        return enviar("PUT", ruta, cuerpo.dump(), token);
    }

    Respuesta borrar(const std::string &ruta, const std::string &token = "") {
        return enviar("DELETE", ruta, "", token);
    }

private:
    httplib::Client cliente;
};

inline std::string tokenDe(const Respuesta &respuesta) {
    return respuesta.datos.is_object() ? respuesta.datos.value("token", "") : "";
}
} // namespace pruebas_api

#endif // PIXEL_CANVAS_PRO_CLIENTE_API_PRUEBAS_H

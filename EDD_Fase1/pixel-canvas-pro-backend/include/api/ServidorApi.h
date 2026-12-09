#ifndef PIXEL_CANVAS_PRO_SERVIDOR_API_H
#define PIXEL_CANVAS_PRO_SERVIDOR_API_H

#include <string>

#include <httplib.h>

// Encapsulamos aquí todo lo relacionado con HTTP: el servidor, las rutas y las cabeceras CORS.
// El resto del sistema no necesita saber que existe cpp-httplib.
class ServidorApi {
public:
    ServidorApi(std::string host, int puerto);

    // Bloqueamos el hilo actual mientras el servidor atiende peticiones.
    // Devolvemos false si no pudimos abrir el puerto (por ejemplo, si ya está ocupado).
    bool iniciar();

    // Detenemos el servidor desde otro hilo (lo usaremos en pruebas o al cerrar).
    void detener();

    const std::string &obtenerHost() const;
    int obtenerPuerto() const;

private:
    httplib::Server servidor;
    std::string host;
    int puerto;

    void configurarCors();
    void configurarErrores();
    void registrarRutas();

    // Ruta de diagnóstico: nos dice si el backend está vivo.
    static void manejarSalud(const httplib::Request &peticion, httplib::Response &respuesta);
};

#endif // PIXEL_CANVAS_PRO_SERVIDOR_API_H

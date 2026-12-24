#ifndef PIXEL_CANVAS_PRO_SERVIDOR_API_H
#define PIXEL_CANVAS_PRO_SERVIDOR_API_H

#include <atomic>
#include <functional>
#include <mutex>
#include <string>

#include <httplib.h>

#include "api/GestorSesiones.h"
#include "servicios/SistemaPixelCanvas.h"

// ---------------------------------------------------------------------------------------------
// API REST de PixelCanvas Pro.
//
// Encapsulamos aquí todo lo relacionado con HTTP: el servidor, las rutas, las sesiones y las
// cabeceras CORS. Cada ruta solo traduce la petición a una llamada de SistemaPixelCanvas y su
// resultado (o su ErrorSistema) a una respuesta JSON; las reglas de negocio viven en el sistema.
//
//   Angular ──HTTP──> ServidorApi ──(id o DPI del token)──> SistemaPixelCanvas ──> estructuras
//
// Cada token guarda el rol de su dueño. Los administradores y artistas entran con su correo y los
// clientes con su DPI, así que hay un envoltorio para las rutas de cada grupo y otro para las que
// sirven a cualquier cuenta.
//
// cpp-httplib atiende cada petición en un hilo distinto y nuestras estructuras no son seguras
// entre hilos, así que todas las rutas toman el mismo mutex antes de tocar el sistema.
// ---------------------------------------------------------------------------------------------
class ServidorApi {
public:
    // Tamaño máximo del cuerpo de una petición. Un lienzo JSON de ~30 MB debe entrar con holgura
    // (Angular lo reenvía sin espacios, así que llega aún más liviano). Más grande respondemos 413.
    static constexpr std::size_t TAMANO_MAXIMO_PETICION = 64 * 1024 * 1024;

    // Con puerto 0 pedimos al sistema operativo un puerto libre (lo usan las pruebas).
    ServidorApi(std::string host, int puerto);

    // Las rutas guardan "this": no permitimos copiar ni mover el servidor.
    ServidorApi(const ServidorApi &) = delete;
    ServidorApi &operator=(const ServidorApi &) = delete;

    // Bloqueamos el hilo actual mientras el servidor atiende peticiones.
    // Devolvemos false si no pudimos abrir el puerto (por ejemplo, si ya está ocupado).
    bool iniciar();

    // Detenemos el servidor desde otro hilo (lo usamos en las pruebas o al cerrar).
    void detener();

    // Esperamos a que el servidor esté escuchando (cuando lo iniciamos en otro hilo).
    void esperarListo() const;

    const std::string &obtenerHost() const;
    // Si pedimos el puerto 0, después de esperarListo() aquí tenemos el puerto real.
    int obtenerPuerto() const;

    // Acceso al sistema ANTES de iniciar el servidor, para precargar el escenario de prueba
    // (main.cpp con --datos-prueba y las pruebas integrales). Una vez iniciado, solo las rutas
    // tocan el sistema, siempre con el mutex tomado.
    SistemaPixelCanvas &sistemaParaPrecarga();

private:
    // Declaramos el sistema y las sesiones antes que el servidor para que se destruyan después:
    // así ninguna ruta en curso usa un sistema ya liberado.
    SistemaPixelCanvas sistema;
    GestorSesiones sesiones;
    std::mutex candado;

    httplib::Server servidor;
    std::string host;
    std::atomic<int> puerto;

    // Ruta que no necesita sesión (salud, login, registro).
    using ManejadorPublico = std::function<void(const httplib::Request &, httplib::Response &)>;
    // Ruta del administrador y los artistas: recibe al usuario dueño del token.
    using ManejadorProtegido =
        std::function<void(const httplib::Request &, httplib::Response &, const Usuario &)>;
    // Ruta de los clientes: recibe al cliente dueño del token.
    using ManejadorCliente =
        std::function<void(const httplib::Request &, httplib::Response &, const Cliente &)>;
    // Ruta para cualquier cuenta con sesión: recibe la sesión, que dice el rol y la clave.
    using ManejadorConSesion =
        std::function<void(const httplib::Request &, httplib::Response &, const NodoSesion &)>;

    // Envolvemos cada ruta para tomar el mutex y traducir las excepciones a códigos HTTP.
    httplib::Server::Handler publica(ManejadorPublico manejador);
    // Además validamos el token de "Authorization: Bearer ..." y respondemos 401 si falta o no existe.
    httplib::Server::Handler conSesion(ManejadorConSesion manejador);
    // Y además revisamos el rol: respondemos 403 si la ruta es de otro grupo de cuentas.
    httplib::Server::Handler protegida(ManejadorProtegido manejador);
    httplib::Server::Handler soloCliente(ManejadorCliente manejador);

    // Datos de la cuenta dueña de una sesión: { "rol": "ADMIN" | "ARTISTA" | "CLIENTE", ... }.
    std::string cuentaJson(const NodoSesion &sesion) const;

    void configurarCors();
    void configurarErrores();

    // Registramos las rutas por grupos, en el mismo orden que la tabla del plan.
    void registrarRutasSesion();
    void registrarRutasUsuarios();
    void registrarRutasObras();
    void registrarRutasReportes();
    // Rutas de la Fase 2.
    void registrarRutasClientes();
    void registrarRutasRedVial();
    void registrarRutasMarketplace();
};

#endif // PIXEL_CANVAS_PRO_SERVIDOR_API_H

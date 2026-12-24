#include "api/ServidorApi.h"

#include <cctype>
#include <climits>
#include <exception>
#include <stdexcept>
#include <utility>

#include <json.hpp>

#include "graphviz/GeneradorGraphviz.h"

namespace {
    using json = nlohmann::json;
    using json_ordenado = nlohmann::ordered_json;

    const char *const VERSION_API = "2.7.0";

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

    // ----- Respuestas -----

    // Escribimos siempre las respuestas JSON con el mismo tipo de contenido y codificación.
    void responderJson(httplib::Response &respuesta, const json_ordenado &cuerpo, int estado = 200) {
        respuesta.status = estado;
        respuesta.set_content(cuerpo.dump(2), "application/json; charset=utf-8");
    }

    // El sistema ya nos entrega varios resultados como texto JSON: los mandamos tal cual.
    void responderTextoJson(httplib::Response &respuesta, const std::string &textoJson, int estado = 200) {
        respuesta.status = estado;
        respuesta.set_content(textoJson, "application/json; charset=utf-8");
    }

    // Formato único de error de la API: { "error": "mensaje para la interfaz", "tipo": "CLAVE" }.
    void responderError(httplib::Response &respuesta, int estado, const std::string &tipo,
                        const std::string &mensaje) {
        responderJson(respuesta, json_ordenado{{"error", mensaje}, {"tipo", tipo}}, estado);
    }

    // Traducimos el tipo de ErrorSistema al código HTTP, como dejamos previsto en la Fase 6.
    int codigoHttp(TipoError tipo) {
        switch (tipo) {
            case TipoError::DatosInvalidos: return 400;
            case TipoError::CredencialesInvalidas: return 401;
            case TipoError::SinPermiso: return 403;
            case TipoError::CuentaBloqueada: return 403;
            case TipoError::NoEncontrado: return 404;
            case TipoError::Conflicto: return 409;
            case TipoError::FueraDeCobertura: return 409;
        }
        return 500;
    }

    // Ejecutamos la ruta y convertimos cualquier excepción en una respuesta de error.
    template <typename Funcion>
    void ejecutarSeguro(httplib::Response &respuesta, Funcion funcion) {
        try {
            funcion();
        } catch (const ErrorSistema &error) {
            responderError(respuesta, codigoHttp(error.tipo()), tipoErrorAClave(error.tipo()), error.what());
        } catch (const json::exception &error) {
            // Un campo con un tipo inesperado (por ejemplo, "fila": "tres").
            responderError(respuesta, 400, "DATOS_INVALIDOS", std::string("JSON con datos inválidos: ") + error.what());
        } catch (const std::invalid_argument &error) {
            // Claves de estado o de recorrido que no existen, colores mal escritos...
            responderError(respuesta, 400, "DATOS_INVALIDOS", error.what());
        } catch (const std::exception &error) {
            // Por ejemplo, Graphviz no está instalado o no pudimos escribir un reporte.
            responderError(respuesta, 500, "ERROR_INTERNO", error.what());
        }
    }

    // ----- Lectura de la petición -----

    ErrorSistema datosInvalidos(const std::string &mensaje) {
        return ErrorSistema(TipoError::DatosInvalidos, mensaje);
    }

    // Interpretamos el cuerpo como JSON. Lanzamos DatosInvalidos si está vacío o mal escrito.
    json leerCuerpo(const httplib::Request &peticion) {
        if (peticion.body.empty()) {
            throw datosInvalidos("El cuerpo de la petición está vacío; enviamos un JSON");
        }
        try {
            return json::parse(peticion.body);
        } catch (const json::parse_error &) {
            throw datosInvalidos("El cuerpo de la petición no es un JSON válido");
        }
    }

    // Igual que leerCuerpo, pero exigimos un objeto { ... }.
    json leerObjeto(const httplib::Request &peticion) {
        json cuerpo = leerCuerpo(peticion);
        if (!cuerpo.is_object()) {
            throw datosInvalidos("El cuerpo de la petición debe ser un objeto JSON { ... }");
        }
        return cuerpo;
    }

    bool tieneCampo(const json &cuerpo, const char *campo) {
        return cuerpo.contains(campo) && !cuerpo[campo].is_null();
    }

    // Leemos un campo de texto. Si no es requerido y falta, devolvemos "".
    std::string textoDe(const json &cuerpo, const char *campo, bool requerido = true) {
        if (!tieneCampo(cuerpo, campo)) {
            if (requerido) {
                throw datosInvalidos(std::string("Falta el campo \"") + campo + "\"");
            }
            return "";
        }
        if (!cuerpo[campo].is_string()) {
            throw datosInvalidos(std::string("El campo \"") + campo + "\" debe ser texto");
        }
        return cuerpo[campo].get<std::string>();
    }

    // Leemos un campo entero. Si falta y no es requerido, devolvemos el valor predeterminado.
    int enteroDe(const json &cuerpo, const char *campo, bool requerido, int predeterminado = 0) {
        if (!tieneCampo(cuerpo, campo)) {
            if (requerido) {
                throw datosInvalidos(std::string("Falta el campo \"") + campo + "\"");
            }
            return predeterminado;
        }
        const json &valor = cuerpo[campo];
        if (!valor.is_number_integer() || valor.get<long long>() < INT_MIN || valor.get<long long>() > INT_MAX) {
            throw datosInvalidos(std::string("El campo \"") + campo + "\" debe ser un número entero");
        }
        return valor.get<int>();
    }

    // Convertimos un texto de la ruta o de la consulta en entero, sin aceptar basura como "12abc".
    int enteroDeTexto(const std::string &texto, const std::string &nombre) {
        std::size_t inicio = (!texto.empty() && texto[0] == '-') ? 1 : 0;
        bool valido = texto.size() > inicio && texto.size() <= 11;
        for (std::size_t i = inicio; valido && i < texto.size(); ++i) {
            valido = std::isdigit(static_cast<unsigned char>(texto[i])) != 0;
        }
        if (valido) {
            const long long valor = std::stoll(texto);
            if (valor >= INT_MIN && valor <= INT_MAX) {
                return static_cast<int>(valor);
            }
        }
        throw datosInvalidos("El valor \"" + texto + "\" de " + nombre + " no es un número entero válido");
    }

    // Parámetro de la ruta, por ejemplo el :id de /api/obras/:id.
    int enteroDeRuta(const httplib::Request &peticion, const std::string &nombre) {
        return enteroDeTexto(peticion.path_params.at(nombre), "\"" + nombre + "\" en la ruta");
    }

    // Parámetro obligatorio de la consulta, por ejemplo ?fila=3.
    int enteroDeConsulta(const httplib::Request &peticion, const std::string &nombre) {
        if (!peticion.has_param(nombre)) {
            throw datosInvalidos("Falta el parámetro \"" + nombre + "\" en la consulta");
        }
        return enteroDeTexto(peticion.get_param_value(nombre), "\"" + nombre + "\"");
    }

    // Leemos una cantidad (precio o distancia) como texto, venga como número o entre comillas, para
    // que la interpreten leerQuetzales o leerKilometros sin pasar por un double.
    std::string cantidadDe(const json &cuerpo, const char *campo) {
        if (tieneCampo(cuerpo, campo) && cuerpo[campo].is_number()) {
            return cuerpo[campo].dump();
        }
        return textoDe(cuerpo, campo);
    }

    // Precio opcional de la consulta, en quetzales. Si falta o viene vacío (el filtro sin llenar),
    // devolvemos el valor predeterminado.
    long long precioDeConsulta(const httplib::Request &peticion, const std::string &nombre,
                               long long predeterminado) {
        const std::string texto = peticion.get_param_value(nombre);
        return texto.empty() ? predeterminado : leerQuetzales(texto);
    }

    // Sacamos el token de "Authorization: Bearer <token>". Devolvemos "" si no viene.
    std::string tokenDe(const httplib::Request &peticion) {
        const std::string cabecera = peticion.get_header_value("Authorization");
        const std::string prefijo = "Bearer ";
        if (cabecera.size() <= prefijo.size()) {
            return "";
        }
        for (std::size_t i = 0; i < prefijo.size(); ++i) {
            if (std::tolower(static_cast<unsigned char>(cabecera[i])) !=
                std::tolower(static_cast<unsigned char>(prefijo[i]))) {
                return "";
            }
        }
        std::string token = cabecera.substr(prefijo.size());
        while (!token.empty() && std::isspace(static_cast<unsigned char>(token.back()))) {
            token.pop_back();
        }
        return token;
    }

    // ----- JSON de respuesta -----

    json_ordenado usuarioJson(const Usuario &usuario) {
        return json_ordenado::parse(SistemaPixelCanvas::usuarioJson(usuario));
    }

    json_ordenado clienteJson(const Cliente &cliente) {
        return json_ordenado::parse(SistemaPixelCanvas::clienteJson(cliente));
    }

    // Respuesta de login y registro: el token para las siguientes peticiones y los datos del usuario.
    json_ordenado sesionJson(const std::string &token, const Usuario &usuario) {
        return {{"token", token}, {"usuario", usuarioJson(usuario)}};
    }

    // El nodo de la bitácora que cambió, con lo último que le pasó a la obra.
    json_ordenado nodoBitacoraJson(const NodoAVL &nodo) {
        return {
            {"id", nodo.idObra},
            {"codigo", nodo.codigo()},
            {"nombre", nodo.nombre},
            {"estado", estadoAClave(nodo.estado)},
            {"estadoTexto", estadoATexto(nodo.estado)},
            {"idArtista", nodo.idArtista},
            {"ordenEvaluacion", nodo.ordenEvaluacion},
            {"altura", nodo.altura},
            {"factorEquilibrio", nodo.factorEquilibrio()},
            {"ultimoEvento", {{"tipo", eventoAClave(nodo.ultimoEvento->tipo)}, {"texto", nodo.ultimoEvento->texto}}},
        };
    }

    // Los reportes salen como SVG para mostrarlos directo en la interfaz. Con ?formato=json
    // devolvemos además las rutas del .dot y del .svg que quedaron en reportes/.
    void responderReporte(const httplib::Request &peticion, httplib::Response &respuesta,
                          const ReporteGraphviz &reporte) {
        if (peticion.get_param_value("formato") == "json") {
            responderJson(respuesta, json_ordenado{
                {"rutaDot", reporte.rutaDot},
                {"rutaSvg", reporte.rutaSvg},
                {"svg", reporte.svg},
            });
            return;
        }
        respuesta.status = 200;
        respuesta.set_content(reporte.svg, "image/svg+xml; charset=utf-8");
    }

    // El lienzo puede venir como arreglo de capas o como texto con ese arreglo (archivo importado).
    std::string lienzoDe(const json &valor) {
        if (valor.is_string()) {
            return valor.get<std::string>();
        }
        if (valor.is_array()) {
            return valor.dump();
        }
        throw datosInvalidos("El lienzo debe ser un arreglo de capas [{\"id_capa\", \"pixeles\"}]");
    }
}

// =============================================================================================
// Ciclo de vida del servidor
// =============================================================================================

ServidorApi::ServidorApi(std::string host, int puerto)
    : host(std::move(host)), puerto(puerto) {
    servidor.set_payload_max_length(TAMANO_MAXIMO_PETICION);
    configurarCors();
    configurarErrores();
    registrarRutasSesion();
    registrarRutasUsuarios();
    registrarRutasObras();
    registrarRutasReportes();
    registrarRutasClientes();
    registrarRutasRedVial();
    registrarRutasMarketplace();
}

bool ServidorApi::iniciar() {
    if (puerto == 0) {
        // Pedimos un puerto libre y lo guardamos antes de empezar a escuchar.
        const int puertoLibre = servidor.bind_to_any_port(host);
        if (puertoLibre <= 0) {
            return false;
        }
        puerto = puertoLibre;
        return servidor.listen_after_bind();
    }
    return servidor.listen(host, puerto);
}

void ServidorApi::detener() {
    servidor.stop();
}

void ServidorApi::esperarListo() const {
    servidor.wait_until_ready();
}

const std::string &ServidorApi::obtenerHost() const {
    return host;
}

int ServidorApi::obtenerPuerto() const {
    return puerto;
}

SistemaPixelCanvas &ServidorApi::sistemaParaPrecarga() {
    return sistema;
}

// =============================================================================================
// Envoltorios de las rutas
// =============================================================================================

httplib::Server::Handler ServidorApi::publica(ManejadorPublico manejador) {
    return [this, manejador = std::move(manejador)](const httplib::Request &peticion, httplib::Response &respuesta) {
        // Una petición a la vez dentro del sistema: las estructuras no son seguras entre hilos.
        std::lock_guard<std::mutex> bloqueo(candado);
        ejecutarSeguro(respuesta, [&] { manejador(peticion, respuesta); });
    };
}

httplib::Server::Handler ServidorApi::conSesion(ManejadorConSesion manejador) {
    return [this, manejador = std::move(manejador)](const httplib::Request &peticion, httplib::Response &respuesta) {
        std::lock_guard<std::mutex> bloqueo(candado);

        const std::string token = tokenDe(peticion);
        if (token.empty()) {
            responderError(respuesta, 401, "SIN_SESION",
                           "Necesitamos iniciar sesión: enviamos el token en la cabecera "
                           "\"Authorization: Bearer <token>\"");
            return;
        }
        // Al eliminar a un artista o bloquear a un cliente cerramos sus sesiones, así que toda
        // sesión que encontramos aquí es de una cuenta que existe y puede usarse.
        const NodoSesion *sesion = sesiones.buscarSesion(token);
        if (sesion == nullptr) {
            responderError(respuesta, 401, "SESION_INVALIDA",
                           "La sesión no existe o ya se cerró; iniciamos sesión de nuevo");
            return;
        }
        ejecutarSeguro(respuesta, [&] { manejador(peticion, respuesta, *sesion); });
    };
}

httplib::Server::Handler ServidorApi::protegida(ManejadorProtegido manejador) {
    return conSesion([this, manejador = std::move(manejador)](const httplib::Request &peticion,
                                                              httplib::Response &respuesta,
                                                              const NodoSesion &sesion) {
        if (sesion.rol == Rol::Cliente) {
            throw ErrorSistema(TipoError::SinPermiso, "Esta operación no está disponible para clientes");
        }
        // La sesión guarda el id; buscamos al usuario en el BST en cada petición.
        manejador(peticion, respuesta, *sistema.usuarios().buscar(std::stoi(sesion.clave)));
    });
}

httplib::Server::Handler ServidorApi::soloCliente(ManejadorCliente manejador) {
    return conSesion([this, manejador = std::move(manejador)](const httplib::Request &peticion,
                                                              httplib::Response &respuesta,
                                                              const NodoSesion &sesion) {
        if (sesion.rol != Rol::Cliente) {
            throw ErrorSistema(TipoError::SinPermiso, "Esta operación es solo para clientes");
        }
        manejador(peticion, respuesta, *sistema.clientes().buscar(sesion.clave));
    });
}

std::string ServidorApi::cuentaJson(const NodoSesion &sesion) const {
    if (sesion.rol == Rol::Cliente) {
        return SistemaPixelCanvas::clienteJson(*sistema.clientes().buscar(sesion.clave));
    }
    return SistemaPixelCanvas::usuarioJson(*sistema.usuarios().buscar(std::stoi(sesion.clave)));
}

// =============================================================================================
// CORS y errores generales
// =============================================================================================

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
        // Dejamos que Angular lea el nombre del archivo al exportar un lienzo.
        respuesta.set_header("Access-Control-Expose-Headers", "Content-Disposition");
        respuesta.set_header("Access-Control-Max-Age", "600");
        // Avisamos a cachés intermedias que la respuesta cambia según el origen.
        respuesta.set_header("Vary", "Origin");
    });

    // El navegador manda una petición OPTIONS (preflight) antes de un POST/PUT/DELETE con JSON
    // o con la cabecera Authorization. Respondemos 204 sin cuerpo; las cabeceras CORS las agrega
    // el manejador de arriba. No pedimos token aquí porque el navegador nunca lo manda en el preflight.
    servidor.Options(R"(/api/.*)", [](const httplib::Request &, httplib::Response &respuesta) {
        respuesta.status = 204;
    });
}

void ServidorApi::configurarErrores() {
    // Si ninguna ruta coincide o una ruta devuelve un error sin cuerpo,
    // respondemos con nuestro formato estándar { "error": "...", "tipo": "..." }.
    servidor.set_error_handler([](const httplib::Request &peticion, httplib::Response &respuesta) {
        if (!respuesta.body.empty()) {
            return;
        }
        std::string mensaje = "Error " + std::to_string(respuesta.status);
        std::string tipo = "ERROR_HTTP";
        if (respuesta.status == 404) {
            mensaje = "No existe la ruta " + peticion.method + " " + peticion.path;
            tipo = "RUTA_NO_ENCONTRADA";
        } else if (respuesta.status == 413) {
            mensaje = "La petición pesa más de " + std::to_string(TAMANO_MAXIMO_PETICION / (1024 * 1024)) +
                      " MB; revisamos que el archivo sea un lienzo";
            tipo = "PETICION_DEMASIADO_GRANDE";
        }
        responderError(respuesta, respuesta.status, tipo, mensaje);
    });

    // Si algo se escapa de ejecutarSeguro, lo convertimos en un 500 en lugar de tumbar el servidor.
    servidor.set_exception_handler([](const httplib::Request &, httplib::Response &respuesta,
                                      const std::exception_ptr &excepcion) {
        std::string mensaje = "Error interno del servidor";
        try {
            std::rethrow_exception(excepcion);
        } catch (const std::exception &e) {
            mensaje += std::string(": ") + e.what();
        } catch (...) {
        }
        responderError(respuesta, 500, "ERROR_INTERNO", mensaje);
    });
}

// =============================================================================================
// Sesión y cuenta
// =============================================================================================

void ServidorApi::registrarRutasSesion() {
    // Ruta de diagnóstico: nos dice si el backend está vivo y si encuentra Graphviz.
    servidor.Get("/api/salud", publica([this](const httplib::Request &, httplib::Response &respuesta) {
        responderJson(respuesta, json_ordenado{
            {"estado", "ok"},
            {"servicio", "PixelCanvas Pro"},
            {"version", VERSION_API},
            {"graphviz", GeneradorGraphviz::graphvizDisponible()},
            {"usuarios", sistema.usuarios().cantidad()},
            {"sesionesAbiertas", sesiones.cantidad()},
        });
    }));

    // Login: { correo, contrasena } -> { token, usuario }.
    servidor.Post("/api/auth/login", publica([this](const httplib::Request &peticion, httplib::Response &respuesta) {
        const json cuerpo = leerObjeto(peticion);
        const Usuario &usuario = sistema.iniciarSesion(textoDe(cuerpo, "correo"), textoDe(cuerpo, "contrasena"));
        responderJson(respuesta, sesionJson(sesiones.crearSesion(usuario.rol, std::to_string(usuario.id)), usuario));
    }));

    // Login de un cliente en la Tabla Hash: { dpi, contrasena } -> { token, usuario }. Una cuenta
    // bloqueada responde 403 CUENTA_BLOQUEADA.
    servidor.Post("/api/auth/login-cliente", publica([this](const httplib::Request &peticion,
                                                            httplib::Response &respuesta) {
        const json cuerpo = leerObjeto(peticion);
        const Cliente &cliente = sistema.iniciarSesionCliente(textoDe(cuerpo, "dpi"), textoDe(cuerpo, "contrasena"));
        responderJson(respuesta, json_ordenado{
            {"token", sesiones.crearSesion(Cliente::ROL, cliente.dpi)},
            {"usuario", clienteJson(cliente)},
        });
    }));

    // Registro autónomo de artistas: { nombre, correo, contrasena } -> 201 { token, usuario }.
    // Abrimos la sesión de una vez para que el artista entre directo a su galería.
    servidor.Post("/api/auth/registro", publica([this](const httplib::Request &peticion, httplib::Response &respuesta) {
        const json cuerpo = leerObjeto(peticion);
        const Usuario &usuario = sistema.registrarArtista(textoDe(cuerpo, "nombre"), textoDe(cuerpo, "correo"),
                                                          textoDe(cuerpo, "contrasena"));
        responderJson(respuesta, sesionJson(sesiones.crearSesion(usuario.rol, std::to_string(usuario.id)), usuario), 201);
    }));

    // Datos de quien tiene la sesión (Angular lo usa al recargar la página).
    servidor.Get("/api/auth/sesion", conSesion([this](const httplib::Request &, httplib::Response &respuesta,
                                                      const NodoSesion &sesion) {
        responderJson(respuesta, json_ordenado{{"usuario", json_ordenado::parse(cuentaJson(sesion))}});
    }));

    servidor.Post("/api/auth/logout", conSesion([this](const httplib::Request &peticion, httplib::Response &respuesta,
                                                       const NodoSesion &) {
        sesiones.cerrarSesion(tokenDe(peticion));
        responderJson(respuesta, json_ordenado{{"mensaje", "Sesión cerrada"}});
    }));

    // Gestión de cuenta del artista: { nombre?, correo?, contrasena? }. Solo cambiamos lo que venga.
    servidor.Put("/api/cuenta", protegida([this](const httplib::Request &peticion, httplib::Response &respuesta,
                                                 const Usuario &usuario) {
        const json cuerpo = leerObjeto(peticion);
        const std::string nombre = textoDe(cuerpo, "nombre", false);
        const std::string correo = textoDe(cuerpo, "correo", false);
        const std::string contrasena = textoDe(cuerpo, "contrasena", false);
        if (nombre.empty() && correo.empty() && contrasena.empty()) {
            throw datosInvalidos("No enviamos ningún cambio: usamos nombre, correo o contrasena");
        }
        const Usuario &actualizado = sistema.actualizarCuenta(usuario.id, nombre, correo, contrasena);
        responderJson(respuesta, json_ordenado{{"usuario", usuarioJson(actualizado)}});
    }));
}

// =============================================================================================
// Gestión de usuarios (administrador)
// =============================================================================================

void ServidorApi::registrarRutasUsuarios() {
    // Todos los usuarios en inorden (ordenados por id), con su semáforo.
    servidor.Get("/api/usuarios", protegida([this](const httplib::Request &, httplib::Response &respuesta,
                                                   const Usuario &usuario) {
        responderTextoJson(respuesta, sistema.recorridoUsuariosJson(usuario.id, Recorrido::Inorden));
    }));

    // Búsqueda por ?id= (O(altura) en el BST) o por ?correo= (recorrido completo).
    // La registramos antes de /api/usuarios/:id para que "buscar" no se tome como id.
    servidor.Get("/api/usuarios/buscar", protegida([this](const httplib::Request &peticion,
                                                          httplib::Response &respuesta, const Usuario &usuario) {
        if (peticion.has_param("id")) {
            const int id = enteroDeConsulta(peticion, "id");
            responderJson(respuesta, usuarioJson(sistema.buscarUsuario(usuario.id, id)));
        } else if (peticion.has_param("correo")) {
            const std::string correo = peticion.get_param_value("correo");
            responderJson(respuesta, usuarioJson(sistema.buscarUsuarioPorCorreo(usuario.id, correo)));
        } else {
            throw datosInvalidos("Indicamos ?id= o ?correo= para buscar un usuario");
        }
    }));

    servidor.Get("/api/usuarios/:id", protegida([this](const httplib::Request &peticion,
                                                       httplib::Response &respuesta, const Usuario &usuario) {
        responderJson(respuesta, usuarioJson(sistema.buscarUsuario(usuario.id, enteroDeRuta(peticion, "id"))));
    }));

    // Registro manual: { id?, nombre, correo, contrasena }. Sin id, el sistema asigna el siguiente.
    servidor.Post("/api/usuarios", protegida([this](const httplib::Request &peticion, httplib::Response &respuesta,
                                                    const Usuario &usuario) {
        const json cuerpo = leerObjeto(peticion);
        const int id = enteroDe(cuerpo, "id", false, SistemaPixelCanvas::ID_AUTOMATICO);
        const Usuario &nuevo = sistema.registrarUsuario(usuario.id, id, textoDe(cuerpo, "nombre"),
                                                        textoDe(cuerpo, "correo"), textoDe(cuerpo, "contrasena"));
        responderJson(respuesta, usuarioJson(nuevo), 201);
    }));

    // Carga masiva: el cuerpo es el contenido del archivo, tal cual el formato del enunciado
    // [{ id, nombre, correo, contrasena }]. Respondemos cuántos entraron y por qué se rechazó cada uno.
    servidor.Post("/api/usuarios/carga-masiva", protegida([this](const httplib::Request &peticion,
                                                                 httplib::Response &respuesta,
                                                                 const Usuario &usuario) {
        if (peticion.body.empty()) {
            throw datosInvalidos("El cuerpo de la petición está vacío; enviamos el contenido del archivo JSON");
        }
        const ResultadoCarga resultado = sistema.cargarUsuariosJson(usuario.id, peticion.body);
        responderTextoJson(respuesta, resultado.reporteJson);
    }));

    // Eliminamos al usuario, su cartera completa y todas sus sesiones abiertas.
    servidor.Delete("/api/usuarios/:id", protegida([this](const httplib::Request &peticion,
                                                          httplib::Response &respuesta, const Usuario &usuario) {
        const int id = enteroDeRuta(peticion, "id");
        const int obrasLiberadas = sistema.eliminarUsuario(usuario.id, id);
        const int sesionesCerradas = sesiones.cerrarSesionesDe(Rol::Artista, std::to_string(id));
        responderJson(respuesta, json_ordenado{
            {"mensaje", "Usuario " + std::to_string(id) + " eliminado"},
            {"id", id},
            {"obrasLiberadas", obrasLiberadas},
            {"sesionesCerradas", sesionesCerradas},
        });
    }));
}

// =============================================================================================
// Galería, lienzo y evaluación de obras
// =============================================================================================

void ServidorApi::registrarRutasObras() {
    // Galería de un artista: él mismo o el administrador.
    servidor.Get("/api/artistas/:id/obras", protegida([this](const httplib::Request &peticion,
                                                             httplib::Response &respuesta, const Usuario &usuario) {
        responderTextoJson(respuesta, sistema.obrasDeArtistaJson(usuario.id, enteroDeRuta(peticion, "id")));
    }));

    // Nueva obra: { nombre, lienzo?, filas?, columnas? }. Con "lienzo" importamos un JSON de capas;
    // sin él la obra empieza en blanco. Respondemos 201 con el detalle completo.
    servidor.Post("/api/artistas/:id/obras", protegida([this](const httplib::Request &peticion,
                                                              httplib::Response &respuesta, const Usuario &usuario) {
        const int idArtista = enteroDeRuta(peticion, "id");
        if (idArtista != usuario.id) {
            throw ErrorSistema(TipoError::SinPermiso, "Solo podemos crear obras en nuestra propia galería");
        }
        const json cuerpo = leerObjeto(peticion);
        const std::string lienzo = tieneCampo(cuerpo, "lienzo") ? lienzoDe(cuerpo["lienzo"]) : "";
        const int filas = enteroDe(cuerpo, "filas", false, SistemaPixelCanvas::TAMANO_LIENZO_PREDETERMINADO);
        const int columnas = enteroDe(cuerpo, "columnas", false, SistemaPixelCanvas::TAMANO_LIENZO_PREDETERMINADO);
        const Obra &obra = sistema.crearObra(usuario.id, textoDe(cuerpo, "nombre"), lienzo, filas, columnas);
        responderTextoJson(respuesta, sistema.obraJson(usuario.id, obra.id), 201);
    }));

    // Supervisión: todas las obras o solo las de un estado (?estado=EN_REVISION).
    servidor.Get("/api/obras", protegida([this](const httplib::Request &peticion, httplib::Response &respuesta,
                                                const Usuario &usuario) {
        if (peticion.has_param("estado")) {
            const EstadoObra estado = estadoDesdeClave(peticion.get_param_value("estado"));
            responderTextoJson(respuesta, sistema.obrasJson(usuario.id, estado));
        } else {
            responderTextoJson(respuesta, sistema.obrasJson(usuario.id));
        }
    }));

    // Detalle de una obra con su lienzo en capas.
    servidor.Get("/api/obras/:id", protegida([this](const httplib::Request &peticion, httplib::Response &respuesta,
                                                    const Usuario &usuario) {
        responderTextoJson(respuesta, sistema.obraJson(usuario.id, enteroDeRuta(peticion, "id")));
    }));

    // El artista elimina uno de sus borradores.
    servidor.Delete("/api/obras/:id", protegida([this](const httplib::Request &peticion,
                                                       httplib::Response &respuesta, const Usuario &usuario) {
        const int idObra = enteroDeRuta(peticion, "id");
        sistema.eliminarObra(usuario.id, idObra);
        responderJson(respuesta, json_ordenado{
            {"mensaje", "Obra " + Obra::formatearCodigo(idObra) + " eliminada"},
            {"id", idObra},
        });
    }));

    // Botón Guardar del editor: reemplazamos el lienzo completo. Aceptamos el arreglo de capas
    // directo o dentro de { "lienzo": [...] }.
    servidor.Put("/api/obras/:id/pixeles", protegida([this](const httplib::Request &peticion,
                                                            httplib::Response &respuesta, const Usuario &usuario) {
        const int idObra = enteroDeRuta(peticion, "id");
        const json cuerpo = leerCuerpo(peticion);
        std::string lienzo;
        if (cuerpo.is_object()) {
            if (!tieneCampo(cuerpo, "lienzo")) {
                throw datosInvalidos("Falta el campo \"lienzo\" con el arreglo de capas");
            }
            lienzo = lienzoDe(cuerpo["lienzo"]);
        } else {
            lienzo = lienzoDe(cuerpo);
        }
        sistema.guardarLienzo(usuario.id, idObra, lienzo);
        responderTextoJson(respuesta, sistema.obraJson(usuario.id, idObra));
    }));

    // Pintamos un solo píxel: { fila, columna, color }. Útil para editar celda por celda.
    servidor.Post("/api/obras/:id/pixel", protegida([this](const httplib::Request &peticion,
                                                           httplib::Response &respuesta, const Usuario &usuario) {
        const int idObra = enteroDeRuta(peticion, "id");
        const json cuerpo = leerObjeto(peticion);
        const int fila = enteroDe(cuerpo, "fila", true);
        const int columna = enteroDe(cuerpo, "columna", true);
        sistema.pintarPixel(usuario.id, idObra, fila, columna, textoDe(cuerpo, "color"));
        const MatrizDispersa &lienzo = *sistema.obtenerObra(usuario.id, idObra).lienzo;
        responderJson(respuesta, json_ordenado{
            {"fila", fila},
            {"columna", columna},
            {"color", lienzo.obtenerColor(fila, columna)},
            {"pixeles", lienzo.cantidadPixeles()},
        });
    }));

    // Borramos un píxel: /api/obras/:id/pixel?fila=3&columna=5.
    servidor.Delete("/api/obras/:id/pixel", protegida([this](const httplib::Request &peticion,
                                                             httplib::Response &respuesta, const Usuario &usuario) {
        const int idObra = enteroDeRuta(peticion, "id");
        const int fila = enteroDeConsulta(peticion, "fila");
        const int columna = enteroDeConsulta(peticion, "columna");
        sistema.borrarPixel(usuario.id, idObra, fila, columna);
        responderJson(respuesta, json_ordenado{
            {"fila", fila},
            {"columna", columna},
            {"pixeles", sistema.obtenerObra(usuario.id, idObra).lienzo->cantidadPixeles()},
        });
    }));

    // Borrador -> En Revisión.
    servidor.Post("/api/obras/:id/enviar", protegida([this](const httplib::Request &peticion,
                                                            httplib::Response &respuesta, const Usuario &usuario) {
        const int idObra = enteroDeRuta(peticion, "id");
        sistema.enviarARevision(usuario.id, idObra);
        responderTextoJson(respuesta, sistema.obraJson(usuario.id, idObra));
    }));

    // Descarga del lienzo con el formato del enunciado. Content-Disposition le dice al navegador
    // que lo guarde como ART-001.json.
    servidor.Get("/api/obras/:id/exportar", protegida([this](const httplib::Request &peticion,
                                                             httplib::Response &respuesta, const Usuario &usuario) {
        const int idObra = enteroDeRuta(peticion, "id");
        const std::string lienzo = sistema.exportarLienzo(usuario.id, idObra);
        respuesta.set_header("Content-Disposition",
                             "attachment; filename=\"" + Obra::formatearCodigo(idObra) + ".json\"");
        responderTextoJson(respuesta, lienzo);
    }));

    // Evaluación del administrador: { decision: "ACEPTADO" | "RECHAZADO" }. Respondemos la obra
    // actualizada y el nodo que entró a la bitácora AVL.
    servidor.Post("/api/obras/:id/evaluar", protegida([this](const httplib::Request &peticion,
                                                             httplib::Response &respuesta, const Usuario &usuario) {
        const int idObra = enteroDeRuta(peticion, "id");
        const json cuerpo = leerObjeto(peticion);
        const EstadoObra decision = estadoDesdeClave(textoDe(cuerpo, "decision"));
        const NodoAVL &nodo = sistema.evaluarObra(usuario.id, idObra, decision);
        responderJson(respuesta, json_ordenado{
            {"obra", json_ordenado::parse(sistema.obraJson(usuario.id, idObra))},
            {"bitacora", nodoBitacoraJson(nodo)},
        });
    }));
}

// =============================================================================================
// Reportes Graphviz y recorridos
// =============================================================================================

void ServidorApi::registrarRutasReportes() {
    servidor.Get("/api/reportes/bst", protegida([this](const httplib::Request &peticion,
                                                       httplib::Response &respuesta, const Usuario &usuario) {
        responderReporte(peticion, respuesta, sistema.reporteUsuarios(usuario.id));
    }));

    servidor.Get("/api/reportes/avl", protegida([this](const httplib::Request &peticion,
                                                       httplib::Response &respuesta, const Usuario &usuario) {
        responderReporte(peticion, respuesta, sistema.reporteBitacora(usuario.id));
    }));

    servidor.Get("/api/reportes/lista", protegida([this](const httplib::Request &peticion,
                                                         httplib::Response &respuesta, const Usuario &usuario) {
        responderReporte(peticion, respuesta, sistema.reporteCarteras(usuario.id));
    }));

    // El lienzo lo puede graficar su dueño o el administrador.
    servidor.Get("/api/reportes/matriz/:idObra", protegida([this](const httplib::Request &peticion,
                                                                  httplib::Response &respuesta,
                                                                  const Usuario &usuario) {
        responderReporte(peticion, respuesta, sistema.reporteLienzo(usuario.id, enteroDeRuta(peticion, "idObra")));
    }));

    // Los tres reportes de la Fase 2.
    servidor.Get("/api/reportes/arbol-b", protegida([this](const httplib::Request &peticion,
                                                           httplib::Response &respuesta, const Usuario &usuario) {
        responderReporte(peticion, respuesta, sistema.reporteMarketplace(usuario.id));
    }));

    servidor.Get("/api/reportes/tabla-hash", protegida([this](const httplib::Request &peticion,
                                                              httplib::Response &respuesta, const Usuario &usuario) {
        responderReporte(peticion, respuesta, sistema.reporteClientes(usuario.id));
    }));

    servidor.Get("/api/reportes/red-vial", protegida([this](const httplib::Request &peticion,
                                                            httplib::Response &respuesta, const Usuario &usuario) {
        responderReporte(peticion, respuesta, sistema.reporteRedVial(usuario.id));
    }));

    // La red vial con la ruta de una compra resaltada. Solo la ve quien compró.
    servidor.Get("/api/reportes/compra/:idCompra", soloCliente([this](const httplib::Request &peticion,
                                                                      httplib::Response &respuesta,
                                                                      const Cliente &cliente) {
        responderReporte(peticion, respuesta,
                         sistema.reporteRutaCompra(cliente.dpi, enteroDeRuta(peticion, "idCompra")));
    }));

    // /api/recorridos/bst/in, /api/recorridos/avl/post, ... para la tabla de recorridos.
    servidor.Get("/api/recorridos/:estructura/:tipo", protegida([this](const httplib::Request &peticion,
                                                                       httplib::Response &respuesta,
                                                                       const Usuario &usuario) {
        const std::string estructura = peticion.path_params.at("estructura");
        const Recorrido recorrido = recorridoDesdeTexto(peticion.path_params.at("tipo"));
        std::string elementos;
        if (estructura == "bst") {
            elementos = sistema.recorridoUsuariosJson(usuario.id, recorrido);
        } else if (estructura == "avl") {
            elementos = sistema.recorridoBitacoraJson(usuario.id, recorrido);
        } else {
            throw ErrorSistema(TipoError::NoEncontrado,
                               "La estructura \"" + estructura + "\" no tiene recorridos; usamos bst o avl");
        }
        responderJson(respuesta, json_ordenado{
            {"estructura", estructura},
            {"recorrido", recorridoATexto(recorrido)},
            {"elementos", json_ordenado::parse(elementos)},
        });
    }));
}

// =============================================================================================
// Clientes de la Tabla Hash (administrador)
// =============================================================================================

void ServidorApi::registrarRutasClientes() {
    servidor.Get("/api/clientes", protegida([this](const httplib::Request &, httplib::Response &respuesta,
                                                   const Usuario &usuario) {
        responderTextoJson(respuesta, sistema.clientesJson(usuario.id));
    }));

    servidor.Get("/api/clientes/metricas", protegida([this](const httplib::Request &, httplib::Response &respuesta,
                                                            const Usuario &usuario) {
        responderTextoJson(respuesta, sistema.metricasClientesJson(usuario.id));
    }));

    // El cuerpo es el contenido del archivo del enunciado: [{ dpi, nombre, password }].
    servidor.Post("/api/clientes/carga-masiva", protegida([this](const httplib::Request &peticion,
                                                                 httplib::Response &respuesta,
                                                                 const Usuario &usuario) {
        responderTextoJson(respuesta, sistema.cargarClientesJson(usuario.id, peticion.body).reporteJson);
    }));

    // Bloqueamos la cuenta y cerramos sus sesiones: si el cliente estaba dentro, su siguiente
    // petición responde 401 y la interfaz lo regresa al login.
    servidor.Post("/api/clientes/:dpi/bloquear", protegida([this](const httplib::Request &peticion,
                                                                  httplib::Response &respuesta,
                                                                  const Usuario &usuario) {
        const Cliente &cliente = sistema.bloquearCliente(usuario.id, peticion.path_params.at("dpi"));
        const int sesionesCerradas = sesiones.cerrarSesionesDe(Cliente::ROL, cliente.dpi);
        responderJson(respuesta, json_ordenado{
            {"cliente", clienteJson(cliente)},
            {"sesionesCerradas", sesionesCerradas},
        });
    }));

    servidor.Post("/api/clientes/:dpi/desbloquear", protegida([this](const httplib::Request &peticion,
                                                                     httplib::Response &respuesta,
                                                                     const Usuario &usuario) {
        const Cliente &cliente = sistema.desbloquearCliente(usuario.id, peticion.path_params.at("dpi"));
        responderJson(respuesta, json_ordenado{{"cliente", clienteJson(cliente)}});
    }));
}

// =============================================================================================
// Red vial
// =============================================================================================

void ServidorApi::registrarRutasRedVial() {
    // Los nombres para elegir el origen de una obra o el destino de una compra.
    servidor.Get("/api/departamentos", conSesion([this](const httplib::Request &, httplib::Response &respuesta,
                                                        const NodoSesion &) {
        responderTextoJson(respuesta, sistema.departamentosJson());
    }));

    // El cuerpo es el .txt tal cual, con una ruta por línea: "origen, destino, distancia en km".
    // Hay que mandar los bytes del archivo sin convertirlos a texto antes, porque el grafo reconoce
    // si se guardó en UTF-8 o en ANSI.
    servidor.Post("/api/rutas/carga-masiva", protegida([this](const httplib::Request &peticion,
                                                              httplib::Response &respuesta, const Usuario &usuario) {
        responderTextoJson(respuesta, sistema.cargarRutasTxt(usuario.id, peticion.body).reporteJson);
    }));

    // Registro manual: { origen, destino, distancia } con la distancia en km. Respondemos 201 si la
    // ruta es nueva y 200 si ya existía y solo cambió su distancia.
    servidor.Post("/api/rutas", protegida([this](const httplib::Request &peticion, httplib::Response &respuesta,
                                                 const Usuario &usuario) {
        const json cuerpo = leerObjeto(peticion);
        const std::string origen = textoDe(cuerpo, "origen");
        const std::string destino = textoDe(cuerpo, "destino");
        const long long metros = leerKilometros(cantidadDe(cuerpo, "distancia"));
        const bool nueva = sistema.registrarRuta(usuario.id, origen, destino, metros);
        // Respondemos los nombres como quedaron en la red, no como se escribieron en el formulario.
        responderJson(respuesta, json_ordenado{
            {"nueva", nueva},
            {"origen", sistema.redVial().buscarDepartamento(origen)->nombre},
            {"destino", sistema.redVial().buscarDepartamento(destino)->nombre},
            {"distanciaMetros", metros},
            {"distanciaTexto", formatearKilometros(metros)},
        }, nueva ? 201 : 200);
    }));
}

// =============================================================================================
// Marketplace y compras
// =============================================================================================

void ServidorApi::registrarRutasMarketplace() {
    // Catálogo de menor a mayor precio. El rango es opcional, en quetzales e incluye los extremos:
    // /api/marketplace?minimo=25&maximo=100.50
    servidor.Get("/api/marketplace", conSesion([this](const httplib::Request &peticion, httplib::Response &respuesta,
                                                      const NodoSesion &) {
        const long long minimo = precioDeConsulta(peticion, "minimo", 0);
        const long long maximo = precioDeConsulta(peticion, "maximo", ArbolB::SIN_PRECIO_MAXIMO);
        responderTextoJson(respuesta, sistema.catalogoJson(minimo, maximo));
    }));

    // Detalle con el lienzo. Un cliente ve las obras en venta y las que ya compró.
    servidor.Get("/api/marketplace/:id", conSesion([this](const httplib::Request &peticion,
                                                          httplib::Response &respuesta, const NodoSesion &sesion) {
        const int idObra = enteroDeRuta(peticion, "id");
        responderTextoJson(respuesta, sesion.rol == Rol::Cliente
                                          ? sistema.obraParaClienteJson(sesion.clave, idObra)
                                          : sistema.obraJson(std::stoi(sesion.clave), idObra));
    }));

    // El artista pone en venta una obra aceptada: { precio, departamento } con el precio en quetzales.
    servidor.Post("/api/obras/:id/publicar", protegida([this](const httplib::Request &peticion,
                                                              httplib::Response &respuesta, const Usuario &usuario) {
        const int idObra = enteroDeRuta(peticion, "id");
        const json cuerpo = leerObjeto(peticion);
        const long long precio = leerQuetzales(cantidadDe(cuerpo, "precio"));
        sistema.publicarObra(usuario.id, idObra, precio, textoDe(cuerpo, "departamento"));
        responderTextoJson(respuesta, sistema.obraJson(usuario.id, idObra));
    }));

    // El administrador retira una publicación. Respondemos el nodo de la bitácora que cambió.
    servidor.Delete("/api/marketplace/:id", protegida([this](const httplib::Request &peticion,
                                                             httplib::Response &respuesta, const Usuario &usuario) {
        const int idObra = enteroDeRuta(peticion, "id");
        const NodoAVL &nodo = sistema.retirarPublicacion(usuario.id, idObra);
        responderJson(respuesta, json_ordenado{
            {"mensaje", "Obra " + Obra::formatearCodigo(idObra) + " retirada del Marketplace"},
            {"id", idObra},
            {"bitacora", nodoBitacoraJson(nodo)},
        });
    }));

    // Ruta y distancia del envío sin comprar: /api/marketplace/3/envio?destino=Petén. Si no hay
    // forma de llegar respondemos 409 FUERA_DE_COBERTURA.
    servidor.Get("/api/marketplace/:id/envio", soloCliente([this](const httplib::Request &peticion,
                                                                  httplib::Response &respuesta,
                                                                  const Cliente &cliente) {
        const RutaMinima ruta = sistema.cotizarEnvio(cliente.dpi, enteroDeRuta(peticion, "id"),
                                                     peticion.get_param_value("destino"));
        responderTextoJson(respuesta, SistemaPixelCanvas::rutaJson(ruta));
    }));

    // Compra: { destino } -> 201 con la compra y su ruta.
    servidor.Post("/api/marketplace/:id/comprar", soloCliente([this](const httplib::Request &peticion,
                                                                     httplib::Response &respuesta,
                                                                     const Cliente &cliente) {
        const int idObra = enteroDeRuta(peticion, "id");
        const json cuerpo = leerObjeto(peticion);
        const Compra &compra = sistema.comprarObra(cliente.dpi, idObra, textoDe(cuerpo, "destino"));
        responderTextoJson(respuesta, SistemaPixelCanvas::compraJson(compra), 201);
    }));

    // Compras del cliente que tiene la sesión.
    servidor.Get("/api/compras", soloCliente([this](const httplib::Request &, httplib::Response &respuesta,
                                                    const Cliente &cliente) {
        responderTextoJson(respuesta, sistema.comprasJson(cliente.dpi));
    }));
}

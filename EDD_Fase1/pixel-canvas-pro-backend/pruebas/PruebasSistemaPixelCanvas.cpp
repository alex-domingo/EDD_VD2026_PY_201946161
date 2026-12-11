// Pruebas de la lógica del sistema (Fase 6): SistemaPixelCanvas integra el BST de usuarios, la
// Lista de Listas de carteras con sus Matrices Dispersas y el AVL de la bitácora.
// Las ejecutamos con el objetivo "pruebas_backend" de CLion; no levantan el servidor HTTP.

#include <iostream>
#include <stdexcept>
#include <string>

#include <json.hpp>

#include "Pruebas.h"
#include "servicios/SistemaPixelCanvas.h"

namespace {
    using Sistema = SistemaPixelCanvas;
    const int ADMIN = SistemaPixelCanvas::ID_ADMINISTRADOR;

    // Ejecutamos la función y revisamos que lance ErrorSistema con el tipo esperado.
    template <typename Funcion>
    bool lanza(TipoError esperado, Funcion funcion) {
        try {
            funcion();
        } catch (const ErrorSistema &error) {
            return error.tipo() == esperado;
        } catch (...) {
            return false;
        }
        return false;
    }

    // Devolvemos el mensaje del ErrorSistema que lanza la función (vacío si no lanza).
    template <typename Funcion>
    std::string mensajeDe(Funcion funcion) {
        try {
            funcion();
        } catch (const ErrorSistema &error) {
            return error.what();
        }
        return "";
    }

    // Lienzo de una capa con un píxel en (fila, columna).
    std::string lienzoDeUnPixel(int fila, int columna, const std::string &color = "#FF0000") {
        return R"([{"id_capa": 1, "pixeles": [{"fila": )" + std::to_string(fila) + R"(, "columna": )" +
               std::to_string(columna) + R"(, "color": ")" + color + R"("}]}])";
    }

    // Creamos una obra con un píxel y la dejamos En Revisión. Devolvemos su id.
    int obraEnRevision(Sistema &sistema, int idArtista, const std::string &nombre) {
        const int id = sistema.crearObra(idArtista, nombre, lienzoDeUnPixel(0, 0)).id;
        sistema.enviarARevision(idArtista, id);
        return id;
    }

    // Creamos y evaluamos "cantidad" obras del artista con la misma decisión.
    void evaluarVarias(Sistema &sistema, int idArtista, int cantidad, EstadoObra decision) {
        for (int i = 0; i < cantidad; ++i) {
            const int id = obraEnRevision(sistema, idArtista, "Serie " + std::to_string(i + 1));
            sistema.evaluarObra(ADMIN, id, decision);
        }
    }

    // ------------------------------------------------------------------------------------------

    void probarArranque(Contador &c) {
        std::cout << "\n-- Arranque y administrador --\n";
        Sistema sistema;
        const Usuario *admin = sistema.usuarios().buscar(ADMIN);
        c.verificar(admin != nullptr && admin->esAdministrador() && sistema.usuarios().cantidad() == 1,
                    "al arrancar el BST tiene solo al administrador (id 0)");
        c.verificar(admin->correo == "pixeladmin@pixelart.org" && admin->contrasena == "VD2026",
                    "el administrador usa las credenciales del enunciado");
        c.verificar(admin->cartera == nullptr && sistema.carteras().estaVacia(),
                    "el administrador no tiene cartera y la Lista de Listas empieza vacía");
        c.verificar(sistema.bitacora().estaVacio(), "la bitácora AVL empieza vacía");

        const Usuario &sesion = sistema.iniciarSesion("  PixelAdmin@PixelArt.org ", "VD2026");
        c.verificar(sesion.id == ADMIN && sesion.esAdministrador(),
                    "el administrador inicia sesión (el correo no distingue mayúsculas ni espacios)");
        c.verificar(lanza(TipoError::CredencialesInvalidas, [&] { sistema.iniciarSesion("pixeladmin@pixelart.org", "vd2026"); }),
                    "una contraseña incorrecta lanza CredencialesInvalidas (distingue mayúsculas)");
        c.verificar(lanza(TipoError::CredencialesInvalidas, [&] { sistema.iniciarSesion("nadie@pixelart.org", "VD2026"); }),
                    "un correo que no existe también lanza CredencialesInvalidas");
        c.verificar(mensajeDe([&] { sistema.iniciarSesion("nadie@pixelart.org", "x"); }) ==
                    mensajeDe([&] { sistema.iniciarSesion("pixeladmin@pixelart.org", "x"); }),
                    "el mensaje no revela si el correo existe");
        c.verificar(tipoErrorAClave(TipoError::NoEncontrado) == "NO_ENCONTRADO" &&
                    tipoErrorAClave(TipoError::SinPermiso) == "SIN_PERMISO",
                    "cada tipo de error tiene su clave para la API");
    }

    void probarRegistroAutonomo(Contador &c) {
        std::cout << "\n-- Registro autónomo de artistas --\n";
        Sistema sistema;
        const Usuario &ana = sistema.registrarArtista("  Ana Pixel  ", "Ana@Pixel.com", "clave1");
        c.verificar(ana.id == 1 && ana.rol == Rol::Artista, "el primer artista recibe el id 1 y el rol Artista");
        c.verificar(ana.nombre == "Ana Pixel" && ana.correo == "ana@pixel.com",
                    "guardamos el nombre sin espacios y el correo normalizado");
        c.verificar(ana.cartera != nullptr && ana.cartera == sistema.carteras().buscarArtista(1),
                    "el usuario del BST apunta a su nodo en la cabecera de la Lista de Listas");
        c.verificar(ana.cartera->nombre == "Ana Pixel", "la cabecera muestra el mismo nombre del artista");
        c.verificar(sistema.usuarios().cantidad() == 2 && sistema.carteras().cantidadArtistas() == 1,
                    "el BST y la cabecera crecen juntos");

        const Usuario &beto = sistema.registrarArtista("Beto", "beto@pixel.com", "clave2");
        c.verificar(beto.id == 2, "el siguiente artista recibe el id 2 (mayor id + 1)");
        c.verificar(sistema.iniciarSesion("ANA@pixel.com", "clave1").id == 1, "el artista registrado inicia sesión");

        c.verificar(lanza(TipoError::Conflicto, [&] { sistema.registrarArtista("Otra", "ana@PIXEL.com", "x"); }),
                    "un correo repetido lanza Conflicto");
        c.verificar(lanza(TipoError::Conflicto, [&] { sistema.registrarArtista("Falso", "pixeladmin@pixelart.org", "x"); }),
                    "nadie puede registrarse con el correo del administrador");
        c.verificar(lanza(TipoError::DatosInvalidos, [&] { sistema.registrarArtista("Sin arroba", "correo.com", "x"); }),
                    "un correo mal formado lanza DatosInvalidos");
        c.verificar(lanza(TipoError::DatosInvalidos, [&] { sistema.registrarArtista("   ", "vacio@pixel.com", "x"); }),
                    "un nombre vacío lanza DatosInvalidos");
        c.verificar(lanza(TipoError::DatosInvalidos, [&] { sistema.registrarArtista("Sin clave", "clave@pixel.com", ""); }),
                    "una contraseña vacía lanza DatosInvalidos");
        c.verificar(sistema.usuarios().cantidad() == 3 && sistema.carteras().cantidadArtistas() == 2,
                    "los registros rechazados no dejan usuarios ni carteras a medias");
    }

    void probarGestionUsuarios(Contador &c) {
        std::cout << "\n-- Registro manual, búsqueda y carga masiva (administrador) --\n";
        Sistema sistema;
        const int ana = sistema.registrarArtista("Ana", "ana@pixel.com", "1").id;

        c.verificar(lanza(TipoError::SinPermiso, [&] { sistema.registrarUsuario(ana, 70, "X", "x@pixel.com", "1"); }),
                    "un artista no puede registrar usuarios manualmente");
        const Usuario &manual = sistema.registrarUsuario(ADMIN, 50, "Manual", "manual@pixel.com", "1");
        c.verificar(manual.id == 50 && manual.cartera == sistema.carteras().buscarArtista(50),
                    "el administrador registra un artista con el id que indique y su cartera");
        c.verificar(sistema.registrarUsuario(ADMIN, Sistema::ID_AUTOMATICO, "Auto", "auto@pixel.com", "1").id == 51,
                    "con ID_AUTOMATICO el id es el mayor + 1 (51)");
        c.verificar(lanza(TipoError::Conflicto, [&] { sistema.registrarUsuario(ADMIN, 50, "Y", "y@pixel.com", "1"); }),
                    "un id repetido lanza Conflicto");
        c.verificar(lanza(TipoError::Conflicto, [&] { sistema.registrarUsuario(ADMIN, 0, "Y", "y@pixel.com", "1"); }),
                    "el id 0 ya es del administrador");
        c.verificar(lanza(TipoError::DatosInvalidos, [&] { sistema.registrarUsuario(ADMIN, -5, "Y", "y@pixel.com", "1"); }),
                    "un id negativo lanza DatosInvalidos");

        c.verificar(sistema.buscarUsuario(ADMIN, 50).nombre == "Manual", "el administrador busca por id");
        c.verificar(sistema.buscarUsuarioPorCorreo(ADMIN, "AUTO@pixel.com").id == 51, "el administrador busca por correo");
        c.verificar(lanza(TipoError::NoEncontrado, [&] { sistema.buscarUsuario(ADMIN, 999); }),
                    "buscar un id que no existe lanza NoEncontrado");
        c.verificar(lanza(TipoError::SinPermiso, [&] { sistema.buscarUsuario(ana, 50); }),
                    "un artista no puede buscar usuarios");

        const std::string json = R"([
            {"id": 180, "nombre": "Jens Pablo", "correo": "jens@example.com", "contrasena": "12345"},
            {"id": 20, "nombre": "Lucía", "correo": "lucia@example.com", "contrasena": "abc"},
            {"id": 50, "nombre": "Repetido", "correo": "rep@example.com", "contrasena": "abc"},
            {"id": 90, "nombre": "Correo de Ana", "correo": "ana@pixel.com", "contrasena": "abc"}
        ])";
        c.verificar(lanza(TipoError::SinPermiso, [&] { sistema.cargarUsuariosJson(ana, json); }),
                    "un artista no puede hacer la carga masiva");
        const ResultadoCarga resultado = sistema.cargarUsuariosJson(ADMIN, json);
        c.verificar(resultado.total == 4 && resultado.insertados == 2 && resultado.rechazados == 2,
                    "la carga masiva inserta 2 y rechaza el id repetido y el correo repetido");
        const Usuario *jens = sistema.usuarios().buscar(180);
        c.verificar(jens != nullptr && jens->cartera == sistema.carteras().buscarArtista(180),
                    "cada artista de la carga masiva queda con su cartera enlazada");
        c.verificar(sistema.iniciarSesion("jens@example.com", "12345").id == 180,
                    "un artista de la carga masiva inicia sesión");
        c.verificar(sistema.registrarArtista("Nuevo", "nuevo@pixel.com", "1").id == 181,
                    "después de la carga, el registro autónomo sigue con el mayor id + 1 (181)");
        c.verificar(lanza(TipoError::DatosInvalidos, [&] { sistema.cargarUsuariosJson(ADMIN, "{no es json"); }),
                    "un archivo que no es JSON lanza DatosInvalidos");
        c.verificar(sistema.usuarios().cantidad() == sistema.carteras().cantidadArtistas() + 1,
                    "el BST tiene exactamente un usuario más que la cabecera (el administrador)");
    }

    void probarActualizarCuenta(Contador &c) {
        std::cout << "\n-- Gestión de cuenta del artista --\n";
        Sistema sistema;
        const int ana = sistema.registrarArtista("Ana", "ana@pixel.com", "1").id;
        sistema.registrarArtista("Beto", "beto@pixel.com", "2");

        const Usuario &cambiada = sistema.actualizarCuenta(ana, "  Ana María ", "", "nueva");
        c.verificar(cambiada.nombre == "Ana María" && cambiada.correo == "ana@pixel.com",
                    "cambiamos solo los campos que vienen llenos");
        c.verificar(sistema.carteras().buscarArtista(ana)->nombre == "Ana María",
                    "el nombre nuevo también se ve en la cabecera de la Lista de Listas");
        c.verificar(sistema.iniciarSesion("ana@pixel.com", "nueva").id == ana &&
                    lanza(TipoError::CredencialesInvalidas, [&] { sistema.iniciarSesion("ana@pixel.com", "1"); }),
                    "después del cambio solo sirve la contraseña nueva");
        sistema.actualizarCuenta(ana, "", "ANA.MARIA@pixel.com", "");
        c.verificar(sistema.iniciarSesion("ana.maria@pixel.com", "nueva").id == ana, "el artista cambia su correo");
        c.verificar(lanza(TipoError::Conflicto, [&] { sistema.actualizarCuenta(ana, "", "beto@pixel.com", ""); }),
                    "no puede tomar el correo de otro usuario");
        c.verificar(lanza(TipoError::DatosInvalidos, [&] { sistema.actualizarCuenta(ana, "Otro", "malo", ""); }),
                    "un correo inválido lanza DatosInvalidos");
        c.verificar(sistema.usuarios().buscar(ana)->nombre == "Ana María",
                    "si un campo falla no cambiamos ninguno (el nombre sigue igual)");
        c.verificar(lanza(TipoError::DatosInvalidos, [&] { sistema.actualizarCuenta(ana, "   ", "", ""); }),
                    "un nombre de solo espacios lanza DatosInvalidos");
        c.verificar(lanza(TipoError::SinPermiso, [&] { sistema.actualizarCuenta(ADMIN, "Otro", "", "x"); }),
                    "las credenciales del administrador no se cambian");
    }

    void probarGaleria(Contador &c) {
        std::cout << "\n-- Galería: crear, editar, importar y exportar obras --\n";
        Sistema sistema;
        const int ana = sistema.registrarArtista("Ana", "ana@pixel.com", "1").id;
        const int beto = sistema.registrarArtista("Beto", "beto@pixel.com", "2").id;

        const Obra &blanca = sistema.crearObra(ana, "  Atardecer ");
        c.verificar(blanca.id == 1 && blanca.codigo() == "ART-001" && blanca.nombre == "Atardecer",
                    "la primera obra recibe ART-001 y el nombre sin espacios");
        c.verificar(blanca.estado == EstadoObra::Borrador && blanca.idArtista == ana, "la obra nace en Borrador");
        c.verificar(blanca.lienzo->estaVacia() && blanca.lienzo->alto() == 16 && blanca.lienzo->ancho() == 16,
                    "un lienzo en blanco mide 16 x 16 por defecto");
        c.verificar(sistema.crearObra(ana, "Retrato", "", 8, 32).lienzo->ancho() == 32,
                    "podemos indicar el tamaño del lienzo en blanco");

        const std::string capas = R"([
            {"id_capa": 2, "pixeles": [{"fila": 1, "columna": 1, "color": "#00FF00"}]},
            {"id_capa": 1, "pixeles": [{"fila": 1, "columna": 1, "color": "#FF0000"},
                                       {"fila": 20, "columna": 3, "color": "#0000ff"}]}
        ])";
        const Obra &importada = sistema.crearObra(ana, "Importada", capas);
        c.verificar(importada.lienzo->cantidadPixeles() == 2 && importada.lienzo->obtenerColor(1, 1) == "#00FF00",
                    "importamos el JSON de capas y gana la capa con mayor id_capa");
        c.verificar(importada.lienzo->alto() == 21, "si el JSON pinta fuera de 16 x 16, el lienzo crece");

        const int siguiente = sistema.carteras().siguienteIdObra();
        c.verificar(lanza(TipoError::DatosInvalidos, [&] { sistema.crearObra(ana, "Rota", "[{\"id_capa\": 1}]"); }),
                    "un lienzo JSON inválido lanza DatosInvalidos");
        c.verificar(sistema.carteras().siguienteIdObra() == siguiente, "la obra rechazada no gasta un id");
        c.verificar(lanza(TipoError::DatosInvalidos, [&] { sistema.crearObra(ana, "   "); }),
                    "una obra sin nombre lanza DatosInvalidos");
        c.verificar(lanza(TipoError::DatosInvalidos, [&] { sistema.crearObra(ana, "Cero", "", 0, 10); }) &&
                    lanza(TipoError::DatosInvalidos, [&] { sistema.crearObra(ana, "Enorme", "", 10, 1025); }),
                    "el tamaño del lienzo debe estar entre 1 y 1024");
        c.verificar(lanza(TipoError::SinPermiso, [&] { sistema.crearObra(ADMIN, "Del admin"); }),
                    "el administrador no crea obras");
        c.verificar(lanza(TipoError::NoEncontrado, [&] { sistema.crearObra(77, "Fantasma"); }),
                    "un artista que no existe lanza NoEncontrado");

        sistema.pintarPixel(ana, blanca.id, 2, 3, "#abc");
        c.verificar(blanca.lienzo->obtenerColor(2, 3) == "#AABBCC", "el dueño pinta un píxel (color normalizado)");
        sistema.pintarPixel(ana, blanca.id, 2, 3, "#123456");
        c.verificar(blanca.lienzo->obtenerColor(2, 3) == "#123456" && blanca.lienzo->cantidadPixeles() == 1,
                    "pintar una celda ya pintada solo cambia su color");
        c.verificar(lanza(TipoError::DatosInvalidos, [&] { sistema.pintarPixel(ana, blanca.id, 0, 0, "rojo"); }) &&
                    lanza(TipoError::DatosInvalidos, [&] { sistema.pintarPixel(ana, blanca.id, -1, 0, "#FF0000"); }),
                    "un color o una coordenada inválidos lanzan DatosInvalidos");
        c.verificar(lanza(TipoError::SinPermiso, [&] { sistema.pintarPixel(beto, blanca.id, 0, 0, "#FF0000"); }),
                    "otro artista no puede pintar en una obra ajena");
        c.verificar(lanza(TipoError::NoEncontrado, [&] { sistema.pintarPixel(ana, 999, 0, 0, "#FF0000"); }),
                    "pintar en una obra que no existe lanza NoEncontrado");
        sistema.borrarPixel(ana, blanca.id, 2, 3);
        sistema.borrarPixel(ana, blanca.id, 2, 3);
        c.verificar(blanca.lienzo->estaVacia(), "el dueño borra un píxel; borrar una celda vacía no es error");

        sistema.guardarLienzo(ana, blanca.id, lienzoDeUnPixel(4, 5, "#FFFFFF"));
        c.verificar(blanca.lienzo->cantidadPixeles() == 1 && blanca.lienzo->obtenerColor(4, 5) == "#FFFFFF",
                    "guardar el lienzo reemplaza todos los píxeles");
        c.verificar(blanca.lienzo->alto() == 16, "al guardar se conserva el tamaño del lienzo");
        c.verificar(lanza(TipoError::DatosInvalidos, [&] { sistema.guardarLienzo(ana, blanca.id, "[{]"); }) &&
                    blanca.lienzo->obtenerColor(4, 5) == "#FFFFFF",
                    "si el JSON a guardar es inválido el lienzo no cambia");

        const nlohmann::json exportado = nlohmann::json::parse(sistema.exportarLienzo(ana, blanca.id));
        c.verificar(exportado.is_array() && exportado[0]["pixeles"][0]["fila"] == 4 &&
                    exportado[0]["pixeles"][0]["color"] == "#FFFFFF",
                    "exportamos el lienzo con el formato de capas del enunciado");
        c.verificar(sistema.exportarLienzo(ADMIN, blanca.id) == sistema.exportarLienzo(ana, blanca.id),
                    "el administrador también puede exportar cualquier lienzo");
        c.verificar(lanza(TipoError::SinPermiso, [&] { sistema.exportarLienzo(beto, blanca.id); }),
                    "otro artista no puede exportar una obra ajena");

        const int borrador = sistema.crearObra(ana, "Para borrar").id;
        sistema.eliminarObra(ana, borrador);
        c.verificar(sistema.carteras().buscarObra(borrador) == nullptr, "el dueño elimina un borrador");
        c.verificar(lanza(TipoError::NoEncontrado, [&] { sistema.eliminarObra(ana, borrador); }),
                    "eliminar dos veces la misma obra lanza NoEncontrado");
    }

    void probarEnvioARevision(Contador &c) {
        std::cout << "\n-- Envío a revisión --\n";
        Sistema sistema;
        const int ana = sistema.registrarArtista("Ana", "ana@pixel.com", "1").id;
        const int beto = sistema.registrarArtista("Beto", "beto@pixel.com", "2").id;
        const int vacia = sistema.crearObra(ana, "Vacía").id;
        c.verificar(lanza(TipoError::Conflicto, [&] { sistema.enviarARevision(ana, vacia); }),
                    "no dejamos enviar un lienzo vacío");

        const int obra = sistema.crearObra(ana, "Lista", lienzoDeUnPixel(0, 0)).id;
        c.verificar(lanza(TipoError::SinPermiso, [&] { sistema.enviarARevision(beto, obra); }),
                    "solo el dueño envía su obra a revisión");
        c.verificar(sistema.enviarARevision(ana, obra).estado == EstadoObra::EnRevision,
                    "la obra pasa de Borrador a En Revisión");
        c.verificar(lanza(TipoError::Conflicto, [&] { sistema.enviarARevision(ana, obra); }),
                    "no se envía dos veces");
        c.verificar(lanza(TipoError::Conflicto, [&] { sistema.pintarPixel(ana, obra, 1, 1, "#000000"); }) &&
                    lanza(TipoError::Conflicto, [&] { sistema.borrarPixel(ana, obra, 0, 0); }) &&
                    lanza(TipoError::Conflicto, [&] { sistema.guardarLienzo(ana, obra, "[]"); }),
                    "una obra En Revisión ya no se edita");
        c.verificar(lanza(TipoError::Conflicto, [&] { sistema.eliminarObra(ana, obra); }),
                    "una obra En Revisión ya no se elimina");
        c.verificar(mensajeDe([&] { sistema.pintarPixel(ana, obra, 1, 1, "#000000"); }).find("En Revisión") !=
                    std::string::npos,
                    "el mensaje explica en qué estado está la obra");

        const nlohmann::json pendientes = nlohmann::json::parse(sistema.obrasJson(ADMIN, EstadoObra::EnRevision));
        c.verificar(pendientes.size() == 1 && pendientes[0]["id"] == obra && pendientes[0]["nombreArtista"] == "Ana",
                    "el administrador ve la obra en su lista de pendientes");
        c.verificar(lanza(TipoError::SinPermiso, [&] { sistema.obrasJson(ana, EstadoObra::EnRevision); }),
                    "un artista no ve la lista de pendientes");
    }

    void probarEvaluacion(Contador &c) {
        std::cout << "\n-- Evaluación del administrador y bitácora AVL --\n";
        Sistema sistema;
        const int ana = sistema.registrarArtista("Ana", "ana@pixel.com", "1").id;
        const int borrador = sistema.crearObra(ana, "Sin enviar", lienzoDeUnPixel(1, 1)).id;
        const int primera = obraEnRevision(sistema, ana, "Primera");
        const int segunda = obraEnRevision(sistema, ana, "Segunda");

        c.verificar(lanza(TipoError::SinPermiso, [&] { sistema.evaluarObra(ana, primera, EstadoObra::Aceptado); }),
                    "un artista no puede evaluar obras");
        c.verificar(lanza(TipoError::Conflicto, [&] { sistema.evaluarObra(ADMIN, borrador, EstadoObra::Aceptado); }),
                    "no se evalúa una obra que sigue en Borrador");
        c.verificar(lanza(TipoError::DatosInvalidos, [&] { sistema.evaluarObra(ADMIN, primera, EstadoObra::Borrador); }),
                    "la decisión solo puede ser Aceptado o Rechazado");
        c.verificar(lanza(TipoError::NoEncontrado, [&] { sistema.evaluarObra(ADMIN, 999, EstadoObra::Aceptado); }),
                    "evaluar una obra que no existe lanza NoEncontrado");
        c.verificar(sistema.bitacora().estaVacio(), "las evaluaciones fallidas no tocan la bitácora");

        // Evaluamos la segunda antes que la primera: el AVL ordena por id, no por orden de evaluación.
        const NodoAVL &nodoSegunda = sistema.evaluarObra(ADMIN, segunda, EstadoObra::Rechazado);
        const NodoAVL &nodoPrimera = sistema.evaluarObra(ADMIN, primera, EstadoObra::Aceptado);
        c.verificar(nodoPrimera.idObra == primera && nodoPrimera.estado == EstadoObra::Aceptado &&
                    nodoPrimera.nombre == "Primera" && nodoPrimera.idArtista == ana,
                    "la obra aceptada entra al AVL con su id, nombre, estado y artista");
        c.verificar(nodoSegunda.estado == EstadoObra::Rechazado, "las rechazadas también entran a la bitácora");
        c.verificar(nodoSegunda.ordenEvaluacion == 1 && nodoPrimera.ordenEvaluacion == 2,
                    "la bitácora guarda el orden en que el administrador evaluó");

        const Obra *enLista = sistema.carteras().buscarObra(primera);
        c.verificar(enLista != nullptr && enLista->estado == EstadoObra::Aceptado,
                    "la obra evaluada NO sale de la Lista de Listas: solo cambia su estado");
        c.verificar(sistema.carteras().buscarObra(segunda)->estado == EstadoObra::Rechazado,
                    "la rechazada también se queda en la cartera con su estado");
        c.verificar(sistema.carteras().cantidadObras() == 3, "la cartera conserva sus tres obras");

        c.verificar(lanza(TipoError::Conflicto, [&] { sistema.evaluarObra(ADMIN, primera, EstadoObra::Rechazado); }) &&
                    lanza(TipoError::Conflicto, [&] { sistema.evaluarObra(ADMIN, segunda, EstadoObra::Aceptado); }),
                    "una obra evaluada no se vuelve a evaluar");
        c.verificar(sistema.bitacora().cantidad() == 2 && sistema.bitacora().contarPorEstado(EstadoObra::Aceptado) == 1,
                    "la bitácora tiene 2 obras: 1 aceptada y 1 rechazada");
        c.verificar(lanza(TipoError::Conflicto, [&] { sistema.pintarPixel(ana, primera, 0, 0, "#000000"); }),
                    "una obra evaluada ya no se edita");
        c.verificar(nlohmann::json::parse(sistema.obrasJson(ADMIN, EstadoObra::EnRevision)).empty(),
                    "después de evaluar ya no quedan pendientes");
        c.verificar(nlohmann::json::parse(sistema.obrasJson(ADMIN)).size() == 3,
                    "la vista general del administrador muestra todas las obras");
    }

    void probarSemaforo(Contador &c) {
        std::cout << "\n-- Semáforo según obras aprobadas --\n";
        Sistema sistema;
        const int ana = sistema.registrarArtista("Ana", "ana@pixel.com", "1").id;
        const Usuario &usuario = *sistema.usuarios().buscar(ana);

        c.verificar(usuario.semaforo() == Semaforo::Amarillo && usuario.obrasAprobadas() == 0,
                    "un artista nuevo empieza en amarillo con 0 aprobadas");
        evaluarVarias(sistema, ana, 4, EstadoObra::Rechazado);
        obraEnRevision(sistema, ana, "Pendiente");
        sistema.crearObra(ana, "Borrador");
        c.verificar(usuario.semaforo() == Semaforo::Amarillo,
                    "las rechazadas, las pendientes y los borradores no cuentan para el semáforo");
        evaluarVarias(sistema, ana, 2, EstadoObra::Aceptado);
        c.verificar(usuario.obrasAprobadas() == 2 && usuario.semaforo() == Semaforo::Amarillo,
                    "con 2 aprobadas sigue en amarillo");
        evaluarVarias(sistema, ana, 1, EstadoObra::Aceptado);
        c.verificar(usuario.obrasAprobadas() == 3 && usuario.semaforo() == Semaforo::Azul,
                    "con 3 aprobadas pasa a azul al momento de evaluar");
        evaluarVarias(sistema, ana, 2, EstadoObra::Aceptado);
        c.verificar(usuario.semaforo() == Semaforo::Azul, "con 5 aprobadas sigue en azul");
        evaluarVarias(sistema, ana, 1, EstadoObra::Aceptado);
        c.verificar(usuario.obrasAprobadas() == 6 && usuario.semaforo() == Semaforo::Verde,
                    "con 6 aprobadas pasa a verde");

        const nlohmann::json json = nlohmann::json::parse(Sistema::usuarioJson(usuario));
        c.verificar(json["semaforo"] == "VERDE" && json["obrasAprobadas"] == 6 && json["totalObras"] == 12,
                    "el JSON del usuario lleva el semáforo, las aprobadas y el total de obras");
        c.verificar(!json.contains("contrasena"), "el JSON del usuario nunca incluye la contraseña");
        const nlohmann::json admin = nlohmann::json::parse(Sistema::usuarioJson(*sistema.usuarios().buscar(ADMIN)));
        c.verificar(admin["obrasAprobadas"].is_null() && admin["semaforo"] == "NO_APLICA",
                    "el administrador no tiene semáforo (N/A)");
        c.verificar(sistema.usuarios().generarDot().find(colorSemaforo(Semaforo::Verde)) != std::string::npos,
                    "el DOT del BST pinta al artista con el color de su semáforo");
    }

    void probarEliminarUsuario(Contador &c) {
        std::cout << "\n-- Eliminación de artistas --\n";
        Sistema sistema;
        // Armamos un BST donde 50 tiene dos hijos: 50 -> (30, 70), 70 -> (60, 80).
        for (int id : {50, 30, 70, 60, 80}) {
            sistema.registrarUsuario(ADMIN, id, "Artista " + std::to_string(id),
                                     "a" + std::to_string(id) + "@pixel.com", "1");
        }
        const int aceptada = obraEnRevision(sistema, 50, "Aceptada de 50");
        const int rechazada = obraEnRevision(sistema, 50, "Rechazada de 50");
        sistema.evaluarObra(ADMIN, aceptada, EstadoObra::Aceptado);
        sistema.evaluarObra(ADMIN, rechazada, EstadoObra::Rechazado);
        const int pendiente = obraEnRevision(sistema, 50, "Pendiente de 50");
        const int borrador = sistema.crearObra(50, "Borrador de 50").id;
        evaluarVarias(sistema, 60, 3, EstadoObra::Aceptado);

        c.verificar(lanza(TipoError::SinPermiso, [&] { sistema.eliminarUsuario(30, 50); }),
                    "un artista no puede eliminar usuarios");
        c.verificar(lanza(TipoError::SinPermiso, [&] { sistema.eliminarUsuario(ADMIN, ADMIN); }),
                    "nadie puede eliminar al administrador");
        c.verificar(lanza(TipoError::NoEncontrado, [&] { sistema.eliminarUsuario(ADMIN, 999); }),
                    "eliminar un id que no existe lanza NoEncontrado");

        const int bitacoraAntes = sistema.bitacora().cantidad();
        const int obrasLiberadas = sistema.eliminarUsuario(ADMIN, 50);
        c.verificar(obrasLiberadas == 4, "eliminar a 50 libera sus 4 obras");
        c.verificar(sistema.usuarios().buscar(50) == nullptr, "el artista sale del BST");
        c.verificar(sistema.carteras().buscarArtista(50) == nullptr, "su cartera sale de la cabecera circular");
        c.verificar(sistema.carteras().buscarObra(aceptada) == nullptr && sistema.carteras().buscarObra(pendiente) == nullptr &&
                    sistema.carteras().buscarObra(borrador) == nullptr,
                    "sus obras (con sus lienzos) se liberan de la Lista de Listas");
        c.verificar(sistema.bitacora().cantidad() == bitacoraAntes && sistema.bitacora().contiene(aceptada) &&
                    sistema.bitacora().contiene(rechazada),
                    "la bitácora AVL conserva el historial del artista eliminado");
        c.verificar(sistema.bitacora().buscar(aceptada)->nombre == "Aceptada de 50",
                    "el historial guarda sus datos aunque la obra ya no exista");
        c.verificar(nlohmann::json::parse(sistema.obrasJson(ADMIN, EstadoObra::EnRevision)).empty(),
                    "la obra que tenía pendiente desaparece de la lista de revisión");
        c.verificar(lanza(TipoError::CredencialesInvalidas, [&] { sistema.iniciarSesion("a50@pixel.com", "1"); }),
                    "el artista eliminado ya no puede iniciar sesión");

        // Al eliminar un nodo con dos hijos, el BST mueve nodos: los punteros a carteras siguen válidos.
        const Usuario *sesenta = sistema.usuarios().buscar(60);
        c.verificar(sesenta != nullptr && sesenta->cartera == sistema.carteras().buscarArtista(60) &&
                    sesenta->semaforo() == Semaforo::Azul,
                    "los demás artistas conservan su cartera y su semáforo (60 sigue en azul)");
        c.verificar(sistema.usuarios().cantidad() == 5 && sistema.carteras().cantidadArtistas() == 4,
                    "el BST y la cabecera siguen sincronizados (admin + 4 artistas)");

        const int nueva = sistema.crearObra(30, "Después de eliminar").id;
        c.verificar(nueva > borrador && !sistema.bitacora().contiene(nueva),
                    "los ids de obras no se reutilizan, así nunca chocan con la bitácora");
        c.verificar(sistema.registrarUsuario(ADMIN, 50, "Otra vez 50", "otra50@pixel.com", "1").cartera->cantidadObras == 0,
                    "el id liberado puede volver a registrarse con una cartera vacía");
    }

    void probarConsultas(Contador &c) {
        std::cout << "\n-- Consultas, recorridos y permisos de lectura --\n";
        Sistema sistema;
        const int ana = sistema.registrarArtista("Ana", "ana@pixel.com", "1").id;
        const int beto = sistema.registrarArtista("Beto", "beto@pixel.com", "2").id;
        const int obra = sistema.crearObra(ana, "Detalle", lienzoDeUnPixel(3, 4, "#00FF00")).id;

        const nlohmann::json detalle = nlohmann::json::parse(sistema.obraJson(ana, obra));
        c.verificar(detalle["codigo"] == "ART-001" && detalle["estado"] == "BORRADOR" && detalle["editable"] == true,
                    "el detalle trae código, estado y si se puede editar");
        c.verificar(detalle["lienzo"][0]["pixeles"][0]["columna"] == 4 && detalle["nombreArtista"] == "Ana",
                    "el detalle incluye el lienzo en formato de capas y el nombre del artista");
        c.verificar(sistema.obtenerObra(ADMIN, obra).id == obra, "el administrador puede ver cualquier obra");
        c.verificar(lanza(TipoError::SinPermiso, [&] { sistema.obraJson(beto, obra); }),
                    "un artista no ve el detalle de obras ajenas");

        c.verificar(nlohmann::json::parse(sistema.obrasDeArtistaJson(ana, ana)).size() == 1,
                    "el artista ve su galería");
        c.verificar(nlohmann::json::parse(sistema.obrasDeArtistaJson(ADMIN, beto)).empty(),
                    "el administrador ve la galería de cualquier artista");
        c.verificar(lanza(TipoError::SinPermiso, [&] { sistema.obrasDeArtistaJson(beto, ana); }),
                    "un artista no ve la galería de otro");
        c.verificar(lanza(TipoError::SinPermiso, [&] { sistema.obrasDeArtistaJson(ADMIN, ADMIN); }),
                    "el administrador no tiene galería");

        sistema.enviarARevision(ana, obra);
        sistema.evaluarObra(ADMIN, obra, EstadoObra::Aceptado);
        const nlohmann::json bst = nlohmann::json::parse(sistema.recorridoUsuariosJson(ADMIN, Recorrido::Inorden));
        c.verificar(bst.size() == 3 && bst[0]["id"] == 0 && bst[2]["id"] == beto,
                    "el recorrido inorden del BST sale ordenado por id");
        const nlohmann::json avl = nlohmann::json::parse(sistema.recorridoBitacoraJson(ADMIN, Recorrido::Preorden));
        c.verificar(avl.size() == 1 && avl[0]["codigo"] == "ART-001", "el recorrido del AVL trae las obras evaluadas");
        c.verificar(lanza(TipoError::SinPermiso, [&] { sistema.recorridoUsuariosJson(ana, Recorrido::Inorden); }) &&
                    lanza(TipoError::SinPermiso, [&] { sistema.recorridoBitacoraJson(ana, Recorrido::Postorden); }),
                    "los recorridos son solo del administrador");
    }

    void probarReportes(Contador &c) {
        std::cout << "\n-- Reportes Graphviz del sistema --\n";
        Sistema sistema;
        const int ana = sistema.registrarArtista("Ana", "ana@pixel.com", "1").id;
        const int beto = sistema.registrarArtista("Beto", "beto@pixel.com", "2").id;
        const int obra = sistema.crearObra(ana, "Corazón", R"([{"id_capa": 1, "pixeles": [
            {"fila": 0, "columna": 1, "color": "#E74C3C"}, {"fila": 0, "columna": 3, "color": "#E74C3C"},
            {"fila": 1, "columna": 0, "color": "#E74C3C"}, {"fila": 1, "columna": 2, "color": "#E74C3C"},
            {"fila": 1, "columna": 4, "color": "#E74C3C"}, {"fila": 2, "columna": 1, "color": "#C0392B"},
            {"fila": 2, "columna": 3, "color": "#C0392B"}, {"fila": 3, "columna": 2, "color": "#922B21"}]}])",
                                           5, 5).id;
        evaluarVarias(sistema, beto, 3, EstadoObra::Aceptado);
        evaluarVarias(sistema, ana, 1, EstadoObra::Rechazado);

        c.verificar(lanza(TipoError::SinPermiso, [&] { sistema.reporteUsuarios(ana); }) &&
                    lanza(TipoError::SinPermiso, [&] { sistema.reporteBitacora(ana); }) &&
                    lanza(TipoError::SinPermiso, [&] { sistema.reporteCarteras(ana); }),
                    "los reportes del BST, AVL y Lista de Listas son del administrador");
        c.verificar(lanza(TipoError::SinPermiso, [&] { sistema.reporteLienzo(beto, obra); }),
                    "un artista no grafica el lienzo de otro");

        if (!GeneradorGraphviz::graphvizDisponible()) {
            std::cout << "  [AVISO] Graphviz no está instalado: no generamos los SVG del sistema\n";
            return;
        }
        const ReporteGraphviz bst = sistema.reporteUsuarios(ADMIN);
        const ReporteGraphviz avl = sistema.reporteBitacora(ADMIN);
        const ReporteGraphviz lista = sistema.reporteCarteras(ADMIN);
        const ReporteGraphviz lienzo = sistema.reporteLienzo(ana, obra);
        c.verificar(bst.svg.find("<svg") != std::string::npos && avl.svg.find("<svg") != std::string::npos &&
                    lista.svg.find("<svg") != std::string::npos && lienzo.svg.find("<svg") != std::string::npos,
                    "los cuatro reportes devuelven el contenido del SVG");
        c.verificar(GeneradorGraphviz::leerArchivo(bst.rutaDot).find("digraph") != std::string::npos,
                    "el .dot queda guardado junto al SVG en reportes/");
        c.verificar(lienzo.rutaSvg.find("reporte_lienzo_ART-001") != std::string::npos,
                    "el reporte del lienzo se nombra con el código de la obra");
        c.verificar(sistema.reporteLienzo(ADMIN, obra).svg == lienzo.svg, "el administrador también grafica lienzos");
        std::cout << "  SVG del sistema en " << GeneradorGraphviz::directorioReportes()
                  << " (reporte_bst, reporte_avl, reporte_lista, reporte_lienzo_ART-001)\n";
    }
}

void probarSistemaPixelCanvas(Contador &contador) {
    std::cout << "\n===== Lógica del sistema (SistemaPixelCanvas) =====\n";
    probarArranque(contador);
    probarRegistroAutonomo(contador);
    probarGestionUsuarios(contador);
    probarActualizarCuenta(contador);
    probarGaleria(contador);
    probarEnvioARevision(contador);
    probarEvaluacion(contador);
    probarSemaforo(contador);
    probarEliminarUsuario(contador);
    probarConsultas(contador);
    probarReportes(contador);
}

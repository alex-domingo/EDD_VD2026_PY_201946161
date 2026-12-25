#include "servicios/EscenarioPrueba.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

#include <json.hpp>

#include "modelos/Publicacion.h"

namespace {
    using json = nlohmann::json;

    std::string unirRuta(const std::string &directorio, const std::string &archivo) {
        if (directorio.empty()) return archivo;
        const char ultimo = directorio.back();
        return (ultimo == '/' || ultimo == '\\') ? directorio + archivo : directorio + "/" + archivo;
    }

    // Leemos un campo de texto obligatorio del escenario.
    std::string texto(const json &objeto, const char *campo, const std::string &contexto) {
        if (!objeto.contains(campo) || !objeto.at(campo).is_string() || objeto.at(campo).get<std::string>().empty()) {
            throw std::runtime_error(contexto + ": falta el campo de texto \"" + campo + "\"");
        }
        return objeto.at(campo).get<std::string>();
    }

    // Buscamos el id de una obra por su clave. El valor guardado es [id de la obra, id del artista].
    json obraPorClave(const json &idsPorClave, const std::string &clave, const std::string &contexto) {
        if (!idsPorClave.contains(clave)) {
            throw std::runtime_error(contexto + " de " + clave + " no corresponde a ninguna obra del escenario");
        }
        return idsPorClave.at(clave);
    }

    // Comparamos los contadores del AVL antes y después de una inserción para saber qué rotó.
    std::string describirRotacion(const ConteoRotaciones &antes, const ConteoRotaciones &despues) {
        std::string descripcion;
        auto agregar = [&descripcion](int diferencia, const char *nombre) {
            if (diferencia <= 0) return;
            if (!descripcion.empty()) descripcion += " y ";
            descripcion += nombre;
        };
        agregar(despues.simpleDerecha - antes.simpleDerecha, "rotación simple a la derecha");
        agregar(despues.simpleIzquierda - antes.simpleIzquierda, "rotación simple a la izquierda");
        agregar(despues.dobleIzquierdaDerecha - antes.dobleIzquierdaDerecha, "rotación doble izquierda-derecha");
        agregar(despues.dobleDerechaIzquierda - antes.dobleDerechaIzquierda, "rotación doble derecha-izquierda");
        return descripcion.empty() ? "sin rotación" : descripcion;
    }
}

std::string EscenarioPrueba::directorioPredeterminado() {
#ifdef PIXEL_CANVAS_DIRECTORIO_DATOS_PRUEBA
    return PIXEL_CANVAS_DIRECTORIO_DATOS_PRUEBA;
#else
    return "datos-prueba";
#endif
}

std::string EscenarioPrueba::leerArchivo(const std::string &ruta) {
    std::ifstream archivo(ruta, std::ios::binary);
    if (!archivo) {
        throw std::runtime_error("No pudimos abrir " + ruta);
    }
    std::ostringstream contenido;
    contenido << archivo.rdbuf();
    return contenido.str();
}

ResumenEscenario EscenarioPrueba::cargar(SistemaPixelCanvas &sistema, const std::string &directorio) {
    const int admin = SistemaPixelCanvas::ID_ADMINISTRADOR;
    const json escenario = json::parse(leerArchivo(unirRuta(directorio, ARCHIVO_ESCENARIO)), nullptr, false);
    if (!escenario.is_object() || !escenario.contains("obras") || !escenario["obras"].is_array() ||
        !escenario.contains("evaluaciones") || !escenario["evaluaciones"].is_array()) {
        throw std::runtime_error(std::string(ARCHIVO_ESCENARIO) +
                                 " debe ser un objeto con \"usuarios\", \"obras\" y \"evaluaciones\"");
    }

    ResumenEscenario resumen;

    // 1. Usuarios: la misma carga masiva del panel del administrador.
    const std::string archivoUsuarios = texto(escenario, "usuarios", ARCHIVO_ESCENARIO);
    resumen.usuarios = sistema.cargarUsuariosJson(admin, leerArchivo(unirRuta(directorio, archivoUsuarios)));

    // 2. Obras: guardamos clave -> id en un objeto JSON para encontrarlas al evaluar.
    json idsPorClave = json::object();
    json enviarPorClave = json::object();
    for (const json &obra : escenario["obras"]) {
        const std::string clave = texto(obra, "clave", "Obra del escenario");
        const std::string contexto = "Obra " + clave;
        if (!obra.contains("artista") || !obra["artista"].is_number_integer()) {
            throw std::runtime_error(contexto + ": falta el id entero del \"artista\"");
        }
        if (idsPorClave.contains(clave)) {
            throw std::runtime_error(contexto + ": la clave está repetida");
        }
        const std::string lienzo = leerArchivo(unirRuta(directorio, texto(obra, "lienzo", contexto)));
        const Obra &creada = sistema.crearObra(obra["artista"].get<int>(), texto(obra, "nombre", contexto), lienzo);
        idsPorClave[clave] = json::array({creada.id, obra["artista"].get<int>()});
        enviarPorClave[clave] = obra.value("enviar", false);
        ++resumen.obrasCreadas;
    }

    // 3. Todas las obras que se van a evaluar pasan antes por En Revisión, como en la galería.
    for (const json &evaluacion : escenario["evaluaciones"]) {
        enviarPorClave[texto(evaluacion, "obra", "Evaluación del escenario")] = true;
    }
    for (const auto &[clave, enviar] : enviarPorClave.items()) {
        const json obra = obraPorClave(idsPorClave, clave, "La evaluación");
        if (enviar.get<bool>()) {
            sistema.enviarARevision(obra[1].get<int>(), obra[0].get<int>());
        } else {
            ++resumen.obrasEnBorrador;
        }
    }

    // 4. Evaluaciones en el orden del archivo: cada una entra al AVL y anotamos qué rotación hizo.
    std::ostringstream bitacora;
    for (const json &evaluacion : escenario["evaluaciones"]) {
        const std::string clave = texto(evaluacion, "obra", "Evaluación del escenario");
        const std::string decisionTexto = texto(evaluacion, "decision", "Evaluación de " + clave);
        EstadoObra decision;
        try {
            decision = estadoDesdeClave(decisionTexto);
        } catch (const std::invalid_argument &) {
            throw std::runtime_error("Evaluación de " + clave + ": decisión desconocida \"" + decisionTexto + "\"");
        }
        const ConteoRotaciones antes = sistema.bitacora().rotaciones();
        const NodoAVL &nodo = sistema.evaluarObra(admin, idsPorClave[clave][0].get<int>(), decision);
        bitacora << nodo.ordenEvaluacion << ". " << nodo.codigo() << " (" << clave << ") "
                 << estadoATexto(nodo.estado) << ": " << describirRotacion(antes, sistema.bitacora().rotaciones())
                 << "\n";
        ++resumen.obrasEvaluadas;
    }
    resumen.bitacora = bitacora.str();
    resumen.obrasEnRevision = resumen.obrasCreadas - resumen.obrasEnBorrador - resumen.obrasEvaluadas;

    // 5 y 6. Clientes y rutas: las mismas cargas masivas del panel del administrador.
    if (escenario.contains("clientes")) {
        const std::string archivo = texto(escenario, "clientes", ARCHIVO_ESCENARIO);
        resumen.clientes = sistema.cargarClientesJson(admin, leerArchivo(unirRuta(directorio, archivo)));
    }
    if (escenario.contains("rutas")) {
        const std::string archivo = texto(escenario, "rutas", ARCHIVO_ESCENARIO);
        resumen.rutas = sistema.cargarRutasTxt(admin, leerArchivo(unirRuta(directorio, archivo)));
    }

    // 7. Publicaciones en el orden del archivo, que decide cómo se divide el Árbol B. El precio va
    //    como texto para leerlo en centavos sin pasar por un double.
    if (escenario.contains("publicaciones")) {
        if (!escenario["publicaciones"].is_array()) {
            throw std::runtime_error(std::string(ARCHIVO_ESCENARIO) + ": \"publicaciones\" debe ser un arreglo");
        }
        for (const json &publicacion : escenario["publicaciones"]) {
            const std::string clave = texto(publicacion, "obra", "Publicación del escenario");
            const std::string contexto = "Publicación de " + clave;
            const json obra = obraPorClave(idsPorClave, clave, "La publicación");
            sistema.publicarObra(obra[1].get<int>(), obra[0].get<int>(),
                                 leerQuetzales(texto(publicacion, "precio", contexto)),
                                 texto(publicacion, "departamento", contexto));
            ++resumen.obrasEnVenta;
        }
    }
    return resumen;
}

#include "servicios/SistemaPixelCanvas.h"

#include <cctype>
#include <climits>
#include <utility>

#include <json.hpp>

// =============================================================================================
// Errores
// =============================================================================================

std::string tipoErrorAClave(TipoError tipo) {
    switch (tipo) {
        case TipoError::DatosInvalidos: return "DATOS_INVALIDOS";
        case TipoError::CredencialesInvalidas: return "CREDENCIALES_INVALIDAS";
        case TipoError::SinPermiso: return "SIN_PERMISO";
        case TipoError::NoEncontrado: return "NO_ENCONTRADO";
        case TipoError::Conflicto: return "CONFLICTO";
    }
    return "DESCONOCIDO";
}

ErrorSistema::ErrorSistema(TipoError tipo, const std::string &mensaje)
    : std::runtime_error(mensaje), tipoError(tipo) {
}

TipoError ErrorSistema::tipo() const {
    return tipoError;
}

namespace {
    using json_ordenado = nlohmann::ordered_json;

    const char *const MENSAJE_CREDENCIALES = "Correo o contraseña incorrectos";

    std::string recortar(const std::string &texto) {
        std::size_t inicio = 0;
        std::size_t fin = texto.size();
        while (inicio < fin && std::isspace(static_cast<unsigned char>(texto[inicio]))) ++inicio;
        while (fin > inicio && std::isspace(static_cast<unsigned char>(texto[fin - 1]))) --fin;
        return texto.substr(inicio, fin - inicio);
    }

    // Resumen de una obra para la API. Usamos los mismos campos que ListaDeListas::obrasDeArtistaJson
    // para que el frontend reciba siempre la misma forma.
    json_ordenado resumenObra(const NodoArtista &artista, const Obra &obra) {
        return {
            {"id", obra.id},
            {"codigo", obra.codigo()},
            {"nombre", obra.nombre},
            {"estado", estadoAClave(obra.estado)},
            {"estadoTexto", estadoATexto(obra.estado)},
            {"idArtista", artista.idArtista},
            {"nombreArtista", artista.nombre},
            {"pixeles", obra.lienzo->cantidadPixeles()},
            {"alto", obra.lienzo->alto()},
            {"ancho", obra.lienzo->ancho()},
        };
    }

    // Nombre de archivo para los reportes de lienzos: reporte_lienzo_ART-001.
    std::string nombreReporteLienzo(const Obra &obra) {
        return "reporte_lienzo_" + obra.codigo();
    }
}

// =============================================================================================
// Construcción
// =============================================================================================

SistemaPixelCanvas::SistemaPixelCanvas() {
    // El administrador entra al BST al arrancar y nunca tiene cartera (no produce obras).
    arbolUsuarios.insertar(ID_ADMINISTRADOR, NOMBRE_ADMINISTRADOR, CORREO_ADMINISTRADOR, CONTRASENA_ADMINISTRADOR,
                           Rol::Administrador);
}

// =============================================================================================
// Validaciones de rol y de propiedad
// =============================================================================================

const Usuario &SistemaPixelCanvas::exigirUsuario(int idUsuario) const {
    const Usuario *usuario = arbolUsuarios.buscar(idUsuario);
    if (usuario == nullptr) {
        throw ErrorSistema(TipoError::NoEncontrado, "No existe un usuario con id " + std::to_string(idUsuario));
    }
    return *usuario;
}

Usuario &SistemaPixelCanvas::exigirUsuario(int idUsuario) {
    return const_cast<Usuario &>(static_cast<const SistemaPixelCanvas *>(this)->exigirUsuario(idUsuario));
}

const Usuario &SistemaPixelCanvas::exigirAdministrador(int idUsuario) const {
    const Usuario *usuario = arbolUsuarios.buscar(idUsuario);
    // Si el solicitante no existe tampoco tiene permiso: respondemos lo mismo en ambos casos.
    if (usuario == nullptr || !usuario->esAdministrador()) {
        throw ErrorSistema(TipoError::SinPermiso, "Solo el administrador puede realizar esta operación");
    }
    return *usuario;
}

const Usuario &SistemaPixelCanvas::exigirArtista(int idUsuario) const {
    const Usuario &usuario = exigirUsuario(idUsuario);
    if (usuario.esAdministrador()) {
        throw ErrorSistema(TipoError::SinPermiso, "Esta operación es solo para artistas");
    }
    // Todo artista debe tener su nodo en la cabecera; si falta, las estructuras se desincronizaron.
    if (usuario.cartera == nullptr) {
        throw ErrorSistema(TipoError::Conflicto,
                           "El artista " + std::to_string(idUsuario) + " no tiene una cartera enlazada");
    }
    return usuario;
}

Usuario &SistemaPixelCanvas::exigirArtista(int idUsuario) {
    return const_cast<Usuario &>(static_cast<const SistemaPixelCanvas *>(this)->exigirArtista(idUsuario));
}

Obra &SistemaPixelCanvas::exigirObraPropia(int idArtista, int idObra) {
    exigirArtista(idArtista);
    Obra *obra = listaCarteras.buscarObra(idObra);
    if (obra == nullptr) {
        throw ErrorSistema(TipoError::NoEncontrado, "No existe la obra " + Obra::formatearCodigo(idObra));
    }
    if (obra->idArtista != idArtista) {
        throw ErrorSistema(TipoError::SinPermiso, "La obra " + obra->codigo() + " no pertenece a este artista");
    }
    return *obra;
}

const Obra &SistemaPixelCanvas::exigirObraVisible(int idSolicitante, int idObra) const {
    const Usuario &solicitante = exigirUsuario(idSolicitante);
    const Obra *obra = listaCarteras.buscarObra(idObra);
    if (obra == nullptr) {
        throw ErrorSistema(TipoError::NoEncontrado, "No existe la obra " + Obra::formatearCodigo(idObra));
    }
    if (!solicitante.esAdministrador() && obra->idArtista != idSolicitante) {
        throw ErrorSistema(TipoError::SinPermiso, "La obra " + obra->codigo() + " no pertenece a este artista");
    }
    return *obra;
}

Obra &SistemaPixelCanvas::exigirBorrador(int idArtista, int idObra, const std::string &accion) {
    Obra &obra = exigirObraPropia(idArtista, idObra);
    if (obra.estado != EstadoObra::Borrador) {
        throw ErrorSistema(TipoError::Conflicto, "No podemos " + accion + " la obra " + obra.codigo() +
                                                 " porque está en " + estadoATexto(obra.estado) +
                                                 "; solo se modifican obras en Borrador");
    }
    return obra;
}

// =============================================================================================
// Sesión y cuentas
// =============================================================================================

const Usuario &SistemaPixelCanvas::iniciarSesion(const std::string &correo, const std::string &contrasena) const {
    const Usuario *usuario = arbolUsuarios.buscarPorCorreo(correo);
    if (usuario == nullptr || usuario->contrasena != contrasena) {
        throw ErrorSistema(TipoError::CredencialesInvalidas, MENSAJE_CREDENCIALES);
    }
    return *usuario;
}

int SistemaPixelCanvas::siguienteIdUsuario() const {
    // En un BST el mayor id está en el nodo que queda más a la derecha.
    const NodoUsuario *nodo = arbolUsuarios.raiz();
    if (nodo == nullptr) {
        return 1;
    }
    while (nodo->derecho != nullptr) {
        nodo = nodo->derecho;
    }
    if (nodo->usuario.id == INT_MAX) {
        throw ErrorSistema(TipoError::Conflicto, "No quedan ids disponibles para registrar usuarios");
    }
    return nodo->usuario.id + 1;
}

const Usuario &SistemaPixelCanvas::insertarArtista(int id, const std::string &nombre, const std::string &correo,
                                                   const std::string &contrasena) {
    if (id == ID_AUTOMATICO) {
        id = siguienteIdUsuario();
    }

    // Validamos todo antes de tocar las estructuras. Separamos los repetidos (Conflicto) de los
    // datos mal formados (DatosInvalidos), porque la API responde distinto a cada caso.
    const std::string motivo = arbolUsuarios.motivoRechazo(id, nombre, correo, contrasena);
    if (!motivo.empty()) {
        const bool repetido = (id >= 0 && arbolUsuarios.buscar(id) != nullptr) ||
                              arbolUsuarios.buscarPorCorreo(correo) != nullptr;
        throw ErrorSistema(repetido ? TipoError::Conflicto : TipoError::DatosInvalidos, motivo);
    }
    if (listaCarteras.buscarArtista(id) != nullptr) {
        throw ErrorSistema(TipoError::Conflicto, "Ya existe una cartera de artista con id " + std::to_string(id));
    }

    // Primero creamos el nodo en la cabecera y luego el usuario del BST que apunta a él.
    // Si el BST fallara, quitamos la cartera para no dejar un artista a medias.
    NodoArtista *cartera = listaCarteras.agregarArtista(id, recortar(nombre));
    try {
        return *arbolUsuarios.insertar(id, nombre, correo, contrasena, Rol::Artista, cartera);
    } catch (const std::exception &error) {
        listaCarteras.eliminarArtista(id);
        throw ErrorSistema(TipoError::DatosInvalidos, error.what());
    }
}

const Usuario &SistemaPixelCanvas::registrarArtista(const std::string &nombre, const std::string &correo,
                                                    const std::string &contrasena) {
    return insertarArtista(ID_AUTOMATICO, nombre, correo, contrasena);
}

const Usuario &SistemaPixelCanvas::registrarUsuario(int idAdministrador, int id, const std::string &nombre,
                                                    const std::string &correo, const std::string &contrasena) {
    exigirAdministrador(idAdministrador);
    if (id < 0 && id != ID_AUTOMATICO) {
        throw ErrorSistema(TipoError::DatosInvalidos, "El id debe ser un número entero no negativo");
    }
    return insertarArtista(id, nombre, correo, contrasena);
}

const Usuario &SistemaPixelCanvas::actualizarCuenta(int idArtista, const std::string &nuevoNombre,
                                                    const std::string &nuevoCorreo,
                                                    const std::string &nuevaContrasena) {
    const Usuario *encontrado = arbolUsuarios.buscar(idArtista);
    if (encontrado != nullptr && encontrado->esAdministrador()) {
        throw ErrorSistema(TipoError::SinPermiso, "Las credenciales del administrador son fijas");
    }
    Usuario &usuario = exigirArtista(idArtista);

    // Validamos los tres campos antes de cambiar cualquiera, para no dejar la cuenta a medias.
    const std::string nombre = recortar(nuevoNombre);
    if (!nuevoNombre.empty() && nombre.empty()) {
        throw ErrorSistema(TipoError::DatosInvalidos, "El nombre no puede quedar vacío");
    }
    const std::string correo = normalizarCorreo(nuevoCorreo);
    if (!nuevoCorreo.empty()) {
        if (!correoValido(correo)) {
            throw ErrorSistema(TipoError::DatosInvalidos, "El correo \"" + nuevoCorreo + "\" no es válido");
        }
        const Usuario *dueno = arbolUsuarios.buscarPorCorreo(correo);
        if (dueno != nullptr && dueno->id != idArtista) {
            throw ErrorSistema(TipoError::Conflicto, "El correo " + correo + " ya está registrado");
        }
    }

    if (!nombre.empty()) {
        usuario.nombre = nombre;
        // El nombre también se muestra en la cabecera de la Lista de Listas.
        usuario.cartera->nombre = nombre;
    }
    if (!correo.empty()) {
        usuario.correo = correo;
    }
    if (!nuevaContrasena.empty()) {
        usuario.contrasena = nuevaContrasena;
    }
    return usuario;
}

// =============================================================================================
// Gestión de usuarios (administrador)
// =============================================================================================

ResultadoCarga SistemaPixelCanvas::cargarUsuariosJson(int idAdministrador, const std::string &json) {
    exigirAdministrador(idAdministrador);
    try {
        // Le pasamos la Lista de Listas para que cada artista válido quede con su cartera enlazada.
        return arbolUsuarios.cargarUsuariosJson(json, &listaCarteras);
    } catch (const std::invalid_argument &error) {
        throw ErrorSistema(TipoError::DatosInvalidos, error.what());
    }
}

const Usuario &SistemaPixelCanvas::buscarUsuario(int idAdministrador, int idUsuario) const {
    exigirAdministrador(idAdministrador);
    return exigirUsuario(idUsuario);
}

const Usuario &SistemaPixelCanvas::buscarUsuarioPorCorreo(int idAdministrador, const std::string &correo) const {
    exigirAdministrador(idAdministrador);
    const Usuario *usuario = arbolUsuarios.buscarPorCorreo(correo);
    if (usuario == nullptr) {
        throw ErrorSistema(TipoError::NoEncontrado, "No existe un usuario con el correo " + normalizarCorreo(correo));
    }
    return *usuario;
}

int SistemaPixelCanvas::eliminarUsuario(int idAdministrador, int idUsuario) {
    exigirAdministrador(idAdministrador);
    Usuario &usuario = exigirUsuario(idUsuario);
    if (usuario.esAdministrador()) {
        throw ErrorSistema(TipoError::SinPermiso, "No se puede eliminar al administrador");
    }

    // 1. Quitamos su cartera de la cabecera circular: la lista libera cada obra y su lienzo.
    //    Las obras evaluadas siguen en la bitácora porque el AVL guarda copias, no punteros.
    int obrasLiberadas = 0;
    if (usuario.cartera != nullptr) {
        obrasLiberadas = usuario.cartera->cantidadObras;
        listaCarteras.eliminarArtista(idUsuario);
        usuario.cartera = nullptr;
    }
    // 2. Quitamos al usuario del BST (hoja, un hijo o dos hijos).
    arbolUsuarios.eliminar(idUsuario);
    return obrasLiberadas;
}

// =============================================================================================
// Galería del artista
// =============================================================================================

const Obra &SistemaPixelCanvas::crearObra(int idArtista, const std::string &nombre, const std::string &lienzoJson,
                                          int filas, int columnas) {
    exigirArtista(idArtista);
    const std::string nombreLimpio = recortar(nombre);
    if (nombreLimpio.empty()) {
        throw ErrorSistema(TipoError::DatosInvalidos, "El nombre de la obra no puede estar vacío");
    }
    if (filas < 1 || columnas < 1 || filas > TAMANO_LIENZO_MAXIMO || columnas > TAMANO_LIENZO_MAXIMO) {
        throw ErrorSistema(TipoError::DatosInvalidos, "El lienzo debe medir entre 1 y " +
                                                      std::to_string(TAMANO_LIENZO_MAXIMO) +
                                                      " filas y columnas");
    }

    Obra *obra;
    try {
        // Si el JSON no es válido, la Lista de Listas no crea la obra ni gasta el id.
        obra = listaCarteras.agregarObra(idArtista, nombreLimpio, recortar(lienzoJson));
    } catch (const std::invalid_argument &error) {
        throw ErrorSistema(TipoError::DatosInvalidos, error.what());
    }
    // El tamaño es un mínimo: si el JSON importado pinta más lejos, el lienzo crece.
    obra->lienzo->establecerTamanoMinimo(filas, columnas);
    return *obra;
}

void SistemaPixelCanvas::pintarPixel(int idArtista, int idObra, int fila, int columna, const std::string &color) {
    Obra &obra = exigirBorrador(idArtista, idObra, "editar");
    try {
        obra.lienzo->insertar(fila, columna, color);
    } catch (const std::invalid_argument &error) {
        throw ErrorSistema(TipoError::DatosInvalidos, error.what());
    }
}

void SistemaPixelCanvas::borrarPixel(int idArtista, int idObra, int fila, int columna) {
    Obra &obra = exigirBorrador(idArtista, idObra, "editar");
    // Borrar una celda que ya estaba vacía no es un error: el resultado es el mismo.
    obra.lienzo->eliminar(fila, columna);
}

void SistemaPixelCanvas::guardarLienzo(int idArtista, int idObra, const std::string &lienzoJson) {
    Obra &obra = exigirBorrador(idArtista, idObra, "editar");
    try {
        // cargarDesdeJson trabaja sobre una matriz temporal: si falla, el lienzo no cambia.
        obra.lienzo->cargarDesdeJson(lienzoJson, true);
    } catch (const std::invalid_argument &error) {
        throw ErrorSistema(TipoError::DatosInvalidos, error.what());
    }
}

const Obra &SistemaPixelCanvas::enviarARevision(int idArtista, int idObra) {
    Obra &obra = exigirBorrador(idArtista, idObra, "enviar a revisión");
    if (obra.lienzo->estaVacia()) {
        throw ErrorSistema(TipoError::Conflicto,
                           "La obra " + obra.codigo() + " no tiene píxeles; pintamos algo antes de enviarla");
    }
    listaCarteras.cambiarEstado(idObra, EstadoObra::EnRevision);
    return obra;
}

void SistemaPixelCanvas::eliminarObra(int idArtista, int idObra) {
    exigirBorrador(idArtista, idObra, "eliminar");
    listaCarteras.eliminarObra(idObra);
}

const Obra &SistemaPixelCanvas::obtenerObra(int idSolicitante, int idObra) const {
    return exigirObraVisible(idSolicitante, idObra);
}

std::string SistemaPixelCanvas::obrasDeArtistaJson(int idSolicitante, int idArtista) const {
    const Usuario &solicitante = exigirUsuario(idSolicitante);
    if (!solicitante.esAdministrador() && idSolicitante != idArtista) {
        throw ErrorSistema(TipoError::SinPermiso, "Solo podemos ver nuestra propia galería");
    }
    exigirArtista(idArtista);
    return listaCarteras.obrasDeArtistaJson(idArtista);
}

std::string SistemaPixelCanvas::obraJson(int idSolicitante, int idObra) const {
    const Obra &obra = exigirObraVisible(idSolicitante, idObra);
    const NodoArtista *artista = listaCarteras.buscarArtista(obra.idArtista);
    json_ordenado detalle = resumenObra(*artista, obra);
    detalle["editable"] = obra.estado == EstadoObra::Borrador;
    detalle["lienzo"] = json_ordenado::parse(obra.lienzo->exportarJson(-1));
    return detalle.dump(2);
}

std::string SistemaPixelCanvas::exportarLienzo(int idSolicitante, int idObra) const {
    return exigirObraVisible(idSolicitante, idObra).lienzo->exportarJson();
}

// =============================================================================================
// Supervisión de obras (administrador)
// =============================================================================================

std::string SistemaPixelCanvas::obrasJson(int idAdministrador) const {
    exigirAdministrador(idAdministrador);
    json_ordenado obras = json_ordenado::array();
    listaCarteras.recorrerObras([&](const NodoArtista &artista, const Obra &obra) {
        obras.push_back(resumenObra(artista, obra));
    });
    return obras.dump(2);
}

std::string SistemaPixelCanvas::obrasJson(int idAdministrador, EstadoObra soloEstado) const {
    exigirAdministrador(idAdministrador);
    return listaCarteras.obrasPorEstadoJson(soloEstado);
}

const NodoAVL &SistemaPixelCanvas::evaluarObra(int idAdministrador, int idObra, EstadoObra decision) {
    exigirAdministrador(idAdministrador);
    if (decision != EstadoObra::Aceptado && decision != EstadoObra::Rechazado) {
        throw ErrorSistema(TipoError::DatosInvalidos, "La evaluación solo puede ser Aceptado o Rechazado");
    }
    Obra *obra = listaCarteras.buscarObra(idObra);
    if (obra == nullptr) {
        throw ErrorSistema(TipoError::NoEncontrado, "No existe la obra " + Obra::formatearCodigo(idObra));
    }
    if (obra->estado == EstadoObra::Borrador) {
        throw ErrorSistema(TipoError::Conflicto,
                           "La obra " + obra->codigo() + " sigue en Borrador; el artista aún no la envía a revisión");
    }
    if (obra->estado != EstadoObra::EnRevision) {
        throw ErrorSistema(TipoError::Conflicto, "La obra " + obra->codigo() + " ya fue evaluada (" +
                                                 estadoATexto(obra->estado) + ") y no se evalúa de nuevo");
    }
    // Revisamos el AVL antes de cambiar el estado, para no dejar una obra evaluada fuera de la bitácora.
    const std::string motivo = arbolBitacora.motivoRechazo(obra->id, obra->nombre, decision);
    if (!motivo.empty()) {
        throw ErrorSistema(TipoError::Conflicto, motivo);
    }

    // 1. La obra NO sale de la Lista de Listas: solo cambia su atributo de estado.
    listaCarteras.cambiarEstado(idObra, decision);
    // 2. Copiamos la obra a la bitácora AVL (aceptadas y rechazadas), que se rebalancea sola.
    //    El semáforo del artista se actualiza solo: cuenta las aceptadas de su cartera.
    try {
        return *arbolBitacora.registrarEvaluacion(*obra);
    } catch (const std::exception &error) {
        // No debería pasar porque ya validamos, pero si pasa dejamos la obra como estaba.
        obra->estado = EstadoObra::EnRevision;
        throw ErrorSistema(TipoError::Conflicto, error.what());
    }
}

// =============================================================================================
// Recorridos
// =============================================================================================

std::string SistemaPixelCanvas::recorridoUsuariosJson(int idAdministrador, Recorrido recorrido) const {
    exigirAdministrador(idAdministrador);
    return arbolUsuarios.recorridoJson(recorrido);
}

std::string SistemaPixelCanvas::recorridoBitacoraJson(int idAdministrador, Recorrido recorrido) const {
    exigirAdministrador(idAdministrador);
    return arbolBitacora.recorridoJson(recorrido);
}

// =============================================================================================
// Reportes Graphviz
// =============================================================================================

ReporteGraphviz SistemaPixelCanvas::reporteUsuarios(int idAdministrador) const {
    exigirAdministrador(idAdministrador);
    return GeneradorGraphviz::generarReporte(arbolUsuarios.generarDot(), "reporte_bst");
}

ReporteGraphviz SistemaPixelCanvas::reporteBitacora(int idAdministrador) const {
    exigirAdministrador(idAdministrador);
    return GeneradorGraphviz::generarReporte(arbolBitacora.generarDot(), "reporte_avl");
}

ReporteGraphviz SistemaPixelCanvas::reporteCarteras(int idAdministrador) const {
    exigirAdministrador(idAdministrador);
    return GeneradorGraphviz::generarReporte(listaCarteras.generarDot("Inventario de Arte (Lista de Listas)"),
                                             "reporte_lista");
}

ReporteGraphviz SistemaPixelCanvas::reporteLienzo(int idSolicitante, int idObra) const {
    const Obra &obra = exigirObraVisible(idSolicitante, idObra);
    const std::string dot = obra.lienzo->generarDot(obra.codigo() + " - " + obra.nombre);
    // Los lienzos grandes salen en la vista compacta y se dibujan como imagen (ver MatrizDispersa).
    if (obra.lienzo->requiereDibujoCompacto()) {
        return GeneradorGraphviz::generarReporteImagen(dot, nombreReporteLienzo(obra));
    }
    return GeneradorGraphviz::generarReporte(dot, nombreReporteLienzo(obra));
}

// =============================================================================================
// JSON de apoyo
// =============================================================================================

std::string SistemaPixelCanvas::usuarioJson(const Usuario &usuario, int sangria) {
    const int aprobadas = usuario.obrasAprobadas();
    const Semaforo semaforo = usuario.semaforo();
    json_ordenado datos = {
        {"id", usuario.id},
        {"nombre", usuario.nombre},
        {"correo", usuario.correo},
        {"rol", rolAClave(usuario.rol)},
        {"rolTexto", rolATexto(usuario.rol)},
        {"obrasAprobadas", nullptr},
        {"totalObras", nullptr},
        {"semaforo", semaforoAClave(semaforo)},
        {"semaforoTexto", semaforoATexto(semaforo)},
    };
    // El administrador no tiene cartera: dejamos sus contadores en null (la interfaz muestra N/A).
    if (aprobadas >= 0) {
        datos["obrasAprobadas"] = aprobadas;
        datos["totalObras"] = usuario.cartera != nullptr ? usuario.cartera->cantidadObras : 0;
    }
    return datos.dump(sangria);
}

// =============================================================================================
// Acceso de solo lectura
// =============================================================================================

const ArbolBST &SistemaPixelCanvas::usuarios() const {
    return arbolUsuarios;
}

const ListaDeListas &SistemaPixelCanvas::carteras() const {
    return listaCarteras;
}

const ArbolAVL &SistemaPixelCanvas::bitacora() const {
    return arbolBitacora;
}

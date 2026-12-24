#include "servicios/SistemaPixelCanvas.h"

#include <cctype>
#include <climits>
#include <utility>

#include <json.hpp>

#include "modelos/ObraJson.h"

// =============================================================================================
// Errores
// =============================================================================================

std::string tipoErrorAClave(TipoError tipo) {
    switch (tipo) {
        case TipoError::DatosInvalidos: return "DATOS_INVALIDOS";
        case TipoError::CredencialesInvalidas: return "CREDENCIALES_INVALIDAS";
        case TipoError::SinPermiso: return "SIN_PERMISO";
        case TipoError::CuentaBloqueada: return "CUENTA_BLOQUEADA";
        case TipoError::NoEncontrado: return "NO_ENCONTRADO";
        case TipoError::Conflicto: return "CONFLICTO";
        case TipoError::FueraDeCobertura: return "FUERA_DE_COBERTURA";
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
    const char *const MENSAJE_BLOQUEO = "La cuenta está bloqueada; hay que comunicarse con el administrador";

    std::string recortar(const std::string &texto) {
        std::size_t inicio = 0;
        std::size_t fin = texto.size();
        while (inicio < fin && std::isspace(static_cast<unsigned char>(texto[inicio]))) ++inicio;
        while (fin > inicio && std::isspace(static_cast<unsigned char>(texto[fin - 1]))) --fin;
        return texto.substr(inicio, fin - inicio);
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

    int obrasLiberadas = 0;
    if (usuario.cartera != nullptr) {
        // 1. El Árbol B apunta a las obras: sacamos las que están en venta antes de liberarlas.
        for (NodoObra *nodo = usuario.cartera->primeraObra; nodo != nullptr; nodo = nodo->siguiente) {
            if (nodo->obra->situacion == SituacionComercial::EnVenta) quitarDelMarketplace(*nodo->obra);
        }
        // 2. Quitamos su cartera de la cabecera circular: la lista libera cada obra y su lienzo.
        //    Las obras evaluadas siguen en la bitácora porque el AVL guarda copias, no punteros.
        obrasLiberadas = usuario.cartera->cantidadObras;
        listaCarteras.eliminarArtista(idUsuario);
        usuario.cartera = nullptr;
    }
    // 3. Quitamos al usuario del BST (hoja, un hijo o dos hijos).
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
    exigirUsuario(idSolicitante);
    const Obra *obra = listaCarteras.buscarObra(idObra);
    // Una obra en venta la puede ver cualquiera; las demás, solo su dueño y el administrador.
    if (obra != nullptr && obra->situacion == SituacionComercial::EnVenta) {
        return detalleObraJson(*obra);
    }
    return detalleObraJson(exigirObraVisible(idSolicitante, idObra));
}

std::string SistemaPixelCanvas::detalleObraJson(const Obra &obra) const {
    json_ordenado detalle = resumenObraJson(obra, listaCarteras.buscarArtista(obra.idArtista)->nombre);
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
        obras.push_back(resumenObraJson(obra, artista.nombre));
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
// Clientes
// =============================================================================================

const Cliente &SistemaPixelCanvas::exigirCliente(const std::string &dpi) const {
    const Cliente *cliente = tablaClientes.buscar(dpi);
    if (cliente == nullptr) {
        throw ErrorSistema(TipoError::NoEncontrado, "No existe un cliente con DPI " + normalizarDpi(dpi));
    }
    return *cliente;
}

const Cliente &SistemaPixelCanvas::exigirClienteActivo(const std::string &dpi) const {
    const Cliente &cliente = exigirCliente(dpi);
    if (cliente.bloqueado) {
        throw ErrorSistema(TipoError::CuentaBloqueada, MENSAJE_BLOQUEO);
    }
    return cliente;
}

const Cliente &SistemaPixelCanvas::iniciarSesionCliente(const std::string &dpi, const std::string &contrasena) const {
    const Cliente *cliente = tablaClientes.buscar(dpi);
    if (cliente == nullptr || cliente->contrasena != contrasena) {
        throw ErrorSistema(TipoError::CredencialesInvalidas, "DPI o contraseña incorrectos");
    }
    // Avisamos del bloqueo solo a quien conoce la contraseña.
    return exigirClienteActivo(dpi);
}

ResultadoCarga SistemaPixelCanvas::cargarClientesJson(int idAdministrador, const std::string &json) {
    exigirAdministrador(idAdministrador);
    try {
        return tablaClientes.cargarClientesJson(json);
    } catch (const std::invalid_argument &error) {
        throw ErrorSistema(TipoError::DatosInvalidos, error.what());
    }
}

const Cliente &SistemaPixelCanvas::bloquearCliente(int idAdministrador, const std::string &dpi) {
    exigirAdministrador(idAdministrador);
    const Cliente &cliente = exigirCliente(dpi);
    tablaClientes.bloquear(dpi);
    return cliente;
}

const Cliente &SistemaPixelCanvas::desbloquearCliente(int idAdministrador, const std::string &dpi) {
    exigirAdministrador(idAdministrador);
    const Cliente &cliente = exigirCliente(dpi);
    tablaClientes.desbloquear(dpi);
    return cliente;
}

std::string SistemaPixelCanvas::clientesJson(int idAdministrador) const {
    exigirAdministrador(idAdministrador);
    json_ordenado clientes = json_ordenado::array();
    tablaClientes.recorrer([&](int casilla, const Cliente &cliente) {
        json_ordenado datos = json_ordenado::parse(clienteJson(cliente, -1));
        datos["casilla"] = casilla;
        clientes.push_back(datos);
    });
    return clientes.dump(2);
}

std::string SistemaPixelCanvas::metricasClientesJson(int idAdministrador) const {
    exigirAdministrador(idAdministrador);
    const MetricasTablaHash metricas = tablaClientes.metricas();
    // Una posición por casilla, también las vacías: así se ve cómo se reparten las claves.
    json_ordenado distribucion = json_ordenado::array();
    for (int i = 0; i < metricas.capacidad; ++i) distribucion.push_back(0);
    int bloqueados = 0;
    tablaClientes.recorrer([&](int casilla, const Cliente &cliente) {
        distribucion[casilla] = distribucion[casilla].get<int>() + 1;
        if (cliente.bloqueado) ++bloqueados;
    });
    const json_ordenado datos = {
        {"cantidad", metricas.cantidad},
        {"capacidad", metricas.capacidad},
        {"factorCarga", metricas.factorCarga},
        {"factorCargaMaximo", TablaHash::FACTOR_CARGA_MAXIMO},
        {"colisiones", metricas.colisiones},
        {"casillasOcupadas", metricas.casillasOcupadas},
        {"cadenaMasLarga", metricas.cadenaMasLarga},
        {"bloqueados", bloqueados},
        {"distribucion", distribucion},
    };
    return datos.dump(2);
}

// =============================================================================================
// Red vial
// =============================================================================================

ResultadoCarga SistemaPixelCanvas::cargarRutasTxt(int idAdministrador, const std::string &contenido) {
    exigirAdministrador(idAdministrador);
    try {
        return grafoRutas.cargarRutasTxt(contenido);
    } catch (const std::invalid_argument &error) {
        throw ErrorSistema(TipoError::DatosInvalidos, error.what());
    }
}

bool SistemaPixelCanvas::registrarRuta(int idAdministrador, const std::string &origen, const std::string &destino,
                                       long long metros) {
    exigirAdministrador(idAdministrador);
    try {
        return grafoRutas.insertarRuta(origen, destino, metros);
    } catch (const std::invalid_argument &error) {
        throw ErrorSistema(TipoError::DatosInvalidos, error.what());
    }
}

std::string SistemaPixelCanvas::departamentosJson() const {
    json_ordenado nombres = json_ordenado::array();
    grafoRutas.recorrerDepartamentos([&](const NodoDepartamento &departamento) {
        nombres.push_back(departamento.nombre);
    });
    return nombres.dump(2);
}

const NodoDepartamento &SistemaPixelCanvas::exigirDepartamento(const std::string &nombre) const {
    if (recortar(nombre).empty()) {
        throw ErrorSistema(TipoError::DatosInvalidos, "Falta el departamento");
    }
    const NodoDepartamento *departamento = grafoRutas.buscarDepartamento(nombre);
    if (departamento == nullptr) {
        throw ErrorSistema(TipoError::DatosInvalidos, "El departamento \"" + recortar(nombre) +
                                                      "\" no está en la red vial que cargó el administrador");
    }
    return *departamento;
}

// =============================================================================================
// Marketplace
// =============================================================================================

const Obra &SistemaPixelCanvas::publicarObra(int idArtista, int idObra, long long precioCentavos,
                                             const std::string &departamentoOrigen) {
    Obra &obra = exigirObraPropia(idArtista, idObra);
    const NodoDepartamento &departamento = exigirDepartamento(departamentoOrigen);
    try {
        // Guardamos el nombre como está en la red vial, no como lo escribió el artista.
        obra.publicar(precioCentavos, departamento.nombre);
    } catch (const std::invalid_argument &error) {
        throw ErrorSistema(TipoError::DatosInvalidos, error.what());
    } catch (const std::logic_error &error) {
        throw ErrorSistema(TipoError::Conflicto, error.what());
    }
    // No puede estar repetida: una obra se publica una sola vez, y eso ya lo revisó obra.publicar.
    arbolMarketplace.insertar(obra, precioCentavos);
    return obra;
}

Obra &SistemaPixelCanvas::exigirObraEnVenta(int idObra) {
    return const_cast<Obra &>(static_cast<const SistemaPixelCanvas *>(this)->exigirObraEnVenta(idObra));
}

const Obra &SistemaPixelCanvas::exigirObraEnVenta(int idObra) const {
    const Obra *obra = listaCarteras.buscarObra(idObra);
    if (obra == nullptr) {
        throw ErrorSistema(TipoError::NoEncontrado, "No existe la obra " + Obra::formatearCodigo(idObra));
    }
    if (obra->situacion == SituacionComercial::Vendida) {
        throw ErrorSistema(TipoError::Conflicto, "La obra " + obra->codigo() + " ya se vendió");
    }
    if (obra->situacion != SituacionComercial::EnVenta) {
        throw ErrorSistema(TipoError::Conflicto, "La obra " + obra->codigo() + " no está en venta");
    }
    return *obra;
}

RutaMinima SistemaPixelCanvas::cotizarEnvio(const std::string &dpi, int idObra,
                                            const std::string &departamentoDestino) const {
    exigirClienteActivo(dpi);
    const Obra &obra = exigirObraEnVenta(idObra);
    const NodoDepartamento &destino = exigirDepartamento(departamentoDestino);

    RutaMinima ruta = grafoRutas.calcularRutaMinima(obra.departamentoOrigen, destino.nombre);
    if (!ruta.existe()) {
        throw ErrorSistema(TipoError::FueraDeCobertura,
                           destino.nombre + " está fuera de cobertura: no hay ruta desde " + obra.departamentoOrigen +
                           ". Podemos cambiar la dirección o buscar otra obra");
    }
    return ruta;
}

const Compra &SistemaPixelCanvas::comprarObra(const std::string &dpi, int idObra,
                                              const std::string &departamentoDestino) {
    // 1. Validamos todo y calculamos la ruta. Si algo falla, no hemos cambiado ninguna estructura.
    RutaMinima ruta = cotizarEnvio(dpi, idObra, departamentoDestino);
    const Cliente &cliente = exigirClienteActivo(dpi);
    Obra &obra = exigirObraEnVenta(idObra);
    exigirSinEventos(idObra);
    const std::string artista = listaCarteras.buscarArtista(obra.idArtista)->nombre;

    // 2. La obra sale del Árbol B y queda Vendida. Sigue Aceptada en la cartera del artista, así
    //    que su semáforo no cambia.
    arbolMarketplace.eliminar(obra.precioCentavos, obra.id);
    obra.marcarVendida();
    // 3. La bitácora agrega "vendida de [artista] a [comprador]".
    arbolBitacora.registrarVenta(obra.id, artista, cliente.nombre);
    // 4. Guardamos la compra con su ruta.
    return listaCompras.agregar(Compra{0, cliente.dpi, cliente.nombre, obra.id, obra.nombre, artista,
                                       obra.precioCentavos, std::move(ruta)});
}

void SistemaPixelCanvas::exigirSinEventos(int idObra) const {
    const std::string motivo = arbolBitacora.motivoRechazoEvento(idObra);
    if (!motivo.empty()) {
        throw ErrorSistema(TipoError::Conflicto, motivo);
    }
}

const NodoAVL &SistemaPixelCanvas::quitarDelMarketplace(Obra &obra) {
    exigirSinEventos(obra.id);
    arbolMarketplace.eliminar(obra.precioCentavos, obra.id);
    obra.marcarRetirada();
    return *arbolBitacora.registrarRetiro(obra.id);
}

const NodoAVL &SistemaPixelCanvas::retirarPublicacion(int idAdministrador, int idObra) {
    exigirAdministrador(idAdministrador);
    return quitarDelMarketplace(exigirObraEnVenta(idObra));
}

// ----- Consultas -----

std::string SistemaPixelCanvas::catalogoJson(long long precioMinimo, long long precioMaximo) const {
    if (precioMinimo < 0 || precioMinimo > precioMaximo) {
        throw ErrorSistema(TipoError::DatosInvalidos,
                           "El precio mínimo no puede ser negativo ni mayor que el precio máximo");
    }
    json_ordenado obras = json_ordenado::array();
    arbolMarketplace.buscarPorRango(precioMinimo, precioMaximo, [&](const Publicacion &publicacion) {
        const Obra &obra = *publicacion.obra;
        obras.push_back(resumenObraJson(obra, listaCarteras.buscarArtista(obra.idArtista)->nombre));
    });
    return obras.dump(2);
}

std::string SistemaPixelCanvas::obraParaClienteJson(const std::string &dpi, int idObra) const {
    const Cliente &cliente = exigirClienteActivo(dpi);
    const Obra *obra = listaCarteras.buscarObra(idObra);
    if (obra == nullptr) {
        throw ErrorSistema(TipoError::NoEncontrado, "No existe la obra " + Obra::formatearCodigo(idObra));
    }
    const Compra *compra = listaCompras.buscarPorObra(idObra);
    const bool comprada = compra != nullptr && compra->dpiComprador == cliente.dpi;
    if (obra->situacion != SituacionComercial::EnVenta && !comprada) {
        throw ErrorSistema(TipoError::SinPermiso, "La obra " + obra->codigo() + " no está en venta");
    }
    return detalleObraJson(*obra);
}

std::string SistemaPixelCanvas::comprasJson(const std::string &dpi) const {
    const Cliente &cliente = exigirClienteActivo(dpi);
    json_ordenado compras = json_ordenado::array();
    listaCompras.recorrer([&](const Compra &compra) {
        if (compra.dpiComprador == cliente.dpi) {
            compras.push_back(json_ordenado::parse(compraJson(compra, -1)));
        }
    });
    return compras.dump(2);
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

ReporteGraphviz SistemaPixelCanvas::reporteClientes(int idAdministrador) const {
    exigirAdministrador(idAdministrador);
    return GeneradorGraphviz::generarReporte(tablaClientes.generarDot(), "reporte_tabla_hash");
}

ReporteGraphviz SistemaPixelCanvas::reporteMarketplace(int idAdministrador) const {
    exigirAdministrador(idAdministrador);
    return GeneradorGraphviz::generarReporte(arbolMarketplace.generarDot(), "reporte_arbol_b");
}

ReporteGraphviz SistemaPixelCanvas::reporteRedVial(int idAdministrador) const {
    exigirAdministrador(idAdministrador);
    return GeneradorGraphviz::generarReporte(grafoRutas.generarDot(), "reporte_red_vial");
}

ReporteGraphviz SistemaPixelCanvas::reporteRutaCompra(const std::string &dpi, int idCompra) const {
    const Cliente &cliente = exigirClienteActivo(dpi);
    const Compra *compra = listaCompras.buscar(idCompra);
    // Si la compra es de otro cliente respondemos igual que si no existiera.
    if (compra == nullptr || compra->dpiComprador != cliente.dpi) {
        throw ErrorSistema(TipoError::NoEncontrado, "No existe la compra " + std::to_string(idCompra));
    }
    return GeneradorGraphviz::generarReporte(grafoRutas.generarDotRuta(compra->ruta),
                                             "reporte_ruta_compra_" + std::to_string(idCompra));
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

std::string SistemaPixelCanvas::clienteJson(const Cliente &cliente, int sangria) {
    const json_ordenado datos = {
        {"dpi", cliente.dpi},
        {"nombre", cliente.nombre},
        {"rol", rolAClave(Cliente::ROL)},
        {"rolTexto", rolATexto(Cliente::ROL)},
        {"bloqueado", cliente.bloqueado},
    };
    return datos.dump(sangria);
}

std::string SistemaPixelCanvas::rutaJson(const RutaMinima &ruta, int sangria) {
    json_ordenado paradas = json_ordenado::array();
    for (const ParadaRuta *parada = ruta.primera(); parada != nullptr; parada = parada->siguiente) {
        paradas.push_back({
            {"departamento", parada->departamento},
            {"metrosAcumulados", parada->metrosAcumulados},
            {"distanciaTexto", formatearKilometros(parada->metrosAcumulados)},
        });
    }
    const json_ordenado datos = {
        {"origen", ruta.origen()},
        {"destino", ruta.destino()},
        {"distanciaMetros", ruta.distanciaMetros()},
        {"distanciaTexto", formatearKilometros(ruta.distanciaMetros())},
        {"texto", ruta.texto()},
        {"paradas", paradas},
    };
    return datos.dump(sangria);
}

std::string SistemaPixelCanvas::compraJson(const Compra &compra, int sangria) {
    const json_ordenado datos = {
        {"id", compra.id},
        {"idObra", compra.idObra},
        {"codigoObra", Obra::formatearCodigo(compra.idObra)},
        {"nombreObra", compra.nombreObra},
        {"nombreArtista", compra.nombreArtista},
        {"nombreComprador", compra.nombreComprador},
        {"precioCentavos", compra.precioCentavos},
        {"precioTexto", formatearQuetzales(compra.precioCentavos)},
        {"ruta", json_ordenado::parse(rutaJson(compra.ruta, -1))},
    };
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

const TablaHash &SistemaPixelCanvas::clientes() const {
    return tablaClientes;
}

const ArbolB &SistemaPixelCanvas::marketplace() const {
    return arbolMarketplace;
}

const GrafoDirigido &SistemaPixelCanvas::redVial() const {
    return grafoRutas;
}

const ListaCompras &SistemaPixelCanvas::compras() const {
    return listaCompras;
}

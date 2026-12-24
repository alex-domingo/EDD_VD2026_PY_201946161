#ifndef PIXEL_CANVAS_PRO_SISTEMA_PIXEL_CANVAS_H
#define PIXEL_CANVAS_PRO_SISTEMA_PIXEL_CANVAS_H

#include <stdexcept>
#include <string>

#include "estructuras/ArbolAVL.h"
#include "estructuras/ArbolB.h"
#include "estructuras/ArbolBST.h"
#include "estructuras/GrafoDirigido.h"
#include "estructuras/ListaCompras.h"
#include "estructuras/ListaDeListas.h"
#include "estructuras/TablaHash.h"
#include "graphviz/GeneradorGraphviz.h"

// ---------------------------------------------------------------------------------------------
// Errores de la capa del sistema.
//
// Cada error lleva un tipo además del mensaje. Así, en la Fase 7, la API solo tiene que traducir
// el tipo a un código HTTP sin volver a interpretar el texto:
//   DatosInvalidos -> 400, CredencialesInvalidas -> 401, SinPermiso -> 403,
//   CuentaBloqueada -> 403, NoEncontrado -> 404, Conflicto y FueraDeCobertura -> 409.
// ---------------------------------------------------------------------------------------------
enum class TipoError {
    // Falta un dato o tiene mal formato (nombre vacío, correo inválido, JSON roto...).
    DatosInvalidos,
    // El correo o la contraseña del login no coinciden.
    CredencialesInvalidas,
    // El usuario existe pero su rol no le permite la operación, o la obra no es suya.
    SinPermiso,
    // Las credenciales son correctas, pero el administrador bloqueó la cuenta del cliente.
    CuentaBloqueada,
    // El usuario o la obra no existen.
    NoEncontrado,
    // La operación choca con el estado actual: id o correo repetido, obra ya evaluada...
    Conflicto,
    // No hay ninguna ruta desde el departamento de la obra hasta el del comprador.
    FueraDeCobertura
};

// "DATOS_INVALIDOS", "CREDENCIALES_INVALIDAS", ... para el JSON de error de la API.
std::string tipoErrorAClave(TipoError tipo);

class ErrorSistema : public std::runtime_error {
public:
    ErrorSistema(TipoError tipo, const std::string &mensaje);
    TipoError tipo() const;

private:
    TipoError tipoError;
};

// ---------------------------------------------------------------------------------------------
// SistemaPixelCanvas: la única clase que conoce todas las estructuras y aplica las reglas de
// negocio de cada rol. La API (Fase 7) solo traduce peticiones HTTP a llamadas de esta clase.
//
//   ArbolBST (usuarios) ──cartera──> ListaDeListas (carteras) ──lienzo──> MatrizDispersa
//                                          │
//                                          ├── evaluarObra ───copia──> ArbolAVL (bitácora)
//                                          └── publicarObra ──apunta─> ArbolB (Marketplace)
//
// Una compra (Fase 2) pasa por las demás estructuras:
//
//   TablaHash (cliente activo) ─> ArbolB (obra en venta) ─> GrafoDirigido (Dijkstra)
//        └── si hay ruta: sale del ArbolB, se anota en el ArbolAVL y entra a ListaCompras
//
// Reglas principales que hacemos cumplir aquí:
//  - El administrador existe desde el arranque (id 0) y no se puede eliminar.
//  - Cada artista del BST tiene su nodo en la cabecera de la Lista de Listas, y viceversa.
//  - Solo el dueño de una obra la edita, la elimina o la envía a revisión, y solo en Borrador.
//  - Solo el administrador evalúa, y solo obras En Revisión. Al evaluar, la obra conserva su
//    estado en la Lista de Listas y entra una copia al AVL. Una obra no se evalúa dos veces.
//  - Al eliminar un artista se libera su cartera completa, pero la bitácora conserva su historial.
//  - El dueño publica una obra Aceptada una sola vez, desde un departamento de la red vial.
//  - Un cliente bloqueado no inicia sesión, ni cotiza, ni compra.
//  - Una compra sin cobertura no modifica ninguna estructura.
//  - El ArbolB apunta a las obras: antes de liberar una, la quitamos de ahí.
//
// Las operaciones reciben el id de quien las pide (idSolicitante, idArtista o idAdministrador)
// para validar el rol; ese id sale del token de la sesión. Los clientes se identifican con su DPI.
// Si una operación falla lanzamos ErrorSistema y las estructuras quedan como estaban.
// ---------------------------------------------------------------------------------------------
class SistemaPixelCanvas {
public:
    // Credenciales fijas del enunciado (sección 4.1).
    static constexpr int ID_ADMINISTRADOR = 0;
    static constexpr const char *NOMBRE_ADMINISTRADOR = "Administrador";
    static constexpr const char *CORREO_ADMINISTRADOR = "pixeladmin@pixelart.org";
    static constexpr const char *CONTRASENA_ADMINISTRADOR = "VD2026";
    // Valor para pedir que el sistema asigne el id del usuario.
    static constexpr int ID_AUTOMATICO = -1;
    // Tamaño del lienzo en blanco cuando el artista no indica otro.
    static constexpr int TAMANO_LIENZO_PREDETERMINADO = 16;
    // Límite de filas y columnas que aceptamos al crear un lienzo. Un JSON de ~30 MB llega a unos
    // 700 x 700 píxeles, así que dejamos margen hasta 1024 x 1024.
    static constexpr int TAMANO_LIENZO_MAXIMO = 1024;

    // Creamos el sistema con el administrador ya insertado en el BST.
    SistemaPixelCanvas();

    // El sistema es dueño de todas las estructuras: no permitimos copiarlo.
    SistemaPixelCanvas(const SistemaPixelCanvas &) = delete;
    SistemaPixelCanvas &operator=(const SistemaPixelCanvas &) = delete;

    // ----- Sesión y cuentas -----

    // Buscamos el correo (sin importar mayúsculas) y comparamos la contraseña. Si algo no
    // coincide lanzamos CredencialesInvalidas con el mismo mensaje en ambos casos, para no
    // revelar qué correos existen.
    const Usuario &iniciarSesion(const std::string &correo, const std::string &contrasena) const;

    // Registro autónomo de un artista (pantalla de login). Le asignamos el siguiente id libre,
    // lo insertamos en el BST y creamos su nodo en la cabecera de la Lista de Listas.
    const Usuario &registrarArtista(const std::string &nombre, const std::string &correo,
                                    const std::string &contrasena);

    // Registro manual desde el panel del administrador. Puede indicar el id o pedir ID_AUTOMATICO.
    const Usuario &registrarUsuario(int idAdministrador, int id, const std::string &nombre,
                                    const std::string &correo, const std::string &contrasena);

    // Gestión de cuenta del artista: cambiamos los campos que no vengan vacíos. Si cambia el
    // nombre, también lo actualizamos en su nodo de la cabecera. El id no cambia nunca.
    const Usuario &actualizarCuenta(int idArtista, const std::string &nuevoNombre, const std::string &nuevoCorreo,
                                    const std::string &nuevaContrasena);

    // ----- Gestión de usuarios (administrador) -----

    // Carga masiva con el formato del enunciado. Cada artista válido entra al BST con su cartera.
    ResultadoCarga cargarUsuariosJson(int idAdministrador, const std::string &json);

    const Usuario &buscarUsuario(int idAdministrador, int idUsuario) const;
    const Usuario &buscarUsuarioPorCorreo(int idAdministrador, const std::string &correo) const;

    // Quitamos al usuario del BST y su cartera de la cabecera (con todas sus obras y lienzos).
    // Si tenía obras en venta, primero las retiramos del Marketplace y lo anotamos en la bitácora.
    // Las obras que ya estaban en la bitácora se quedan ahí. Devolvemos cuántas obras liberamos.
    int eliminarUsuario(int idAdministrador, int idUsuario);

    // ----- Galería del artista -----

    // Creamos una obra en Borrador al final de la cartera del artista. Si viene un lienzo JSON lo
    // cargamos (importar); si no, la obra empieza en blanco con el tamaño indicado.
    const Obra &crearObra(int idArtista, const std::string &nombre, const std::string &lienzoJson = "",
                          int filas = TAMANO_LIENZO_PREDETERMINADO, int columnas = TAMANO_LIENZO_PREDETERMINADO);

    // Edición del lienzo: solo el dueño y solo mientras la obra está en Borrador.
    void pintarPixel(int idArtista, int idObra, int fila, int columna, const std::string &color);
    void borrarPixel(int idArtista, int idObra, int fila, int columna);
    // Reemplazamos el lienzo completo con un JSON de capas (botón Guardar del editor).
    void guardarLienzo(int idArtista, int idObra, const std::string &lienzoJson);

    // Borrador -> En Revisión. No dejamos enviar un lienzo vacío.
    const Obra &enviarARevision(int idArtista, int idObra);

    // El artista solo puede eliminar sus borradores; una obra enviada ya es parte del proceso.
    void eliminarObra(int idArtista, int idObra);

    // Consultas: el artista ve lo suyo y el administrador ve todo.
    const Obra &obtenerObra(int idSolicitante, int idObra) const;
    std::string obrasDeArtistaJson(int idSolicitante, int idArtista) const;
    // Detalle de una obra con su lienzo en el formato de capas. Si está en venta, también la ven los
    // demás artistas.
    std::string obraJson(int idSolicitante, int idObra) const;
    std::string exportarLienzo(int idSolicitante, int idObra) const;

    // ----- Supervisión de obras (administrador) -----

    // Obras de todas las carteras; con soloEstado filtramos (por ejemplo, EnRevision).
    std::string obrasJson(int idAdministrador) const;
    std::string obrasJson(int idAdministrador, EstadoObra soloEstado) const;

    // En Revisión -> Aceptado o Rechazado, y copia a la bitácora AVL. "decision" solo puede ser
    // Aceptado o Rechazado. Devolvemos el nodo que entró al AVL.
    const NodoAVL &evaluarObra(int idAdministrador, int idObra, EstadoObra decision);

    // ----- Clientes -----

    // Buscamos el DPI en la Tabla Hash. Si no coincide algo lanzamos CredencialesInvalidas, y si la
    // cuenta está bloqueada, CuentaBloqueada.
    const Cliente &iniciarSesionCliente(const std::string &dpi, const std::string &contrasena) const;

    // Carga masiva con el formato del enunciado: [{dpi, nombre, password}].
    ResultadoCarga cargarClientesJson(int idAdministrador, const std::string &json);

    // Un cliente bloqueado sigue registrado, pero no puede usar su cuenta. Las sesiones no viven
    // aquí: quien llama a bloquearCliente cierra las del cliente en GestorSesiones.
    const Cliente &bloquearCliente(int idAdministrador, const std::string &dpi);
    const Cliente &desbloquearCliente(int idAdministrador, const std::string &dpi);

    // Todos los clientes por casilla, en el mismo orden que el reporte de la Tabla Hash.
    std::string clientesJson(int idAdministrador) const;
    // Factor de carga, colisiones y cuántos clientes hay en cada casilla.
    std::string metricasClientesJson(int idAdministrador) const;

    // ----- Red vial (administrador) -----

    // Archivo .txt con una ruta por línea: "origen, destino, distancia en km".
    ResultadoCarga cargarRutasTxt(int idAdministrador, const std::string &contenido);
    // Registro manual. Devolvemos false si la ruta ya existía y solo cambió su distancia.
    bool registrarRuta(int idAdministrador, const std::string &origen, const std::string &destino, long long metros);
    // Nombres de los departamentos, en el orden en que se cargaron. Cualquier cuenta los necesita:
    // el artista elige el origen de su obra y el cliente, su destino.
    std::string departamentosJson() const;

    // ----- Marketplace -----

    // El dueño pone en venta una obra Aceptada. El departamento debe estar en la red vial.
    const Obra &publicarObra(int idArtista, int idObra, long long precioCentavos,
                             const std::string &departamentoOrigen);

    // Ruta más corta desde la obra hasta el comprador, sin comprar. Lanzamos FueraDeCobertura si no
    // hay forma de llegar.
    RutaMinima cotizarEnvio(const std::string &dpi, int idObra, const std::string &departamentoDestino) const;

    // Compramos la obra: validamos igual que en cotizarEnvio y solo entonces la sacamos del Árbol B,
    // anotamos la venta en la bitácora y guardamos la compra con su ruta.
    const Compra &comprarObra(const std::string &dpi, int idObra, const std::string &departamentoDestino);

    // El administrador quita una publicación. La obra sigue en la cartera del artista, pero no se
    // puede volver a publicar. Devolvemos su nodo de la bitácora.
    const NodoAVL &retirarPublicacion(int idAdministrador, int idObra);

    // Obras en venta de menor a mayor precio, dentro del rango (ambos extremos incluidos). Es
    // público para cualquier cuenta, así que no pedimos quién consulta.
    std::string catalogoJson(long long precioMinimo = 0, long long precioMaximo = ArbolB::SIN_PRECIO_MAXIMO) const;
    // Detalle con el lienzo. El cliente ve las obras en venta y las que él compró.
    std::string obraParaClienteJson(const std::string &dpi, int idObra) const;
    // Compras del cliente, de la más antigua a la más reciente.
    std::string comprasJson(const std::string &dpi) const;

    // ----- Recorridos (administrador) -----

    std::string recorridoUsuariosJson(int idAdministrador, Recorrido recorrido) const;
    std::string recorridoBitacoraJson(int idAdministrador, Recorrido recorrido) const;

    // ----- Reportes Graphviz -----

    // BST, AVL y Lista de Listas son del administrador. El lienzo lo ve su dueño o el administrador.
    ReporteGraphviz reporteUsuarios(int idAdministrador) const;
    ReporteGraphviz reporteBitacora(int idAdministrador) const;
    ReporteGraphviz reporteCarteras(int idAdministrador) const;
    ReporteGraphviz reporteLienzo(int idSolicitante, int idObra) const;
    // Los tres reportes de la Fase 2 también son del administrador.
    ReporteGraphviz reporteClientes(int idAdministrador) const;
    ReporteGraphviz reporteMarketplace(int idAdministrador) const;
    ReporteGraphviz reporteRedVial(int idAdministrador) const;
    // Red vial con la ruta de una compra resaltada. Solo la ve quien compró.
    ReporteGraphviz reporteRutaCompra(const std::string &dpi, int idCompra) const;

    // ----- JSON de apoyo para la API -----

    // Datos públicos del usuario (nunca la contraseña), con sus obras aprobadas y semáforo.
    static std::string usuarioJson(const Usuario &usuario, int sangria = 2);
    // Datos públicos del cliente, también sin la contraseña.
    static std::string clienteJson(const Cliente &cliente, int sangria = 2);
    // Distancia total, camino en texto y cada parada con sus metros acumulados.
    static std::string rutaJson(const RutaMinima &ruta, int sangria = 2);
    static std::string compraJson(const Compra &compra, int sangria = 2);

    // ----- Acceso de solo lectura a las estructuras (pruebas y reportes) -----

    const ArbolBST &usuarios() const;
    const ListaDeListas &carteras() const;
    const ArbolAVL &bitacora() const;
    const TablaHash &clientes() const;
    const ArbolB &marketplace() const;
    const GrafoDirigido &redVial() const;
    const ListaCompras &compras() const;

private:
    ArbolBST arbolUsuarios;
    ListaDeListas listaCarteras;
    ArbolAVL arbolBitacora;
    TablaHash tablaClientes;
    ArbolB arbolMarketplace;
    GrafoDirigido grafoRutas;
    ListaCompras listaCompras;

    // Validaciones de rol y de propiedad. Lanzan ErrorSistema si no se cumplen.
    Usuario &exigirUsuario(int idUsuario);
    const Usuario &exigirUsuario(int idUsuario) const;
    const Usuario &exigirAdministrador(int idUsuario) const;
    Usuario &exigirArtista(int idUsuario);
    const Usuario &exigirArtista(int idUsuario) const;
    // La obra existe y pertenece al artista.
    Obra &exigirObraPropia(int idArtista, int idObra);
    // La obra existe y el solicitante es su dueño o el administrador.
    const Obra &exigirObraVisible(int idSolicitante, int idObra) const;
    // La obra es del artista y sigue en Borrador (se puede editar).
    Obra &exigirBorrador(int idArtista, int idObra, const std::string &accion);

    // El cliente existe; el activo, además, no está bloqueado.
    const Cliente &exigirCliente(const std::string &dpi) const;
    const Cliente &exigirClienteActivo(const std::string &dpi) const;
    // El departamento está en la red vial.
    const NodoDepartamento &exigirDepartamento(const std::string &nombre) const;
    // La obra existe y está en venta.
    Obra &exigirObraEnVenta(int idObra);
    const Obra &exigirObraEnVenta(int idObra) const;
    // La bitácora todavía acepta una venta o un retiro de la obra.
    void exigirSinEventos(int idObra) const;

    // Sacamos una obra en venta del Árbol B, la marcamos Retirada y lo anotamos en la bitácora.
    const NodoAVL &quitarDelMarketplace(Obra &obra);

    // Resumen de la obra con su lienzo.
    std::string detalleObraJson(const Obra &obra) const;

    // Inserción común del registro autónomo y del manual.
    const Usuario &insertarArtista(int id, const std::string &nombre, const std::string &correo,
                                   const std::string &contrasena);

    // Siguiente id libre: el mayor id del BST + 1 (el nodo más a la derecha).
    int siguienteIdUsuario() const;
};

#endif // PIXEL_CANVAS_PRO_SISTEMA_PIXEL_CANVAS_H

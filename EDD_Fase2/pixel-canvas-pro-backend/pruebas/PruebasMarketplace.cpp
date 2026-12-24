// Pruebas de las reglas del Marketplace (Fase 2.6): publicar, cotizar, comprar, retirar y bloquear
// pasando por SistemaPixelCanvas, que une la Tabla Hash, el Árbol B, el grafo y la bitácora AVL.

#include <iostream>
#include <string>

#include <json.hpp>

#include "Pruebas.h"
#include "servicios/SistemaPixelCanvas.h"

namespace {
    using json = nlohmann::json;
    using Sistema = SistemaPixelCanvas;

    const int ADMIN = SistemaPixelCanvas::ID_ADMINISTRADOR;
    const int JENS = 1;
    const int VALERIA = 2;
    const std::string ALEJANDRA = "1234567890101";
    const std::string PABLO = "2345678901202";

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

    template <typename Funcion>
    std::string mensajeDe(Funcion funcion) {
        try {
            funcion();
        } catch (const ErrorSistema &error) {
            return error.what();
        }
        return "";
    }

    bool contiene(const std::string &texto, const std::string &parte) {
        return texto.find(parte) != std::string::npos;
    }

    // Dos artistas, dos clientes y una red en la que a Izabal no llega ninguna ruta (solo sale).
    void preparar(Sistema &sistema) {
        sistema.registrarArtista("Jens", "jens@pixel.com", "jens123");
        sistema.registrarArtista("Valeria", "valeria@pixel.com", "vale123");
        sistema.cargarClientesJson(ADMIN, R"([
            {"dpi": "1234567890101", "nombre": "Alejandra", "password": "ale123"},
            {"dpi": "2345678901202", "nombre": "Pablo", "password": "pablo123"}])");
        sistema.cargarRutasTxt(ADMIN, "Guatemala, Petén, 500\nGuatemala, Sololá, 125\nSololá, Petén, 300\n"
                                      "Izabal, Guatemala, 290\n");
    }

    int obraAceptada(Sistema &sistema, int idArtista, const std::string &nombre) {
        const int id = sistema.crearObra(idArtista, nombre,
            R"([{"id_capa": 1, "pixeles": [{"fila": 0, "columna": 0, "color": "#FF0000"}]}])").id;
        sistema.enviarARevision(idArtista, id);
        sistema.evaluarObra(ADMIN, id, EstadoObra::Aceptado);
        return id;
    }

    int obraEnVenta(Sistema &sistema, int idArtista, const std::string &nombre, long long precio,
                    const std::string &departamento = "Guatemala") {
        const int id = obraAceptada(sistema, idArtista, nombre);
        sistema.publicarObra(idArtista, id, precio, departamento);
        return id;
    }

    // Todo lo que una operación rechazada no debe cambiar, en un solo texto para compararlo.
    std::string estadoDe(const Sistema &sistema) {
        return sistema.marketplace().generarDot() + sistema.bitacora().recorridoJson(Recorrido::Preorden) +
               sistema.obrasJson(ADMIN) + sistema.clientes().generarDot() + sistema.redVial().generarDot() +
               std::to_string(sistema.compras().cantidad());
    }

    // ------------------------------------------------------------------------------------------

    void probarClientes(Contador &c) {
        std::cout << "\n-- Clientes: sesión y bloqueo --\n";
        Sistema sistema;
        preparar(sistema);
        const int obra = obraEnVenta(sistema, JENS, "Volcán", 2500);

        c.verificar(sistema.iniciarSesionCliente("1234 56789 0101", "ale123").nombre == "Alejandra",
                    "el cliente inicia sesión con su DPI, con o sin espacios");
        c.verificar(lanza(TipoError::CredencialesInvalidas, [&] { sistema.iniciarSesionCliente(ALEJANDRA, "mal"); }) &&
                    mensajeDe([&] { sistema.iniciarSesionCliente(ALEJANDRA, "mal"); }) ==
                    mensajeDe([&] { sistema.iniciarSesionCliente("9999999999999", "mal"); }),
                    "el mensaje no revela si el DPI existe");

        c.verificar(sistema.bloquearCliente(ADMIN, ALEJANDRA).bloqueado, "el administrador bloquea a un cliente");
        c.verificar(lanza(TipoError::CuentaBloqueada, [&] { sistema.iniciarSesionCliente(ALEJANDRA, "ale123"); }) &&
                    contiene(mensajeDe([&] { sistema.iniciarSesionCliente(ALEJANDRA, "ale123"); }), "bloqueada"),
                    "una cuenta bloqueada no inicia sesión y recibe un mensaje propio");
        c.verificar(lanza(TipoError::CredencialesInvalidas, [&] { sistema.iniciarSesionCliente(ALEJANDRA, "mal"); }),
                    "con la contraseña incorrecta no avisamos del bloqueo");
        const std::string antes = estadoDe(sistema);
        c.verificar(lanza(TipoError::CuentaBloqueada, [&] { sistema.cotizarEnvio(ALEJANDRA, obra, "Petén"); }) &&
                    lanza(TipoError::CuentaBloqueada, [&] { sistema.comprarObra(ALEJANDRA, obra, "Petén"); }) &&
                    lanza(TipoError::CuentaBloqueada, [&] { sistema.comprasJson(ALEJANDRA); }) &&
                    lanza(TipoError::CuentaBloqueada, [&] { sistema.obraParaClienteJson(ALEJANDRA, obra); }) &&
                    estadoDe(sistema) == antes,
                    "un cliente bloqueado no cotiza, no compra ni consulta, aunque tuviera su sesión abierta");
        sistema.desbloquearCliente(ADMIN, ALEJANDRA);
        c.verificar(sistema.iniciarSesionCliente(ALEJANDRA, "ale123").dpi == ALEJANDRA,
                    "al desbloquearlo vuelve a iniciar sesión");

        c.verificar(lanza(TipoError::NoEncontrado, [&] { sistema.bloquearCliente(ADMIN, "9999999999999"); }),
                    "no bloqueamos un DPI que no existe");
        c.verificar(lanza(TipoError::SinPermiso, [&] { sistema.bloquearCliente(JENS, ALEJANDRA); }) &&
                    lanza(TipoError::SinPermiso, [&] { sistema.desbloquearCliente(JENS, ALEJANDRA); }) &&
                    lanza(TipoError::SinPermiso, [&] { sistema.cargarClientesJson(JENS, "[]"); }) &&
                    lanza(TipoError::SinPermiso, [&] { sistema.cargarRutasTxt(JENS, "A, B, 1"); }) &&
                    lanza(TipoError::SinPermiso, [&] { sistema.registrarRuta(JENS, "A", "B", 1000); }),
                    "un artista no administra clientes ni rutas");
        c.verificar(lanza(TipoError::DatosInvalidos, [&] { sistema.cargarClientesJson(ADMIN, "{"); }) &&
                    lanza(TipoError::DatosInvalidos, [&] { sistema.cargarRutasTxt(ADMIN, ""); }) &&
                    lanza(TipoError::DatosInvalidos, [&] { sistema.registrarRuta(ADMIN, "Petén", "Izabal", -5); }),
                    "los archivos y las rutas inválidas lanzan DatosInvalidos");
    }

    void probarPublicar(Contador &c) {
        std::cout << "\n-- Publicar una obra --\n";
        Sistema sistema;
        preparar(sistema);
        const int id = obraAceptada(sistema, JENS, "Volcán");
        const int borrador = sistema.crearObra(JENS, "Boceto").id;
        const std::string antes = estadoDe(sistema);

        c.verificar(lanza(TipoError::SinPermiso, [&] { sistema.publicarObra(VALERIA, id, 2500, "Petén"); }) &&
                    lanza(TipoError::SinPermiso, [&] { sistema.publicarObra(ADMIN, id, 2500, "Petén"); }),
                    "solo el dueño publica su obra");
        c.verificar(lanza(TipoError::NoEncontrado, [&] { sistema.publicarObra(JENS, 99, 2500, "Petén"); }),
                    "no se publica una obra que no existe");
        c.verificar(lanza(TipoError::DatosInvalidos, [&] { sistema.publicarObra(JENS, id, 0, "Petén"); }) &&
                    lanza(TipoError::DatosInvalidos, [&] { sistema.publicarObra(JENS, id, -100, "Petén"); }),
                    "el precio debe ser mayor que cero");
        c.verificar(lanza(TipoError::DatosInvalidos, [&] { sistema.publicarObra(JENS, id, 2500, " "); }) &&
                    contiene(mensajeDe([&] { sistema.publicarObra(JENS, id, 2500, "Jutiapa"); }), "Jutiapa"),
                    "el departamento de origen debe estar en la red vial");
        c.verificar(lanza(TipoError::Conflicto, [&] { sistema.publicarObra(JENS, borrador, 2500, "Petén"); }),
                    "un borrador no se publica");
        c.verificar(estadoDe(sistema) == antes, "los intentos rechazados no cambian ninguna estructura");

        const Obra &obra = sistema.publicarObra(JENS, id, 2500, "  PETEN ");
        const Publicacion *publicacion = sistema.marketplace().buscar(2500, id);
        c.verificar(obra.situacion == SituacionComercial::EnVenta && publicacion != nullptr && publicacion->obra == &obra,
                    "la obra publicada queda en venta y entra al Árbol B");
        c.verificar(obra.departamentoOrigen == "Petén", "guardamos el departamento como está escrito en la red vial");
        c.verificar(lanza(TipoError::Conflicto, [&] { sistema.publicarObra(JENS, id, 9900, "Petén"); }) &&
                    sistema.marketplace().cantidad() == 1,
                    "una obra no se publica dos veces, ni con otro precio");
    }

    void probarCatalogo(Contador &c) {
        std::cout << "\n-- Catálogo y lectura de obras en venta --\n";
        Sistema sistema;
        preparar(sistema);
        const int cara = obraEnVenta(sistema, JENS, "Cara", 9000);
        const int barata = obraEnVenta(sistema, VALERIA, "Barata", 1000, "Sololá");
        const int media = obraEnVenta(sistema, JENS, "Media", 5000);
        const int privada = obraAceptada(sistema, JENS, "Privada");

        const json todas = json::parse(sistema.catalogoJson());
        c.verificar(todas.size() == 3 && todas[0]["id"] == barata && todas[1]["id"] == media && todas[2]["id"] == cara,
                    "el catálogo sale de menor a mayor precio y solo trae obras en venta");
        c.verificar(todas[0]["nombreArtista"] == "Valeria" && todas[0]["departamentoOrigen"] == "Sololá" &&
                    todas[0]["precioCentavos"] == 1000 && todas[0]["precioTexto"] == "Q10.00" &&
                    todas[0]["situacion"] == "EN_VENTA",
                    "cada obra trae su artista, departamento y precio");
        const json rango = json::parse(sistema.catalogoJson(1000, 5000));
        c.verificar(rango.size() == 2 && rango[1]["id"] == media, "el rango de precios incluye los dos extremos");
        c.verificar(lanza(TipoError::DatosInvalidos, [&] { sistema.catalogoJson(5000, 1000); }) &&
                    lanza(TipoError::DatosInvalidos, [&] { sistema.catalogoJson(-1, 1000); }),
                    "un rango al revés o negativo lanza DatosInvalidos");

        c.verificar(json::parse(sistema.obraJson(VALERIA, cara))["lienzo"].size() == 1 &&
                    json::parse(sistema.obraParaClienteJson(ALEJANDRA, cara))["lienzo"].size() == 1,
                    "los clientes y los demás artistas ven el lienzo de una obra en venta");
        c.verificar(lanza(TipoError::SinPermiso, [&] { sistema.obraJson(VALERIA, privada); }) &&
                    lanza(TipoError::SinPermiso, [&] { sistema.obraParaClienteJson(ALEJANDRA, privada); }),
                    "una obra sin publicar sigue siendo privada");
        c.verificar(lanza(TipoError::SinPermiso, [&] { sistema.exportarLienzo(VALERIA, cara); }) &&
                    lanza(TipoError::SinPermiso, [&] { sistema.guardarLienzo(VALERIA, cara, "[]"); }),
                    "ver una obra en venta no permite exportarla ni editarla");
        const json galeria = json::parse(sistema.obrasDeArtistaJson(JENS, JENS));
        c.verificar(galeria[0]["situacion"] == "EN_VENTA" && galeria[2]["situacion"] == "SIN_PUBLICAR" &&
                    galeria[2]["precioCentavos"].is_null(),
                    "la galería muestra la situación comercial de cada obra");
    }

    void probarComprar(Contador &c) {
        std::cout << "\n-- Comprar una obra --\n";
        Sistema sistema;
        preparar(sistema);
        const int id = obraEnVenta(sistema, JENS, "Volcán", 2500);
        const int otra = obraEnVenta(sistema, JENS, "Lago", 2500);
        const int sinPublicar = obraAceptada(sistema, JENS, "Privada");
        const std::string antes = estadoDe(sistema);

        const RutaMinima cotizada = sistema.cotizarEnvio(ALEJANDRA, id, "peten");
        c.verificar(cotizada.texto() == "Guatemala → Sololá → Petén" && cotizada.distanciaMetros() == 425000,
                    "cotizamos con la ruta más corta, aunque tenga escalas");
        c.verificar(lanza(TipoError::FueraDeCobertura, [&] { sistema.cotizarEnvio(ALEJANDRA, id, "Izabal"); }) &&
                    lanza(TipoError::FueraDeCobertura, [&] { sistema.comprarObra(ALEJANDRA, id, "Izabal"); }) &&
                    contiene(mensajeDe([&] { sistema.comprarObra(ALEJANDRA, id, "Izabal"); }), "fuera de cobertura"),
                    "un destino sin ruta está fuera de cobertura");
        c.verificar(lanza(TipoError::DatosInvalidos, [&] { sistema.comprarObra(ALEJANDRA, id, "Jutiapa"); }) &&
                    lanza(TipoError::DatosInvalidos, [&] { sistema.comprarObra(ALEJANDRA, id, ""); }),
                    "el destino debe estar en la red vial");
        c.verificar(lanza(TipoError::NoEncontrado, [&] { sistema.comprarObra("9999999999999", id, "Petén"); }) &&
                    lanza(TipoError::NoEncontrado, [&] { sistema.comprarObra(ALEJANDRA, 99, "Petén"); }) &&
                    lanza(TipoError::Conflicto, [&] { sistema.comprarObra(ALEJANDRA, sinPublicar, "Petén"); }),
                    "no compra un DPI sin registrar, ni se compra una obra que no existe o no está en venta");
        c.verificar(estadoDe(sistema) == antes, "cotizar y las compras rechazadas no cambian ninguna estructura");

        const Compra &compra = sistema.comprarObra(ALEJANDRA, id, "Petén");
        c.verificar(compra.id == 1 && compra.dpiComprador == ALEJANDRA && compra.idObra == id &&
                    compra.precioCentavos == 2500 && compra.ruta.distanciaMetros() == 425000,
                    "la compra guarda el comprador, la obra, el precio y la ruta");
        c.verificar(sistema.marketplace().buscar(2500, id) == nullptr && sistema.marketplace().buscar(2500, otra) != nullptr,
                    "la obra sale del Árbol B y la otra del mismo precio se queda");
        c.verificar(sistema.bitacora().buscar(id)->ultimoEvento->texto == "vendida de Jens a Alejandra",
                    "la bitácora anota \"vendida de Jens a Alejandra\"");
        c.verificar(sistema.carteras().buscarObra(id)->situacion == SituacionComercial::Vendida &&
                    sistema.usuarios().buscar(JENS)->obrasAprobadas() == 3,
                    "la obra queda Vendida y sigue contando en el semáforo del artista");

        const std::string despues = estadoDe(sistema);
        c.verificar(lanza(TipoError::Conflicto, [&] { sistema.comprarObra(PABLO, id, "Petén"); }) &&
                    lanza(TipoError::Conflicto, [&] { sistema.comprarObra(ALEJANDRA, id, "Petén"); }) &&
                    lanza(TipoError::Conflicto, [&] { sistema.publicarObra(JENS, id, 100, "Petén"); }) &&
                    lanza(TipoError::Conflicto, [&] { sistema.retirarPublicacion(ADMIN, id); }) &&
                    estadoDe(sistema) == despues,
                    "una obra vendida no se vende otra vez, ni se publica, ni se retira");

        c.verificar(sistema.comprarObra(PABLO, otra, "Guatemala").ruta.distanciaMetros() == 0,
                    "comprar en el mismo departamento cuenta como cubierto, con 0 km");

        const json compras = json::parse(sistema.comprasJson(ALEJANDRA));
        c.verificar(compras.size() == 1 && compras[0]["codigoObra"] == "ART-001" &&
                    compras[0]["precioTexto"] == "Q25.00" && compras[0]["ruta"]["distanciaTexto"] == "425 km" &&
                    compras[0]["ruta"]["paradas"].size() == 3,
                    "cada cliente ve solo sus compras, con las paradas de la ruta");
        c.verificar(json::parse(sistema.obraParaClienteJson(ALEJANDRA, id))["id"] == id &&
                    lanza(TipoError::SinPermiso, [&] { sistema.obraParaClienteJson(PABLO, id); }) &&
                    lanza(TipoError::SinPermiso, [&] { sistema.obraJson(VALERIA, id); }),
                    "una obra vendida la sigue viendo quien la compró, pero no los demás");

        sistema.registrarRuta(ADMIN, "Guatemala", "Petén", 100000);
        c.verificar(sistema.compras().buscar(1)->ruta.distanciaMetros() == 425000,
                    "la compra conserva su ruta aunque cambie la red vial");
    }

    void probarRetirar(Contador &c) {
        std::cout << "\n-- Retirar publicaciones y eliminar artistas --\n";
        Sistema sistema;
        preparar(sistema);
        const int id = obraEnVenta(sistema, JENS, "Volcán", 2500);

        c.verificar(lanza(TipoError::SinPermiso, [&] { sistema.retirarPublicacion(JENS, id); }) &&
                    sistema.marketplace().cantidad() == 1,
                    "solo el administrador retira publicaciones");
        const NodoAVL &nodo = sistema.retirarPublicacion(ADMIN, id);
        c.verificar(nodo.ultimoEvento->texto == "El admin ha eliminado la obra" && sistema.marketplace().estaVacio(),
                    "la obra retirada sale del Árbol B y queda anotada en la bitácora");
        c.verificar(sistema.obtenerObra(JENS, id).situacion == SituacionComercial::Retirada,
                    "la obra retirada sigue en la galería del artista");
        c.verificar(lanza(TipoError::Conflicto, [&] { sistema.publicarObra(JENS, id, 2500, "Petén"); }) &&
                    lanza(TipoError::Conflicto, [&] { sistema.comprarObra(ALEJANDRA, id, "Petén"); }) &&
                    lanza(TipoError::Conflicto, [&] { sistema.retirarPublicacion(ADMIN, id); }),
                    "una obra retirada no se publica, no se compra ni se retira de nuevo");

        // Suficientes obras para que el Árbol B tenga varios niveles; Jens es dueño de las pares.
        int vendida = 0;
        for (int i = 1; i <= 30; ++i) {
            const int artista = i % 2 == 0 ? JENS : VALERIA;
            const int nueva = obraEnVenta(sistema, artista, "Serie " + std::to_string(i), 100 * i);
            if (i == 2) vendida = nueva;
        }
        const int sinPublicar = obraAceptada(sistema, JENS, "Privada");
        sistema.comprarObra(ALEJANDRA, vendida, "Petén");

        sistema.eliminarUsuario(ADMIN, JENS);
        bool soloValeria = true;
        int visitadas = 0;
        sistema.marketplace().recorrer([&](const Publicacion &publicacion) {
            ++visitadas;
            soloValeria = soloValeria && publicacion.obra->idArtista == VALERIA;
        });
        c.verificar(visitadas == 15 && soloValeria && json::parse(sistema.catalogoJson()).size() == 15,
                    "al eliminar un artista sus publicaciones salen del Árbol B y las de otros se quedan");
        c.verificar(sistema.bitacora().contarPorUltimoEvento(TipoEvento::Eliminada) == 15,
                    "la bitácora anota el retiro de sus 14 obras en venta, además del anterior");
        c.verificar(sistema.bitacora().buscar(vendida)->ultimoEvento->tipo == TipoEvento::Vendida &&
                    sistema.bitacora().buscar(sinPublicar)->ultimoEvento->tipo == TipoEvento::Aprobada,
                    "sus obras vendidas o sin publicar conservan su último evento");
        c.verificar(json::parse(sistema.comprasJson(ALEJANDRA))[0]["nombreArtista"] == "Jens",
                    "el cliente conserva su compra aunque se elimine al artista");
    }

    void probarReportes(Contador &c) {
        std::cout << "\n-- Reportes de la Fase 2 desde el sistema --\n";
        Sistema sistema;
        preparar(sistema);
        const int id = obraEnVenta(sistema, JENS, "Volcán", 2500);
        obraEnVenta(sistema, VALERIA, "Lago", 4000);
        const int compra = sistema.comprarObra(ALEJANDRA, id, "Petén").id;

        c.verificar(lanza(TipoError::SinPermiso, [&] { sistema.reporteClientes(JENS); }) &&
                    lanza(TipoError::SinPermiso, [&] { sistema.reporteMarketplace(JENS); }) &&
                    lanza(TipoError::SinPermiso, [&] { sistema.reporteRedVial(JENS); }),
                    "los reportes de la Tabla Hash, el Árbol B y la red vial son del administrador");
        c.verificar(lanza(TipoError::NoEncontrado, [&] { sistema.reporteRutaCompra(PABLO, compra); }) &&
                    lanza(TipoError::NoEncontrado, [&] { sistema.reporteRutaCompra(ALEJANDRA, 99); }),
                    "un cliente no ve la ruta de una compra ajena");

        if (!GeneradorGraphviz::graphvizDisponible()) {
            std::cout << "  [AVISO] Graphviz no está instalado: no generamos los SVG del Marketplace\n";
            return;
        }
        c.verificar(contiene(sistema.reporteClientes(ADMIN).svg, "Alejandra") &&
                    contiene(sistema.reporteMarketplace(ADMIN).svg, "Lago") &&
                    contiene(sistema.reporteRedVial(ADMIN).svg, "Izabal"),
                    "los tres reportes muestran el estado actual de su estructura");
        c.verificar(contiene(sistema.reporteRutaCompra(ALEJANDRA, compra).svg, "425 km"),
                    "el comprador ve su ruta con la distancia total");
    }
}

void probarMarketplace(Contador &contador) {
    std::cout << "\n===== Reglas del Marketplace =====\n";
    probarClientes(contador);
    probarPublicar(contador);
    probarCatalogo(contador);
    probarComprar(contador);
    probarRetirar(contador);
    probarReportes(contador);
}

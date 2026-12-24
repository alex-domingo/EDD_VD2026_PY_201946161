// Pruebas de la Lista de Listas (Fase 3).
// Las ejecutamos con el objetivo "pruebas_backend" de CLion; no levantan el servidor HTTP.

#include <iostream>
#include <stdexcept>
#include <string>

#include <json.hpp>

#include "Pruebas.h"
#include "estructuras/ListaDeListas.h"
#include "graphviz/GeneradorGraphviz.h"

namespace {
    // Revisamos que todos los punteros de la Lista de Listas sean coherentes entre sí:
    //  - la cabecera es circular en ambos sentidos y simétrica (siguiente <-> anterior);
    //  - los artistas están ordenados por id y la cabeza es el de menor id;
    //  - cada lista interna es doble y simétrica, sus extremos coinciden con primera/última obra
    //    y cada obra pertenece al artista que la contiene;
    //  - los totales coinciden con cantidadArtistas(), cantidadObras() y cantidadObras de cada artista.
    // Devolvemos una descripción del primer problema o una cadena vacía si todo está bien.
    std::string revisarIntegridad(const ListaDeListas &lista) {
        const NodoArtista *cabeza = lista.primerArtista();
        if (cabeza == nullptr) {
            if (lista.cantidadArtistas() != 0 || lista.cantidadObras() != 0) return "la lista vacía tiene totales distintos de 0";
            return "";
        }
        if (cabeza->anterior == nullptr || cabeza->anterior->siguiente != cabeza) return "la cabecera no cierra el círculo";

        int artistas = 0;
        int obras = 0;
        const NodoArtista *artista = cabeza;
        do {
            ++artistas;
            if (artistas > lista.cantidadArtistas()) return "la cabecera tiene más nodos de los esperados (¿ciclo roto?)";
            if (artista->siguiente == nullptr || artista->anterior == nullptr) return "un artista tiene un puntero nulo";
            if (artista->siguiente->anterior != artista) return "siguiente/anterior no son simétricos en la cabecera";
            if (artista->siguiente != cabeza && artista->siguiente->idArtista <= artista->idArtista) return "la cabecera no está ordenada por id";

            int obrasArtista = 0;
            const NodoObra *previo = nullptr;
            for (const NodoObra *nodo = artista->primeraObra; nodo != nullptr; nodo = nodo->siguiente) {
                ++obrasArtista;
                if (nodo->anterior != previo) return "la lista de obras del artista " + std::to_string(artista->idArtista) + " no es simétrica";
                if (nodo->obra == nullptr || nodo->obra->lienzo == nullptr) return "una obra o su lienzo es nulo";
                if (nodo->obra->idArtista != artista->idArtista) return "una obra está en la cartera de otro artista";
                previo = nodo;
            }
            if (artista->ultimaObra != previo) return "ultimaObra no apunta al último nodo";
            if (obrasArtista != artista->cantidadObras) return "cantidadObras no coincide con la lista";
            obras += obrasArtista;
            artista = artista->siguiente;
        } while (artista != cabeza);

        if (artistas != lista.cantidadArtistas()) return "el total de artistas no coincide";
        if (obras != lista.cantidadObras()) return "el total de obras no coincide";
        return "";
    }

    template <typename Excepcion, typename Funcion>
    bool lanza(Funcion funcion) {
        try {
            funcion();
        } catch (const Excepcion &) {
            return true;
        }
        return false;
    }

    // Generamos el SVG si Graphviz está instalado; si no, dejamos al menos el .dot.
    void generarReporte(Contador &contador, const ListaDeListas &lista, const std::string &titulo,
                        const std::string &nombre) {
        try {
            const std::string ruta = GeneradorGraphviz::generarSvg(lista.generarDot(titulo), nombre);
            contador.verificar(true, "SVG generado en " + ruta);
        } catch (const std::runtime_error &error) {
            const std::string rutaDot = GeneradorGraphviz::guardarDot(lista.generarDot(titulo), nombre);
            std::cout << "  [AVISO] " << error.what() << "\n          Dejamos el DOT en " << rutaDot << "\n";
        }
    }

    const std::string LIENZO_CRUZ = R"([
        { "id_capa": 1, "pixeles": [
            {"fila": 0, "columna": 1, "color": "#FF0000"},
            {"fila": 1, "columna": 0, "color": "#FF0000"},
            {"fila": 1, "columna": 1, "color": "#FF0000"},
            {"fila": 1, "columna": 2, "color": "#FF0000"},
            {"fila": 2, "columna": 1, "color": "#FF0000"}
        ] }
    ])";

    // ------------------------------------------------------------------------------------------

    void probarModeloObra(Contador &c) {
        std::cout << "\n-- Modelo Obra y estados --\n";
        c.verificar(Obra::formatearCodigo(1) == "ART-001", "el id 1 se muestra como ART-001");
        c.verificar(Obra::formatearCodigo(42) == "ART-042", "el id 42 se muestra como ART-042");
        c.verificar(Obra::formatearCodigo(1234) == "ART-1234", "con más de 3 dígitos no recortamos");
        c.verificar(estadoDesdeClave("en_revision") == EstadoObra::EnRevision, "leemos la clave sin importar mayúsculas");
        c.verificar(estadoAClave(EstadoObra::Aceptado) == "ACEPTADO" && estadoATexto(EstadoObra::EnRevision) == "En Revisión",
                    "convertimos los estados a clave y a texto");
        c.verificar(lanza<std::invalid_argument>([] { estadoDesdeClave("PUBLICADO"); }), "rechazamos un estado que no existe");
        c.verificar(transicionValida(EstadoObra::Borrador, EstadoObra::EnRevision) &&
                    transicionValida(EstadoObra::EnRevision, EstadoObra::Rechazado),
                    "permitimos Borrador -> En Revisión -> Rechazado");
        c.verificar(!transicionValida(EstadoObra::Borrador, EstadoObra::Aceptado) &&
                    !transicionValida(EstadoObra::Aceptado, EstadoObra::Rechazado),
                    "no permitimos saltar la revisión ni reevaluar");

        Obra obra(7, "Prueba", 3);
        c.verificar(obra.estado == EstadoObra::Borrador && obra.lienzo != nullptr && obra.lienzo->estaVacia(),
                    "una obra nueva está en Borrador con un lienzo vacío");
    }

    void probarListaVacia(Contador &c) {
        std::cout << "\n-- Lista vacía --\n";
        ListaDeListas lista;
        c.verificar(lista.estaVacia() && lista.primerArtista() == nullptr, "una lista nueva está vacía");
        c.verificar(lista.buscarArtista(1) == nullptr && lista.buscarObra(1) == nullptr, "buscar en una lista vacía devuelve nullptr");
        c.verificar(!lista.eliminarArtista(1) && !lista.eliminarObra(1), "eliminar en una lista vacía devuelve false");
        c.verificar(lista.obrasPorEstadoJson(EstadoObra::EnRevision, -1) == "[]", "no hay obras en revisión");
        c.verificar(lista.generarDot().find("VACIA") != std::string::npos, "el DOT de una lista vacía muestra un aviso");
    }

    void probarArtistas(Contador &c) {
        std::cout << "\n-- Cabecera circular de artistas --\n";
        ListaDeListas lista;
        // Insertamos en desorden para comprobar que la cabecera queda ordenada por id.
        NodoArtista *jens = lista.agregarArtista(20, "Jens Pablo");
        c.verificar(jens->siguiente == jens && jens->anterior == jens, "un solo artista se apunta a sí mismo en ambos sentidos");
        lista.agregarArtista(5, "Alejandra Gonzalez");
        lista.agregarArtista(30, "Theo Pablo");
        lista.agregarArtista(10, "Ana Lucía");

        c.verificar(lista.cantidadArtistas() == 4, "tenemos 4 artistas");
        c.verificar(lista.primerArtista()->idArtista == 5, "la cabeza es el artista de menor id");
        c.verificar(lista.primerArtista()->anterior->idArtista == 30, "el anterior de la cabeza es el último (cierre circular)");
        c.verificar(lista.buscarArtista(30)->siguiente == lista.primerArtista(), "el siguiente del último es la cabeza");
        c.verificar(lista.buscarArtista(10) != nullptr && lista.buscarArtista(10)->nombre == "Ana Lucía", "buscamos un artista por id");
        c.verificar(lista.buscarArtista(15) == nullptr, "un id que no existe devuelve nullptr");
        c.verificar(revisarIntegridad(lista).empty(), "los enlaces son coherentes " + revisarIntegridad(lista));

        c.verificar(lanza<std::invalid_argument>([&] { lista.agregarArtista(10, "Repetido"); }), "rechazamos un id de artista repetido");
        c.verificar(lanza<std::invalid_argument>([&] { lista.agregarArtista(99, ""); }), "rechazamos un nombre vacío");
        c.verificar(lista.cantidadArtistas() == 4, "un error no modifica la cabecera");

        // Eliminamos la cabeza, uno de en medio y el último.
        c.verificar(lista.eliminarArtista(5), "eliminamos la cabeza");
        c.verificar(lista.primerArtista()->idArtista == 10, "la cabeza pasa al siguiente artista");
        c.verificar(lista.eliminarArtista(20), "eliminamos un artista de en medio");
        c.verificar(lista.buscarArtista(10)->siguiente->idArtista == 30, "el anterior y el siguiente quedan enlazados");
        c.verificar(lista.eliminarArtista(30), "eliminamos el último");
        c.verificar(lista.primerArtista()->siguiente == lista.primerArtista(), "el único que queda vuelve a apuntarse a sí mismo");
        c.verificar(revisarIntegridad(lista).empty(), "los enlaces siguen coherentes " + revisarIntegridad(lista));
        c.verificar(lista.eliminarArtista(10) && lista.estaVacia(), "al eliminar el último artista la lista queda vacía");
        c.verificar(!lista.eliminarArtista(10), "eliminar un artista que ya no existe devuelve false");
    }

    void probarObras(Contador &c) {
        std::cout << "\n-- Listas dobles de obras --\n";
        ListaDeListas lista;
        lista.agregarArtista(1, "Jens Pablo");
        lista.agregarArtista(2, "Theo Pablo");

        Obra *mario = lista.agregarObra(1, "Mario Bros");
        Obra *resident = lista.agregarObra(2, "Resident 4", LIENZO_CRUZ);
        Obra *brawl = lista.agregarObra(1, "Brawl Stars");

        c.verificar(mario->id == 1 && resident->id == 2 && brawl->id == 3, "asignamos ids autoincrementales globales");
        c.verificar(resident->lienzo->cantidadPixeles() == 5, "cargamos el lienzo JSON de la obra (5 píxeles)");
        c.verificar(mario->lienzo->estaVacia(), "sin JSON la obra empieza con el lienzo vacío");

        const NodoArtista *jens = lista.buscarArtista(1);
        c.verificar(jens->cantidadObras == 2 && jens->primeraObra->obra == mario && jens->ultimaObra->obra == brawl,
                    "las obras quedan en orden de creación");
        c.verificar(jens->primeraObra->siguiente->anterior == jens->primeraObra, "la lista interna es doble");
        c.verificar(lista.buscarObra(3) == brawl && lista.buscarObra(99) == nullptr, "buscamos una obra por id en todas las carteras");
        c.verificar(lista.buscarObraDeArtista(1, 2) == nullptr && lista.buscarObraDeArtista(2, 2) == resident,
                    "buscarObraDeArtista solo mira la cartera de ese artista");
        c.verificar(revisarIntegridad(lista).empty(), "los enlaces son coherentes " + revisarIntegridad(lista));

        // Errores al crear: no se crea nada y no se gasta el id.
        c.verificar(lanza<std::invalid_argument>([&] { lista.agregarObra(77, "Huérfana"); }), "rechazamos una obra de un artista que no existe");
        c.verificar(lanza<std::invalid_argument>([&] { lista.agregarObra(1, ""); }), "rechazamos una obra sin nombre");
        c.verificar(lanza<std::invalid_argument>([&] { lista.agregarObra(1, "Rota", "esto no es json"); }), "rechazamos un lienzo JSON inválido");
        c.verificar(lista.cantidadObras() == 3 && lista.siguienteIdObra() == 4, "un error no crea obras ni gasta ids");

        // Eliminar una obra: extremo inicial y luego la única que queda.
        c.verificar(lista.eliminarObra(1), "eliminamos la primera obra de Jens");
        c.verificar(jens->primeraObra->obra == brawl && jens->primeraObra->anterior == nullptr, "Brawl Stars pasa a ser la primera");
        c.verificar(lista.eliminarObra(3) && jens->primeraObra == nullptr && jens->ultimaObra == nullptr,
                    "al quitar la última obra la cartera queda vacía");
        c.verificar(!lista.eliminarObra(3), "eliminar una obra que ya no existe devuelve false");
        c.verificar(lista.agregarObra(1, "Nueva")->id == 4, "los ids no se reutilizan después de eliminar");
        c.verificar(revisarIntegridad(lista).empty(), "los enlaces siguen coherentes " + revisarIntegridad(lista));
    }

    void probarEstados(Contador &c) {
        std::cout << "\n-- Ciclo de vida y obras en revisión --\n";
        ListaDeListas lista;
        lista.agregarArtista(1, "Jens Pablo");
        lista.agregarArtista(2, "Theo Pablo");
        lista.agregarObra(1, "Mario Bros");    // ART-001
        lista.agregarObra(1, "Brawl Stars");   // ART-002
        lista.agregarObra(2, "Resident 4");    // ART-003
        lista.agregarObra(2, "Zelda");         // ART-004

        lista.cambiarEstado(1, EstadoObra::EnRevision);
        lista.cambiarEstado(3, EstadoObra::EnRevision);
        lista.cambiarEstado(4, EstadoObra::EnRevision);

        int enRevision = 0;
        lista.recorrerObras(EstadoObra::EnRevision, [&](const NodoArtista &, const Obra &) { ++enRevision; });
        c.verificar(enRevision == 3, "encontramos 3 obras en revisión entre todos los artistas");

        const nlohmann::json pendientes = nlohmann::json::parse(lista.obrasPorEstadoJson(EstadoObra::EnRevision));
        c.verificar(pendientes.size() == 3 && pendientes[0]["codigo"] == "ART-001" && pendientes[1]["nombreArtista"] == "Theo Pablo",
                    "el JSON de obras en revisión trae código y artista");

        lista.cambiarEstado(1, EstadoObra::Aceptado);
        lista.cambiarEstado(3, EstadoObra::Rechazado);
        c.verificar(lista.buscarObra(1)->estado == EstadoObra::Aceptado, "aceptamos ART-001");
        c.verificar(lista.cantidadObras() == 4, "evaluar una obra no la quita de la lista de listas");
        c.verificar(lista.contarObras(1, EstadoObra::Aceptado) == 1 && lista.contarObras(2, EstadoObra::Aceptado) == 0,
                    "contamos las obras aprobadas de cada artista (para el semáforo)");

        c.verificar(lanza<std::logic_error>([&] { lista.cambiarEstado(1, EstadoObra::Rechazado); }), "no reevaluamos una obra aceptada");
        c.verificar(lanza<std::logic_error>([&] { lista.cambiarEstado(2, EstadoObra::Aceptado); }), "no aceptamos un borrador sin revisión");
        c.verificar(lanza<std::invalid_argument>([&] { lista.cambiarEstado(50, EstadoObra::EnRevision); }), "no cambiamos el estado de una obra inexistente");

        try {
            lista.cambiarEstado(3, EstadoObra::Aceptado);
        } catch (const std::logic_error &error) {
            std::cout << "  Ejemplo de mensaje de error: " << error.what() << "\n";
        }

        const nlohmann::json cartera = nlohmann::json::parse(lista.obrasDeArtistaJson(2));
        c.verificar(cartera.size() == 2 && cartera[0]["estado"] == "RECHAZADO" && cartera[1]["estado"] == "EN_REVISION",
                    "el JSON de la cartera trae el estado de cada obra");
        c.verificar(lanza<std::invalid_argument>([&] { (void) lista.obrasDeArtistaJson(9); }), "pedir la cartera de un artista inexistente es un error");
    }

    void probarEliminarConCartera(Contador &c) {
        std::cout << "\n-- Eliminar un artista con toda su cartera --\n";
        ListaDeListas lista;
        lista.agregarArtista(1, "Uno");
        lista.agregarArtista(2, "Dos");
        lista.agregarArtista(3, "Tres");
        for (int i = 0; i < 50; ++i) {
            // Cada obra lleva un lienzo con píxeles, para que liberar memoria tenga algo que hacer.
            lista.agregarObra(2, "Obra " + std::to_string(i), LIENZO_CRUZ);
        }
        lista.agregarObra(1, "Sobreviviente");
        c.verificar(lista.cantidadObras() == 51, "tenemos 51 obras");

        c.verificar(lista.eliminarArtista(2), "eliminamos al artista con 50 obras");
        c.verificar(lista.cantidadObras() == 1 && lista.cantidadArtistas() == 2, "se fueron sus 50 obras y sus lienzos");
        c.verificar(lista.buscarObra(10) == nullptr && lista.buscarObra(51) != nullptr, "las obras de los demás siguen ahí");
        c.verificar(lista.buscarArtista(1)->siguiente->idArtista == 3, "la cabecera sigue cerrada: 1 <-> 3");
        c.verificar(revisarIntegridad(lista).empty(), "los enlaces siguen coherentes " + revisarIntegridad(lista));

        lista.limpiar();
        c.verificar(lista.estaVacia() && lista.cantidadObras() == 0, "limpiar deja la lista vacía");
        c.verificar(lista.siguienteIdObra() == 52, "limpiar no reinicia el contador de ids");
    }

    void probarReporte(Contador &c) {
        std::cout << "\n-- Reporte Graphviz --\n";
        // Armamos el mismo ejemplo del enunciado y le agregamos obras en todos los estados.
        ListaDeListas lista;
        lista.agregarArtista(1, "Jens Pablo");
        lista.agregarArtista(2, "Alejandra Gonzalez");
        lista.agregarArtista(3, "Theo Pablo");
        lista.agregarArtista(4, "Ana Lucía");
        lista.agregarObra(1, "Mario Bros", LIENZO_CRUZ);
        lista.agregarObra(1, "Brawl Stars");
        lista.agregarObra(3, "Resident 4", LIENZO_CRUZ);
        lista.agregarObra(4, "Atardecer");
        lista.agregarObra(4, "Castillo", LIENZO_CRUZ);
        lista.agregarObra(4, "Dragón \"rojo\"");
        lista.cambiarEstado(1, EstadoObra::EnRevision);
        lista.cambiarEstado(1, EstadoObra::Aceptado);
        lista.cambiarEstado(3, EstadoObra::EnRevision);
        lista.cambiarEstado(5, EstadoObra::EnRevision);
        lista.cambiarEstado(5, EstadoObra::Rechazado);

        const std::string dot = lista.generarDot("Inventario de Arte");
        c.verificar(dot.find("A4 -> A1") != std::string::npos && dot.find("A1 -> A4") != std::string::npos,
                    "el DOT dibuja el cierre circular en ambos sentidos");
        c.verificar(dot.find("O1 -> O2 [dir=both]") != std::string::npos, "el DOT dibuja la lista interna doble");
        c.verificar(dot.find("Dragón \\\"rojo\\\"") != std::string::npos, "escapamos las comillas de los nombres");
        generarReporte(c, lista, "Inventario de Arte (Lista de Listas)", "lista_de_listas");

        // También el caso de un solo artista, donde el círculo se cierra sobre sí mismo.
        ListaDeListas solo;
        solo.agregarArtista(7, "Solitario");
        solo.agregarObra(7, "Única");
        generarReporte(c, solo, "Lista de Listas con un solo artista", "lista_de_listas_un_artista");
    }
}

void probarListaDeListas(Contador &contador) {
    std::cout << "\n===== Lista de Listas =====\n";
    probarModeloObra(contador);
    probarListaVacia(contador);
    probarArtistas(contador);
    probarObras(contador);
    probarEstados(contador);
    probarEliminarConCartera(contador);
    probarReporte(contador);
}

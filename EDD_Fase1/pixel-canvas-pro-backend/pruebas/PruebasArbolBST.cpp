// Pruebas del BST de usuarios con semáforo (Fase 4).
// Las ejecutamos con el objetivo "pruebas_backend" de CLion; no levantan el servidor HTTP.

#include <climits>
#include <iostream>
#include <stdexcept>
#include <string>

#include <json.hpp>

#include "Pruebas.h"
#include "estructuras/ArbolBST.h"
#include "estructuras/ListaDeListas.h"
#include "graphviz/GeneradorGraphviz.h"

namespace {
    // Revisamos recursivamente la propiedad del BST: cada id está estrictamente entre los límites
    // que le imponen sus ancestros. Contamos los nodos de paso. Devolvemos el primer problema.
    std::string revisarSubarbol(const NodoUsuario *nodo, long long minimo, long long maximo, int &nodos) {
        if (nodo == nullptr) return "";
        ++nodos;
        const int id = nodo->usuario.id;
        if (id <= minimo || id >= maximo) return "el id " + std::to_string(id) + " está en el lado equivocado";
        std::string problema = revisarSubarbol(nodo->izquierdo, minimo, id, nodos);
        if (!problema.empty()) return problema;
        return revisarSubarbol(nodo->derecho, id, maximo, nodos);
    }

    std::string revisarIntegridad(const ArbolBST &arbol) {
        int nodos = 0;
        std::string problema = revisarSubarbol(arbol.raiz(), LLONG_MIN, LLONG_MAX, nodos);
        if (!problema.empty()) return problema;
        if (nodos != arbol.cantidad()) return "cantidad() no coincide con los nodos del árbol";
        if (arbol.estaVacio() != (nodos == 0)) return "estaVacio() no coincide";
        return "";
    }

    // Juntamos los ids de un recorrido en un texto como "50 30 20".
    std::string idsDe(const ArbolBST &arbol, Recorrido recorrido) {
        std::string texto;
        arbol.recorrer(recorrido, [&](const Usuario &usuario) {
            if (!texto.empty()) texto += " ";
            texto += std::to_string(usuario.id);
        });
        return texto;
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

    std::string correoDe(int id) {
        return "usuario" + std::to_string(id) + "@pixel.com";
    }

    // Insertamos artistas sin cartera con datos generados a partir del id.
    void insertarIds(ArbolBST &arbol, std::initializer_list<int> ids) {
        for (int id : ids) {
            arbol.insertar(id, "Usuario " + std::to_string(id), correoDe(id), "clave");
        }
    }

    // Creamos "aceptadas" obras aceptadas en la cartera del artista, más una rechazada y un
    // borrador que no deben contar para el semáforo.
    void prepararCartera(ListaDeListas &lista, int idArtista, int aceptadas) {
        for (int i = 0; i < aceptadas; ++i) {
            const Obra *obra = lista.agregarObra(idArtista, "Aceptada " + std::to_string(i));
            lista.cambiarEstado(obra->id, EstadoObra::EnRevision);
            lista.cambiarEstado(obra->id, EstadoObra::Aceptado);
        }
        const Obra *rechazada = lista.agregarObra(idArtista, "Rechazada");
        lista.cambiarEstado(rechazada->id, EstadoObra::EnRevision);
        lista.cambiarEstado(rechazada->id, EstadoObra::Rechazado);
        lista.agregarObra(idArtista, "Borrador");
    }

    // Generamos el SVG si Graphviz está instalado; si no, dejamos al menos el .dot.
    void generarReporte(Contador &contador, const ArbolBST &arbol, const std::string &titulo,
                        const std::string &nombre) {
        try {
            const std::string ruta = GeneradorGraphviz::generarSvg(arbol.generarDot(titulo), nombre);
            contador.verificar(true, "SVG generado en " + ruta);
        } catch (const std::runtime_error &error) {
            const std::string rutaDot = GeneradorGraphviz::guardarDot(arbol.generarDot(titulo), nombre);
            std::cout << "  [AVISO] " << error.what() << "\n          Dejamos el DOT en " << rutaDot << "\n";
        }
    }

    // ------------------------------------------------------------------------------------------

    void probarModeloUsuario(Contador &c) {
        std::cout << "\n-- Modelo Usuario y semáforo --\n";
        c.verificar(semaforoDesdeAprobadas(0) == Semaforo::Amarillo && semaforoDesdeAprobadas(2) == Semaforo::Amarillo,
                    "de 0 a 2 obras aprobadas el semáforo es amarillo");
        c.verificar(semaforoDesdeAprobadas(3) == Semaforo::Azul && semaforoDesdeAprobadas(5) == Semaforo::Azul,
                    "de 3 a 5 obras aprobadas el semáforo es azul");
        c.verificar(semaforoDesdeAprobadas(6) == Semaforo::Verde && semaforoDesdeAprobadas(40) == Semaforo::Verde,
                    "de 6 en adelante el semáforo es verde");
        c.verificar(semaforoDesdeAprobadas(-1) == Semaforo::NoAplica, "un conteo negativo (administrador) no aplica");
        c.verificar(semaforoAClave(Semaforo::Azul) == "AZUL" && semaforoATexto(Semaforo::NoAplica) == "N/A",
                    "convertimos el semáforo a clave y a texto");
        c.verificar(rolAClave(Rol::Administrador) == "ADMIN" && rolATexto(Rol::Artista) == "Artista",
                    "convertimos el rol a clave y a texto");
        c.verificar(normalizarCorreo("  Jens@Example.COM ") == "jens@example.com",
                    "normalizamos el correo: sin espacios y en minúsculas");
        c.verificar(correoValido("jens@example.com") && correoValido("a.b@c.org.gt"), "aceptamos correos bien formados");
        c.verificar(!correoValido("jens") && !correoValido("@example.com") && !correoValido("jens@example") &&
                    !correoValido("jens@.com") && !correoValido("je ns@example.com") && !correoValido("a@b@c.com") &&
                    !correoValido("jens@example."),
                    "rechazamos correos sin arroba, sin dominio, con espacios o con dos arrobas");

        Usuario admin(0, "Admin", "PixelAdmin@PixelArt.org", "VD2026", Rol::Administrador);
        c.verificar(admin.correo == "pixeladmin@pixelart.org", "el constructor guarda el correo normalizado");
        c.verificar(admin.obrasAprobadas() == -1 && admin.semaforo() == Semaforo::NoAplica,
                    "el administrador no tiene conteo ni semáforo");
        Usuario sinCartera(5, "Nuevo", "nuevo@pixel.com", "x", Rol::Artista);
        c.verificar(sinCartera.obrasAprobadas() == 0 && sinCartera.semaforo() == Semaforo::Amarillo,
                    "un artista sin cartera enlazada cuenta 0 y queda en amarillo");
    }

    void probarArbolVacio(Contador &c) {
        std::cout << "\n-- Árbol vacío --\n";
        ArbolBST arbol;
        c.verificar(arbol.estaVacio() && arbol.cantidad() == 0 && arbol.altura() == 0 && arbol.raiz() == nullptr,
                    "un árbol nuevo está vacío y tiene altura 0");
        c.verificar(arbol.buscar(1) == nullptr && arbol.buscarPorCorreo("a@b.com") == nullptr,
                    "buscar en un árbol vacío devuelve nullptr");
        c.verificar(!arbol.eliminar(1), "eliminar en un árbol vacío devuelve false");
        c.verificar(idsDe(arbol, Recorrido::Inorden).empty() && arbol.recorridoJson() == "[]",
                    "los recorridos de un árbol vacío no visitan nada");
        c.verificar(arbol.generarDot().find("no tiene usuarios") != std::string::npos,
                    "el DOT de un árbol vacío lo indica");
    }

    void probarInsercion(Contador &c) {
        std::cout << "\n-- Inserción --\n";
        ArbolBST arbol;
        insertarIds(arbol, {50, 30, 70, 20, 40, 60, 80});
        const NodoUsuario *raiz = arbol.raiz();
        c.verificar(arbol.cantidad() == 7 && arbol.altura() == 3, "insertamos 7 usuarios en un árbol de altura 3");
        c.verificar(raiz->usuario.id == 50 && raiz->izquierdo->usuario.id == 30 && raiz->derecho->usuario.id == 70,
                    "el primero es la raíz; los menores van a la izquierda y los mayores a la derecha");
        c.verificar(raiz->izquierdo->izquierdo->usuario.id == 20 && raiz->izquierdo->derecho->usuario.id == 40 &&
                    raiz->derecho->izquierdo->usuario.id == 60 && raiz->derecho->derecho->usuario.id == 80,
                    "los nietos quedan en su lugar");
        c.verificar(revisarIntegridad(arbol).empty(), "se cumple la propiedad del BST " + revisarIntegridad(arbol));

        Usuario *nuevo = arbol.insertar(45, "  Ana Lucía  ", " Ana@Pixel.com ", "123");
        c.verificar(nuevo != nullptr && nuevo->nombre == "Ana Lucía" && nuevo->correo == "ana@pixel.com" &&
                    nuevo->rol == Rol::Artista && nuevo->cartera == nullptr,
                    "insertar devuelve el usuario con nombre recortado, correo normalizado y rol Artista");
        c.verificar(arbol.raiz()->izquierdo->derecho->derecho == nullptr ||
                    arbol.raiz()->izquierdo->derecho->derecho->usuario.id == 45,
                    "el 45 queda a la derecha del 40");

        const int antes = arbol.cantidad();
        c.verificar(lanza<std::invalid_argument>([&] { arbol.insertar(30, "Otro", "otro@pixel.com", "x"); }),
                    "rechazamos un id repetido");
        c.verificar(lanza<std::invalid_argument>([&] { arbol.insertar(99, "Otro", "ANA@pixel.com", "x"); }),
                    "rechazamos un correo repetido aunque cambien las mayúsculas");
        c.verificar(lanza<std::invalid_argument>([&] { arbol.insertar(99, "Otro", "sin-arroba", "x"); }),
                    "rechazamos un correo inválido");
        c.verificar(lanza<std::invalid_argument>([&] { arbol.insertar(99, "   ", "otro@pixel.com", "x"); }),
                    "rechazamos un nombre vacío");
        c.verificar(lanza<std::invalid_argument>([&] { arbol.insertar(99, "Otro", "otro@pixel.com", ""); }),
                    "rechazamos una contraseña vacía");
        c.verificar(lanza<std::invalid_argument>([&] { arbol.insertar(-4, "Otro", "otro@pixel.com", "x"); }),
                    "rechazamos un id negativo");
        c.verificar(arbol.cantidad() == antes && arbol.buscar(99) == nullptr, "un rechazo no deja nada a medias");

        try {
            arbol.insertar(30, "Otro", "otro@pixel.com", "x");
        } catch (const std::invalid_argument &error) {
            c.verificar(std::string(error.what()).find("id 30") != std::string::npos,
                        "el mensaje del rechazo dice el motivo: " + std::string(error.what()));
        }
        c.verificar(arbol.motivoRechazo(99, "Otro", "otro@pixel.com", "x").empty() &&
                    !arbol.motivoRechazo(50, "Otro", "otro@pixel.com", "x").empty(),
                    "motivoRechazo valida sin insertar");
    }

    void probarBusqueda(Contador &c) {
        std::cout << "\n-- Búsqueda --\n";
        ArbolBST arbol;
        insertarIds(arbol, {50, 30, 70, 20, 40, 60, 80});
        arbol.insertar(0, "Administrador", "pixeladmin@pixelart.org", "VD2026", Rol::Administrador);

        const Usuario *encontrado = arbol.buscar(60);
        c.verificar(encontrado != nullptr && encontrado->nombre == "Usuario 60", "encontramos un usuario por id");
        c.verificar(arbol.buscar(0) != nullptr && arbol.buscar(0)->esAdministrador(), "encontramos al administrador por id");
        c.verificar(arbol.buscar(65) == nullptr, "buscar un id que no existe devuelve nullptr");

        const Usuario *porCorreo = arbol.buscarPorCorreo("  USUARIO80@pixel.com");
        c.verificar(porCorreo != nullptr && porCorreo->id == 80, "encontramos por correo sin importar mayúsculas ni espacios");
        c.verificar(arbol.buscarPorCorreo("PixelAdmin@PixelArt.org") == arbol.buscar(0),
                    "el login del administrador encuentra su nodo");
        c.verificar(arbol.buscarPorCorreo("nadie@pixel.com") == nullptr, "un correo que no existe devuelve nullptr");

        Usuario *editable = arbol.buscar(40);
        editable->nombre = "Renombrado";
        c.verificar(arbol.buscar(40)->nombre == "Renombrado", "buscar devuelve el usuario real, no una copia");
    }

    void probarRecorridos(Contador &c) {
        std::cout << "\n-- Recorridos --\n";
        ArbolBST arbol;
        insertarIds(arbol, {50, 30, 70, 20, 40, 60, 80});
        c.verificar(idsDe(arbol, Recorrido::Preorden) == "50 30 20 40 70 60 80", "preorden: raíz, izquierda, derecha");
        c.verificar(idsDe(arbol, Recorrido::Inorden) == "20 30 40 50 60 70 80", "inorden: ids de menor a mayor");
        c.verificar(idsDe(arbol, Recorrido::Postorden) == "20 40 30 60 80 70 50", "postorden: izquierda, derecha, raíz");

        int visitados = 0;
        arbol.preorden([&](const Usuario &) { ++visitados; });
        arbol.inorden([&](const Usuario &) { ++visitados; });
        arbol.postorden([&](const Usuario &) { ++visitados; });
        c.verificar(visitados == 21, "preorden, inorden y postorden visitan cada usuario una vez");

        c.verificar(recorridoDesdeTexto("pre") == Recorrido::Preorden && recorridoDesdeTexto("IN") == Recorrido::Inorden &&
                    recorridoDesdeTexto("postorden") == Recorrido::Postorden,
                    "leemos el recorrido desde el texto de la ruta");
        c.verificar(lanza<std::invalid_argument>([] { recorridoDesdeTexto("niveles"); }), "rechazamos un recorrido desconocido");

        const auto json = nlohmann::json::parse(arbol.recorridoJson(Recorrido::Postorden));
        c.verificar(json.is_array() && json.size() == 7 && json[0]["id"] == 20 && json[0]["posicion"] == 1 &&
                    json[6]["id"] == 50 && json[6]["posicion"] == 7,
                    "el JSON del recorrido trae los usuarios en orden con su posición");
        c.verificar(json[0]["semaforo"] == "AMARILLO" && json[0]["obrasAprobadas"] == 0 && json[0]["rol"] == "ARTISTA",
                    "el JSON incluye rol, obras aprobadas y semáforo");
        c.verificar(!json[0].contains("contrasena") && arbol.recorridoJson().find("clave") == std::string::npos,
                    "el JSON nunca incluye la contraseña");
    }

    void probarEliminacion(Contador &c) {
        std::cout << "\n-- Eliminación --\n";
        ArbolBST arbol;
        //              50
        //          30        70
        //        20  40    60    80
        //       10        55 65    90
        //                     68
        insertarIds(arbol, {50, 30, 70, 20, 40, 60, 80, 10, 55, 65, 90, 68});

        c.verificar(arbol.eliminar(10) && arbol.buscar(10) == nullptr && arbol.raiz()->izquierdo->izquierdo->izquierdo == nullptr,
                    "caso 1: eliminamos una hoja (10)");
        c.verificar(revisarIntegridad(arbol).empty(), "el árbol sigue siendo un BST " + revisarIntegridad(arbol));

        c.verificar(arbol.eliminar(80) && arbol.raiz()->derecho->derecho->usuario.id == 90,
                    "caso 2: eliminamos un nodo con un hijo (80) y su hijo 90 sube");
        c.verificar(revisarIntegridad(arbol).empty(), "el árbol sigue siendo un BST " + revisarIntegridad(arbol));

        // El sucesor inorden de 60 es 65, que es su hijo derecho directo.
        Usuario *usuario65 = arbol.buscar(65);
        c.verificar(arbol.eliminar(60) && arbol.raiz()->derecho->izquierdo->usuario.id == 65 &&
                    arbol.raiz()->derecho->izquierdo->izquierdo->usuario.id == 55 &&
                    arbol.raiz()->derecho->izquierdo->derecho->usuario.id == 68,
                    "caso 3: eliminamos un nodo con dos hijos (60); su sucesor 65 toma su lugar");
        c.verificar(arbol.buscar(65) == usuario65, "el sucesor conserva su dirección de memoria (movemos el nodo)");
        c.verificar(revisarIntegridad(arbol).empty(), "el árbol sigue siendo un BST " + revisarIntegridad(arbol));

        // El sucesor de la raíz 50 es 55, que está más abajo y no es hijo directo.
        Usuario *usuario55 = arbol.buscar(55);
        Usuario *usuario68 = arbol.buscar(68);
        c.verificar(arbol.eliminar(50) && arbol.raiz()->usuario.id == 55, "caso 3 en la raíz: el sucesor 55 pasa a ser la raíz");
        c.verificar(arbol.buscar(55) == usuario55 && arbol.buscar(68) == usuario68,
                    "los punteros a los demás usuarios siguen siendo válidos");
        c.verificar(idsDe(arbol, Recorrido::Inorden) == "20 30 40 55 65 68 70 90", "el inorden sigue ordenado");
        c.verificar(revisarIntegridad(arbol).empty(), "el árbol sigue siendo un BST " + revisarIntegridad(arbol));

        c.verificar(!arbol.eliminar(50) && arbol.cantidad() == 8, "eliminar un id que ya no existe devuelve false");

        arbol.insertar(1, "Administrador", "pixeladmin@pixelart.org", "VD2026", Rol::Administrador);
        c.verificar(lanza<std::logic_error>([&] { arbol.eliminar(1); }) && arbol.buscar(1) != nullptr,
                    "no se puede eliminar al administrador");

        for (int id : {20, 30, 40, 55, 65, 68, 70, 90}) {
            arbol.eliminar(id);
        }
        c.verificar(arbol.cantidad() == 1 && arbol.raiz()->usuario.id == 1 && arbol.raiz()->izquierdo == nullptr &&
                    arbol.raiz()->derecho == nullptr,
                    "al eliminar a todos los artistas solo queda el administrador");

        ArbolBST solo;
        insertarIds(solo, {7});
        c.verificar(solo.eliminar(7) && solo.estaVacio() && solo.raiz() == nullptr, "eliminar la única raíz deja el árbol vacío");
        solo.insertar(7, "De nuevo", correoDe(7), "x");
        c.verificar(solo.cantidad() == 1, "después de eliminar podemos volver a usar el mismo id y correo");
    }

    void probarSemaforo(Contador &c) {
        std::cout << "\n-- Semáforo enlazado a la Lista de Listas --\n";
        ListaDeListas lista;
        ArbolBST arbol;
        arbol.insertar(0, "Administrador", "pixeladmin@pixelart.org", "VD2026", Rol::Administrador);
        // Los insertamos en desorden para que el reporte muestre un árbol y no una lista.
        const int casos[][2] = {{30, 3}, {10, 0}, {50, 6}, {20, 2}, {40, 5}};
        for (const auto &caso : casos) {
            const int id = caso[0];
            NodoArtista *cartera = lista.agregarArtista(id, "Artista " + std::to_string(id));
            arbol.insertar(id, "Artista " + std::to_string(id), correoDe(id), "x", Rol::Artista, cartera);
            prepararCartera(lista, id, caso[1]);
        }

        c.verificar(arbol.buscar(30)->cartera == lista.buscarArtista(30), "el usuario apunta a su nodo en la cabecera");
        c.verificar(arbol.buscar(40)->obrasAprobadas() == lista.contarObras(40, EstadoObra::Aceptado) &&
                    arbol.buscar(40)->obrasAprobadas() == 5,
                    "las obras aprobadas coinciden con contarObras(id, Aceptado); rechazadas y borradores no cuentan");
        c.verificar(arbol.buscar(10)->semaforo() == Semaforo::Amarillo && arbol.buscar(20)->semaforo() == Semaforo::Amarillo,
                    "con 0 y 2 aprobadas el semáforo es amarillo");
        c.verificar(arbol.buscar(30)->semaforo() == Semaforo::Azul && arbol.buscar(40)->semaforo() == Semaforo::Azul,
                    "con 3 y 5 aprobadas el semáforo es azul");
        c.verificar(arbol.buscar(50)->semaforo() == Semaforo::Verde, "con 6 aprobadas el semáforo es verde");
        c.verificar(arbol.buscar(0)->semaforo() == Semaforo::NoAplica, "el administrador no tiene semáforo");

        // El semáforo se calcula en cada consulta: si el artista aprueba otra obra, cambia de color.
        const Obra *nueva = lista.agregarObra(20, "La tercera");
        lista.cambiarEstado(nueva->id, EstadoObra::EnRevision);
        c.verificar(arbol.buscar(20)->semaforo() == Semaforo::Amarillo, "una obra en revisión todavía no cuenta");
        lista.cambiarEstado(nueva->id, EstadoObra::Aceptado);
        c.verificar(arbol.buscar(20)->semaforo() == Semaforo::Azul, "al aprobar la tercera obra pasa de amarillo a azul");

        const std::string dot = arbol.generarDot();
        c.verificar(dot.find("U50 [fillcolor=\"" + colorSemaforo(Semaforo::Verde) + "\"") != std::string::npos &&
                    dot.find("U30 [fillcolor=\"" + colorSemaforo(Semaforo::Azul) + "\"") != std::string::npos &&
                    dot.find("U10 [fillcolor=\"" + colorSemaforo(Semaforo::Amarillo) + "\"") != std::string::npos,
                    "el DOT pinta cada artista con el color de su semáforo");
        c.verificar(dot.find("U0 [fillcolor=\"" + colorSemaforo(Semaforo::NoAplica) + "\"") != std::string::npos &&
                    dot.find("Obras: N/A") != std::string::npos,
                    "el DOT pinta al administrador en gris con \"Obras: N/A\"");
        c.verificar(dot.find("Obras: 6") != std::string::npos, "el DOT muestra el conteo de obras aprobadas");
        generarReporte(c, arbol, "Árbol de Artistas (BST) - semáforo", "bst_semaforo");
    }

    void probarCargaMasiva(Contador &c) {
        std::cout << "\n-- Carga masiva --\n";
        ListaDeListas lista;
        ArbolBST arbol;
        arbol.insertar(0, "Administrador", "pixeladmin@pixelart.org", "VD2026", Rol::Administrador);

        const std::string json = R"([
            {"id": 180, "nombre": "Jens Pablo", "correo": "jens@example.com", "contrasena": "12345"},
            {"id": 90, "nombre": "Alejandra Gonzalez", "correo": "ale@example.com", "contrasena": "abc"},
            {"id": 250, "nombre": "Theo Pablo", "correo": "theo@example.com", "contraseña": "xyz"},
            {"id": 180, "nombre": "Repetido", "correo": "otro@example.com", "contrasena": "1"},
            {"id": 300, "nombre": "Correo repetido", "correo": "JENS@example.com", "contrasena": "1"},
            {"id": 301, "nombre": "Sin contraseña", "correo": "sin@example.com"},
            {"id": "302", "nombre": "Id de texto", "correo": "texto@example.com", "contrasena": "1"},
            {"id": 303, "nombre": "Correo malo", "correo": "malo.example.com", "contrasena": "1"},
            {"id": 304, "nombre": "Admin falso", "correo": "pixeladmin@pixelart.org", "contrasena": "1"},
            "no soy un objeto",
            {"id": 120, "nombre": "Ana Lucía", "correo": "ana@example.com", "contrasena": "pass"}
        ])";
        const ResultadoCarga resultado = arbol.cargarUsuariosJson(json, &lista);
        c.verificar(resultado.total == 11 && resultado.insertados == 4 && resultado.rechazados == 7,
                    "de 11 registros insertamos 4 y rechazamos 7");
        c.verificar(arbol.cantidad() == 5 && lista.cantidadArtistas() == 4,
                    "los insertados entran al BST y cada uno recibe su cartera en la cabecera");
        c.verificar(idsDe(arbol, Recorrido::Inorden) == "0 90 120 180 250", "el BST queda ordenado por id");
        c.verificar(arbol.buscar(180)->cartera == lista.buscarArtista(180) && arbol.buscar(180)->nombre == "Jens Pablo",
                    "cada artista cargado queda enlazado a su nodo de la cabecera");
        c.verificar(arbol.buscar(250) != nullptr && arbol.buscar(250)->contrasena == "xyz",
                    "aceptamos también el campo \"contraseña\" con eñe");
        c.verificar(revisarIntegridad(arbol).empty(), "el árbol sigue siendo un BST " + revisarIntegridad(arbol));

        const auto reporte = nlohmann::json::parse(resultado.reporteJson);
        const auto &rechazados = reporte["rechazados"];
        c.verificar(reporte["total"] == 11 && reporte["insertados"] == 4 && rechazados.size() == 7,
                    "el reporte JSON trae los totales y la lista de rechazados");
        auto motivoEn = [&](int indice) { return rechazados[indice]["motivo"].get<std::string>(); };
        c.verificar(rechazados[0]["posicion"] == 4 && rechazados[0]["id"] == 180 && motivoEn(0).find("id 180") != std::string::npos,
                    "reportamos el id repetido: " + motivoEn(0));
        c.verificar(rechazados[1]["posicion"] == 5 && motivoEn(1).find("ya está registrado") != std::string::npos,
                    "reportamos el correo repetido: " + motivoEn(1));
        c.verificar(motivoEn(2).find("contrasena") != std::string::npos, "reportamos el campo faltante: " + motivoEn(2));
        c.verificar(rechazados[3]["id"] == "302" && motivoEn(3).find("entero") != std::string::npos,
                    "reportamos el id que no es número: " + motivoEn(3));
        c.verificar(motivoEn(4).find("no es válido") != std::string::npos, "reportamos el correo inválido: " + motivoEn(4));
        c.verificar(motivoEn(5).find("ya está registrado") != std::string::npos,
                    "nadie puede registrarse con el correo del administrador");
        c.verificar(rechazados[6]["posicion"] == 10 && rechazados[6]["id"].is_null(), "reportamos el registro que no es objeto");

        // Una segunda carga con los mismos usuarios los rechaza todos sin tocar el árbol.
        const ResultadoCarga repetida = arbol.cargarUsuariosJson(json, &lista);
        c.verificar(repetida.insertados == 0 && arbol.cantidad() == 5 && lista.cantidadArtistas() == 4,
                    "cargar el mismo archivo dos veces no duplica nada");

        // Si la cabecera ya tiene ese id (aunque el BST no), también lo rechazamos.
        lista.agregarArtista(400, "Huérfano");
        const ResultadoCarga conflicto =
            arbol.cargarUsuariosJson(R"([{"id": 400, "nombre": "X", "correo": "x@example.com", "contrasena": "1"}])", &lista);
        c.verificar(conflicto.rechazados == 1 && arbol.buscar(400) == nullptr, "rechazamos un id que ya tiene cartera");

        // Sin lista de carteras solo insertamos en el BST.
        ArbolBST soloArbol;
        const ResultadoCarga sinCarteras =
            soloArbol.cargarUsuariosJson(R"([{"id": 5, "nombre": "X", "correo": "x@example.com", "contrasena": "1"}])");
        c.verificar(sinCarteras.insertados == 1 && soloArbol.buscar(5)->cartera == nullptr,
                    "sin lista de carteras el usuario queda sin enlazar");

        c.verificar(lanza<std::invalid_argument>([&] { soloArbol.cargarUsuariosJson("[{\"id\": 1,"); }),
                    "un JSON mal formado lanza una excepción");
        c.verificar(lanza<std::invalid_argument>([&] { soloArbol.cargarUsuariosJson(R"({"id": 1})"); }),
                    "un JSON que no es arreglo lanza una excepción");
        c.verificar(soloArbol.cantidad() == 1, "un archivo inválido no inserta nada");
        const ResultadoCarga vacia = soloArbol.cargarUsuariosJson("[]");
        c.verificar(vacia.total == 0 && vacia.insertados == 0, "un arreglo vacío no inserta nada");
    }

    void probarVolumen(Contador &c) {
        std::cout << "\n-- Volumen --\n";
        ArbolBST arbol;
        // Como 37 y 401 son coprimos, i * 37 % 401 recorre todos los ids del 1 al 400 en desorden.
        for (int i = 1; i <= 400; ++i) {
            const int id = i * 37 % 401;
            arbol.insertar(id, "Usuario " + std::to_string(id), correoDe(id), "x");
        }
        c.verificar(arbol.cantidad() == 400 && revisarIntegridad(arbol).empty(), "insertamos 400 usuarios en desorden");
        c.verificar(arbol.buscar(1) != nullptr && arbol.buscar(400) != nullptr && arbol.buscarPorCorreo(correoDe(222)) != nullptr,
                    "los encontramos por id y por correo");

        for (int id = 2; id <= 400; id += 2) {
            arbol.eliminar(id);
        }
        bool soloImpares = true;
        int anterior = -1;
        arbol.inorden([&](const Usuario &usuario) {
            if (usuario.id % 2 == 0 || usuario.id <= anterior) soloImpares = false;
            anterior = usuario.id;
        });
        c.verificar(arbol.cantidad() == 200 && soloImpares, "eliminamos los 200 pares y el inorden sigue ordenado");
        c.verificar(revisarIntegridad(arbol).empty(), "el árbol sigue siendo un BST " + revisarIntegridad(arbol));

        // Insertar en orden ascendente degenera el BST en una lista: altura = cantidad.
        ArbolBST degenerado;
        for (int id = 1; id <= 30; ++id) {
            degenerado.insertar(id, "U", correoDe(id), "x");
        }
        c.verificar(degenerado.altura() == 30, "en orden ascendente el BST queda con altura n (por eso existe el AVL)");

        arbol.limpiar();
        c.verificar(arbol.estaVacio() && arbol.cantidad() == 0, "limpiar deja el árbol vacío");
    }

    void probarReporte(Contador &c) {
        std::cout << "\n-- Reporte Graphviz --\n";
        ListaDeListas lista;
        ArbolBST arbol;
        arbol.insertar(0, "Administrador", "pixeladmin@pixelart.org", "VD2026", Rol::Administrador);
        const int datos[][2] = {{180, 1}, {90, 4}, {250, 7}, {120, 0}, {60, 3}, {300, 6}, {200, 2}, {95, 0}};
        for (const auto &dato : datos) {
            const int id = dato[0];
            NodoArtista *cartera = lista.agregarArtista(id, "Artista " + std::to_string(id));
            arbol.insertar(id, "Artista " + std::to_string(id), correoDe(id), "x", Rol::Artista, cartera);
            prepararCartera(lista, id, dato[1]);
        }
        arbol.buscar(120)->nombre = "Dragón \"rojo\"";

        const std::string dot = arbol.generarDot();
        c.verificar(dot.find("U0 -> U180") != std::string::npos && dot.find("U180 -> U90") != std::string::npos &&
                    dot.find("U180 -> U250") != std::string::npos,
                    "el DOT dibuja las aristas padre -> hijo");
        c.verificar(dot.find("U0_izq [style=invis") != std::string::npos,
                    "agregamos un nodo invisible donde falta un hijo, para respetar izquierda y derecha");
        c.verificar(dot.find("Dragón \\\"rojo\\\"") != std::string::npos, "escapamos las comillas de los nombres");
        c.verificar(dot.find("Usuarios: 9") != std::string::npos, "el título muestra la cantidad de usuarios");
        generarReporte(c, arbol, "Árbol de Artistas (BST)", "bst_usuarios");
    }
}

void probarArbolBST(Contador &contador) {
    std::cout << "\n===== BST de usuarios =====\n";
    probarModeloUsuario(contador);
    probarArbolVacio(contador);
    probarInsercion(contador);
    probarBusqueda(contador);
    probarRecorridos(contador);
    probarEliminacion(contador);
    probarSemaforo(contador);
    probarCargaMasiva(contador);
    probarVolumen(contador);
    probarReporte(contador);
}

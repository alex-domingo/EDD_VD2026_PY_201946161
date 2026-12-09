#ifndef PIXEL_CANVAS_PRO_ARBOL_BST_H
#define PIXEL_CANVAS_PRO_ARBOL_BST_H

#include <functional>
#include <string>

#include "modelos/Usuario.h"

class ListaDeListas;

// ---------------------------------------------------------------------------------------------
// Árbol Binario de Búsqueda de usuarios, ordenado por id.
//
//                 [50]
//               /      \         (izquierdo: ids menores)
//           [20]        [80]
//          /    \           \    (derecho: ids mayores)
//       [10]    [30]        [90]
//
// A la izquierda van los ids menores y a la derecha los mayores; no hay ids repetidos.
// Tampoco permitimos dos usuarios con el mismo correo, porque el login busca por correo.
// Cada artista apunta a su nodo en la cabecera de la Lista de Listas, y de ahí sale el color
// de su semáforo. Igual que en las otras estructuras, solo usamos punteros propios.
// ---------------------------------------------------------------------------------------------

// Nodo del árbol. Es dueño de su usuario (lo guarda por valor).
struct NodoUsuario {
    Usuario usuario;

    NodoUsuario *izquierdo = nullptr;
    NodoUsuario *derecho = nullptr;

    explicit NodoUsuario(Usuario usuario);
};

// Los tres recorridos en profundidad que pide el enunciado.
enum class Recorrido {
    Preorden,
    Inorden,
    Postorden
};

// "pre", "in" o "post" (sin importar mayúsculas), como vendrán en la ruta de la API.
// Lanzamos std::invalid_argument si el texto no corresponde a ningún recorrido.
Recorrido recorridoDesdeTexto(const std::string &texto);
std::string recorridoATexto(Recorrido recorrido);

// Resultado de la carga masiva: los contadores y el detalle en JSON para mostrarlo en la interfaz.
struct ResultadoCarga {
    int total = 0;
    int insertados = 0;
    int rechazados = 0;
    // {"total": n, "insertados": n, "rechazados": [{"posicion", "id", "correo", "motivo"}, ...]}
    std::string reporteJson;
};

class ArbolBST {
public:
    ArbolBST() = default;
    ~ArbolBST();

    // El árbol es dueño de todos sus nodos: no permitimos copias superficiales.
    ArbolBST(const ArbolBST &) = delete;
    ArbolBST &operator=(const ArbolBST &) = delete;

    // ----- Inserción -----

    // Insertamos un usuario en su posición según el id y devolvemos un puntero a él.
    // Lanzamos std::invalid_argument (con el motivo) si el id es negativo o ya existe, si el
    // correo ya está registrado o no es válido, o si el nombre o la contraseña están vacíos.
    Usuario *insertar(int id, const std::string &nombre, const std::string &correo, const std::string &contrasena,
                      Rol rol = Rol::Artista, NodoArtista *cartera = nullptr);

    // Revisamos si se podría insertar ese usuario sin insertarlo. Devolvemos el motivo del
    // rechazo o una cadena vacía si todo está bien.
    std::string motivoRechazo(int id, const std::string &nombre, const std::string &correo,
                              const std::string &contrasena) const;

    // Cargamos un arreglo JSON con el formato del enunciado: [{id, nombre, correo, contrasena}].
    // Todos entran como artistas. Los registros inválidos se saltan y se reportan con su motivo;
    // los válidos se insertan aunque otros fallen. Si recibimos "carteras", también creamos el
    // nodo de cada artista en la cabecera y lo enlazamos.
    // Lanzamos std::invalid_argument solo si el texto no es JSON o no es un arreglo.
    ResultadoCarga cargarUsuariosJson(const std::string &json, ListaDeListas *carteras = nullptr);

    // ----- Búsqueda -----

    // Bajamos por el árbol comparando ids: O(altura).
    Usuario *buscar(int id);
    const Usuario *buscar(int id) const;

    // El árbol está ordenado por id, no por correo, así que lo recorremos completo: O(n).
    // Lo usa el login. Comparamos el correo normalizado (sin importar mayúsculas).
    Usuario *buscarPorCorreo(const std::string &correo);
    const Usuario *buscarPorCorreo(const std::string &correo) const;

    // ----- Eliminación -----

    // Eliminamos con los tres casos: hoja, un hijo y dos hijos (reemplazamos por el sucesor
    // inorden). En el caso de dos hijos movemos el NODO del sucesor, no copiamos sus datos, así
    // los punteros a los demás usuarios siguen siendo válidos.
    // Devolvemos false si el id no existe y lanzamos std::logic_error si es el administrador.
    // No tocamos la cartera del artista: eso lo coordina la capa del sistema (Fase 6).
    bool eliminar(int id);

    // Liberamos todos los nodos.
    void limpiar();

    // ----- Recorridos y consultas -----

    void recorrer(Recorrido recorrido, const std::function<void(const Usuario &)> &visitar) const;
    void preorden(const std::function<void(const Usuario &)> &visitar) const;
    void inorden(const std::function<void(const Usuario &)> &visitar) const;
    void postorden(const std::function<void(const Usuario &)> &visitar) const;

    bool estaVacio() const;
    int cantidad() const;
    // Altura en niveles: 0 si está vacío y 1 si solo tiene la raíz.
    int altura() const;
    const NodoUsuario *raiz() const;

    // ----- JSON (para la API) -----

    // Arreglo con los usuarios en el orden del recorrido; incluye la posición, el rol, las obras
    // aprobadas y el semáforo. Nunca incluye la contraseña.
    std::string recorridoJson(Recorrido recorrido = Recorrido::Inorden, int sangria = 2) const;

    // ----- Graphviz -----

    // Generamos el DOT del árbol con cada artista pintado con su semáforo y el administrador en
    // gris con "Obras: N/A".
    std::string generarDot(const std::string &titulo = "Árbol de Artistas (BST)") const;

private:
    NodoUsuario *raizArbol = nullptr;
    int totalUsuarios = 0;
};

#endif // PIXEL_CANVAS_PRO_ARBOL_BST_H

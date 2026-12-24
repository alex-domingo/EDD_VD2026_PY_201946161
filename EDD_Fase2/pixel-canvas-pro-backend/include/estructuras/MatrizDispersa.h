#ifndef PIXEL_CANVAS_PRO_MATRIZ_DISPERSA_H
#define PIXEL_CANVAS_PRO_MATRIZ_DISPERSA_H

#include <string>

#include "estructuras/ContadorInstancias.h"
#include "modelos/Pixel.h"

// ---------------------------------------------------------------------------------------------
// Matriz Dispersa ortogonal que representa el lienzo de Pixel Art de una obra.
//
// Guardamos en memoria únicamente los píxeles coloreados. Cada píxel es un NodoCelda enlazado en
// cuatro direcciones (arriba, abajo, izquierda y derecha). Las filas y las columnas que tienen al
// menos un píxel se representan con un NodoCabecera; ambas listas de cabeceras están ordenadas
// por índice y son doblemente enlazadas.
//
//                 col 0        col 2        col 5
//   RAIZ ──────── [C0] ─────── [C2] ─────── [C5]
//    │             │            │            │
//   [F0] ───────── · ───────── (0,2) ─────── ·
//    │                          │
//   [F3] ──────── (3,0) ─────── (3,2) ────── (3,5)
//
// No usamos contenedores de la STL para la estructura: todo son punteros propios y memoria
// dinámica que liberamos en el destructor.
// ---------------------------------------------------------------------------------------------

// Nodo de un píxel coloreado. Conoce sus cuatro vecinos ortogonales que también tienen color.
struct NodoCelda : ContadorInstancias<NodoCelda> {
    int fila;
    int columna;
    std::string color;

    NodoCelda *arriba = nullptr;
    NodoCelda *abajo = nullptr;
    NodoCelda *izquierda = nullptr;
    NodoCelda *derecha = nullptr;

    NodoCelda(int fila, int columna, std::string color);
};

// Nodo cabecera de una fila o de una columna.
// En una cabecera de fila, "primero" apunta a la celda más a la izquierda de esa fila.
// En una cabecera de columna, "primero" apunta a la celda más arriba de esa columna.
struct NodoCabecera : ContadorInstancias<NodoCabecera> {
    int indice;

    NodoCabecera *anterior = nullptr;
    NodoCabecera *siguiente = nullptr;
    NodoCelda *primero = nullptr;

    explicit NodoCabecera(int indice);
};

class MatrizDispersa : public ContadorInstancias<MatrizDispersa> {
public:
    MatrizDispersa() = default;
    ~MatrizDispersa();

    // Una matriz es dueña de sus nodos: no permitimos copias superficiales que liberarían
    // la misma memoria dos veces. Sí permitimos moverla (transferir la propiedad de los nodos).
    MatrizDispersa(const MatrizDispersa &) = delete;
    MatrizDispersa &operator=(const MatrizDispersa &) = delete;
    MatrizDispersa(MatrizDispersa &&otra) noexcept;
    MatrizDispersa &operator=(MatrizDispersa &&otra) noexcept;

    // ----- Operaciones básicas -----

    // Pintamos la celda (fila, columna). Si ya tenía color, lo reemplazamos.
    // Devolvemos true si creamos un nodo nuevo y false si solo actualizamos el color.
    // Lanzamos std::invalid_argument si la coordenada es negativa o el color no es "#RRGGBB".
    bool insertar(int fila, int columna, const std::string &color);
    bool insertar(const Pixel &pixel);

    // Borramos el píxel (la celda queda vacía). Si su fila o su columna se quedan sin píxeles,
    // también borramos la cabecera. Devolvemos false si la celda ya estaba vacía.
    bool eliminar(int fila, int columna);

    // Devolvemos el nodo de la celda o nullptr si está vacía.
    const NodoCelda *buscar(int fila, int columna) const;

    // Devolvemos el color de la celda o una cadena vacía si no tiene color.
    std::string obtenerColor(int fila, int columna) const;

    // Liberamos todos los nodos y dejamos la matriz vacía.
    void limpiar();

    // ----- Consultas -----

    bool estaVacia() const;
    int cantidadPixeles() const;
    int cantidadFilasConPixeles() const;
    int cantidadColumnasConPixeles() const;

    // Tamaño lógico del lienzo: el mayor entre el tamaño mínimo que fijemos y lo que ocupan
    // los píxeles (fila máxima + 1, columna máxima + 1). Con estos valores dibujamos la cuadrícula.
    int alto() const;
    int ancho() const;

    // Fijamos un tamaño mínimo del lienzo (por ejemplo, al crear una obra en blanco de 16x16).
    void establecerTamanoMinimo(int filas, int columnas);

    // Permitimos recorrer la estructura desde fuera (exportar, API) sin poder modificarla.
    const NodoCabecera *primeraFila() const;
    const NodoCabecera *primeraColumna() const;

    // ----- JSON -----

    // Cargamos un lienzo con el formato del enunciado:
    //   [ { "id_capa": 1, "pixeles": [ { "fila": 0, "columna": 2, "color": "#FF0000" } ] } ]
    // Aplicamos las capas en orden ascendente de id_capa; si dos capas pintan la misma celda,
    // gana la última. Si el JSON tiene cualquier error lanzamos std::invalid_argument y la matriz
    // queda exactamente como estaba (cargamos primero en una matriz temporal).
    // Si "reemplazar" es true borramos el lienzo actual; si es false pintamos encima.
    void cargarDesdeJson(const std::string &textoJson, bool reemplazar = true);

    // Exportamos el lienzo al mismo formato, en una sola capa (id_capa = 1) recorrida por filas.
    std::string exportarJson(int sangria = 2) const;

    // ----- Graphviz -----

    // Generamos el código DOT de la cuadrícula completa: raíz, cabeceras de filas y columnas,
    // celdas coloreadas y también las celdas vacías (estas solo existen en el DOT, no en memoria).
    // Las flechas muestran los punteros reales de la estructura.
    // Si el lienzo es grande (más de CELDAS_MAXIMAS_DIBUJO_DETALLADO celdas) generamos la vista
    // compacta: solo los nodos que existen en memoria, sin las celdas vacías ni tooltips, y con las
    // posiciones en puntos para dibujarla con "neato -n" (sin calcular acomodo). Ver
    // requiereDibujoCompacto().
    std::string generarDot(const std::string &titulo = "Lienzo") const;

    // Hasta 64 x 64 celdas dibujamos la cuadrícula completa; con más, Graphviz tarda minutos (o se
    // cae) y el SVG pesa decenas de MB, así que usamos la vista compacta.
    static constexpr long long CELDAS_MAXIMAS_DIBUJO_DETALLADO = 64LL * 64LL;
    bool requiereDibujoCompacto() const;

    // Validamos y normalizamos un color: aceptamos "#RRGGBB" o "#RGB" y devolvemos "#RRGGBB" en
    // mayúsculas. Lanzamos std::invalid_argument si el formato no es válido.
    static std::string normalizarColor(const std::string &color);

private:
    NodoCabecera *filas = nullptr;
    NodoCabecera *columnas = nullptr;
    int totalPixeles = 0;
    int altoMinimo = 0;
    int anchoMinimo = 0;

    // Buscamos la cabecera con ese índice en una lista ordenada (nullptr si no existe).
    static NodoCabecera *buscarCabecera(NodoCabecera *lista, int indice);
    // Buscamos la cabecera y, si no existe, la creamos en su posición ordenada.
    static NodoCabecera *obtenerOCrearCabecera(NodoCabecera *&lista, int indice);
    // Quitamos una cabecera (ya vacía) de su lista y liberamos su memoria.
    static void eliminarCabecera(NodoCabecera *&lista, NodoCabecera *cabecera);
    // Liberamos una lista de cabeceras completa (sin tocar las celdas).
    static void liberarCabeceras(NodoCabecera *&lista);

    // Carga masiva: con lienzos de cientos de miles de píxeles (archivos de ~30 MB) insertar uno por
    // uno recorre las listas cada vez y tarda decenas de segundos. Ordenamos los píxeles por
    // (fila, columna) y armamos la misma estructura enlazando siempre al final de cada lista.
    struct PixelPendiente;
    std::string generarDotCompacto(const std::string &titulo) const;
    void construirDesdePendientes(PixelPendiente *pendientes, int cantidad);

    NodoCelda *buscarNodo(int fila, int columna) const;
    void intercambiar(MatrizDispersa &otra) noexcept;
};

#endif // PIXEL_CANVAS_PRO_MATRIZ_DISPERSA_H

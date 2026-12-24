#ifndef PIXEL_CANVAS_PRO_CONTADOR_INSTANCIAS_H
#define PIXEL_CANVAS_PRO_CONTADOR_INSTANCIAS_H

#include <atomic>

// ---------------------------------------------------------------------------------------------
// Contador de instancias vivas (Fase 11: revisión de fugas de memoria).
//
// Cada nodo de nuestras estructuras hereda de ContadorInstancias<SuTipo>. El constructor suma uno
// y el destructor resta uno, así que en cualquier momento sabemos cuántos nodos de ese tipo siguen
// en memoria:
//
//   struct NodoCelda : ContadorInstancias<NodoCelda> { ... };
//   NodoCelda::instanciasVivas();   // celdas creadas con new que todavía no se liberaron
//
// Las pruebas toman una "foto" de los contadores antes y después de eliminar un usuario o una
// obra: si algún delete faltara, el contador no regresaría al valor esperado.
//
// La clase no tiene datos propios (el contador es estático), así que no agranda los nodos.
// Usamos std::atomic porque la API crea nodos desde los hilos de cpp-httplib.
// ---------------------------------------------------------------------------------------------
template <typename T>
class ContadorInstancias {
public:
    static int instanciasVivas() {
        return vivas.load();
    }

protected:
    ContadorInstancias() {
        ++vivas;
    }

    // Una copia también es una instancia nueva.
    ContadorInstancias(const ContadorInstancias &) {
        ++vivas;
    }

    // Asignar no crea ni destruye instancias: el contador no cambia.
    ContadorInstancias &operator=(const ContadorInstancias &) {
        return *this;
    }

    ~ContadorInstancias() {
        --vivas;
    }

private:
    inline static std::atomic<int> vivas{0};
};

#endif // PIXEL_CANVAS_PRO_CONTADOR_INSTANCIAS_H

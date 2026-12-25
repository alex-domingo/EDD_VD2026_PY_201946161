#ifndef PIXEL_CANVAS_PRO_PRUEBAS_H
#define PIXEL_CANVAS_PRO_PRUEBAS_H

#include <iostream>
#include <string>

// Contamos las verificaciones que pasan y las que fallan, e imprimimos cada una en consola.
// Es nuestro mini marco de pruebas: no necesitamos instalar ninguna biblioteca extra.
struct Contador {
    int correctas = 0;
    int fallidas = 0;

    void verificar(bool condicion, const std::string &descripcion) {
        if (condicion) {
            ++correctas;
            std::cout << "  [OK]    " << descripcion << "\n";
        } else {
            ++fallidas;
            std::cout << "  [FALLA] " << descripcion << "\n";
        }
    }
};

// Cada fase agrega aquí su función de pruebas y la llama desde main_pruebas.cpp.
void probarMatrizDispersa(Contador &contador);
void probarListaDeListas(Contador &contador);
void probarArbolBST(Contador &contador);
void probarArbolAVL(Contador &contador);
void probarSistemaPixelCanvas(Contador &contador);
void probarServidorApi(Contador &contador);
void probarClientesYSesiones(Contador &contador);
void probarTablaHash(Contador &contador);
void probarArbolB(Contador &contador);
void probarGrafoDirigido(Contador &contador);
void probarSituacionComercial(Contador &contador);
void probarMarketplace(Contador &contador);
void probarApiMarketplace(Contador &contador);
void probarIntegrales(Contador &contador);
void probarIntegralesFase2(Contador &contador);
// Revisamos al final que todas las fases liberaron sus nodos (Fase 11).
void probarSinNodosVivos(Contador &contador);

#endif // PIXEL_CANVAS_PRO_PRUEBAS_H

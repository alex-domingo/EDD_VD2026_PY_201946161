// Punto de entrada de las pruebas del backend: ejercitamos las estructuras, la lógica del sistema y,
// después, la API REST en un servidor de prueba con un puerto libre. Al final corremos las pruebas
// integrales con los datos de datos-prueba/ y revisamos que no quede memoria sin liberar.

#include <iostream>

#include "Pruebas.h"
#include "graphviz/GeneradorGraphviz.h"

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    // Mostramos UTF-8 en la consola de Windows para que se vean bien las tildes.
    SetConsoleOutputCP(CP_UTF8);
#endif

    std::cout << "PixelCanvas Pro: pruebas del backend\n";
    std::cout << "Los reportes se guardan en " << GeneradorGraphviz::directorioReportes() << "\n";

    Contador contador;
    probarMatrizDispersa(contador);
    probarListaDeListas(contador);
    probarArbolBST(contador);
    probarArbolAVL(contador);
    probarSistemaPixelCanvas(contador);
    probarServidorApi(contador);
    probarClientesYSesiones(contador);
    probarTablaHash(contador);
    probarArbolB(contador);
    probarGrafoDirigido(contador);
    probarSituacionComercial(contador);
    probarMarketplace(contador);
    probarApiMarketplace(contador);
    probarIntegrales(contador);
    probarIntegralesFase2(contador);
    probarSinNodosVivos(contador);

    std::cout << "\n===== Resultado: " << contador.correctas << " correctas, " << contador.fallidas
              << " fallidas =====\n";
    // Devolvemos 1 si algo falló, así CLion marca la ejecución con error.
    return contador.fallidas == 0 ? 0 : 1;
}

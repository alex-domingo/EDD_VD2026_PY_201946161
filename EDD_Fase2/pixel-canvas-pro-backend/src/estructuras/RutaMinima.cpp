#include "estructuras/RutaMinima.h"

#include <utility>

ParadaRuta::ParadaRuta(std::string departamento, long long metrosAcumulados)
    : departamento(std::move(departamento)), metrosAcumulados(metrosAcumulados) {
}

RutaMinima::RutaMinima(std::string origen, std::string destino)
    : nombreOrigen(std::move(origen)), nombreDestino(std::move(destino)) {
}

RutaMinima::~RutaMinima() {
    while (primeraParada != nullptr) {
        ParadaRuta *siguiente = primeraParada->siguiente;
        delete primeraParada;
        primeraParada = siguiente;
    }
}

RutaMinima::RutaMinima(const RutaMinima &otra)
    : RutaMinima(otra.nombreOrigen, otra.nombreDestino) {
    ParadaRuta **enlace = &primeraParada;
    for (const ParadaRuta *parada = otra.primeraParada; parada != nullptr; parada = parada->siguiente) {
        *enlace = new ParadaRuta(parada->departamento, parada->metrosAcumulados);
        enlace = &(*enlace)->siguiente;
    }
}

RutaMinima::RutaMinima(RutaMinima &&otra) noexcept
    : nombreOrigen(std::move(otra.nombreOrigen)), nombreDestino(std::move(otra.nombreDestino)),
      primeraParada(std::exchange(otra.primeraParada, nullptr)) {
}

RutaMinima &RutaMinima::operator=(RutaMinima otra) noexcept {
    // Intercambiamos todo: "otra" se lleva nuestras paradas anteriores y las libera al destruirse.
    std::swap(nombreOrigen, otra.nombreOrigen);
    std::swap(nombreDestino, otra.nombreDestino);
    std::swap(primeraParada, otra.primeraParada);
    return *this;
}

void RutaMinima::agregarAlInicio(const std::string &departamento, long long metrosAcumulados) {
    auto *nueva = new ParadaRuta(departamento, metrosAcumulados);
    nueva->siguiente = primeraParada;
    primeraParada = nueva;
}

bool RutaMinima::existe() const {
    return primeraParada != nullptr;
}

const std::string &RutaMinima::origen() const {
    return nombreOrigen;
}

const std::string &RutaMinima::destino() const {
    return nombreDestino;
}

long long RutaMinima::distanciaMetros() const {
    long long metros = 0;
    for (const ParadaRuta *parada = primeraParada; parada != nullptr; parada = parada->siguiente) {
        metros = parada->metrosAcumulados;
    }
    return metros;
}

int RutaMinima::cantidadParadas() const {
    int total = 0;
    for (const ParadaRuta *parada = primeraParada; parada != nullptr; parada = parada->siguiente) ++total;
    return total;
}

const ParadaRuta *RutaMinima::primera() const {
    return primeraParada;
}

std::string RutaMinima::texto() const {
    std::string resultado;
    for (const ParadaRuta *parada = primeraParada; parada != nullptr; parada = parada->siguiente) {
        if (!resultado.empty()) resultado += " → ";
        resultado += parada->departamento;
    }
    return resultado;
}

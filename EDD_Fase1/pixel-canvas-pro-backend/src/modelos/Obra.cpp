#include "modelos/Obra.h"

#include <cctype>
#include <stdexcept>
#include <utility>

// =============================================================================================
// Estados
// =============================================================================================

std::string estadoATexto(EstadoObra estado) {
    switch (estado) {
        case EstadoObra::Borrador: return "Borrador";
        case EstadoObra::EnRevision: return "En Revisión";
        case EstadoObra::Aceptado: return "Aceptado";
        case EstadoObra::Rechazado: return "Rechazado";
    }
    return "Desconocido";
}

std::string estadoAClave(EstadoObra estado) {
    switch (estado) {
        case EstadoObra::Borrador: return "BORRADOR";
        case EstadoObra::EnRevision: return "EN_REVISION";
        case EstadoObra::Aceptado: return "ACEPTADO";
        case EstadoObra::Rechazado: return "RECHAZADO";
    }
    return "DESCONOCIDO";
}

EstadoObra estadoDesdeClave(const std::string &clave) {
    // Pasamos la clave a mayúsculas para aceptar también "en_revision" o "Aceptado".
    std::string mayusculas;
    for (char c : clave) {
        mayusculas += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    if (mayusculas == "BORRADOR") return EstadoObra::Borrador;
    if (mayusculas == "EN_REVISION") return EstadoObra::EnRevision;
    if (mayusculas == "ACEPTADO") return EstadoObra::Aceptado;
    if (mayusculas == "RECHAZADO") return EstadoObra::Rechazado;
    throw std::invalid_argument("El estado \"" + clave +
                                "\" no existe (usamos BORRADOR, EN_REVISION, ACEPTADO o RECHAZADO)");
}

bool transicionValida(EstadoObra actual, EstadoObra nuevo) {
    // Solo hay dos pasos posibles: enviar un borrador a revisión y evaluar una obra en revisión.
    if (actual == EstadoObra::Borrador) {
        return nuevo == EstadoObra::EnRevision;
    }
    if (actual == EstadoObra::EnRevision) {
        return nuevo == EstadoObra::Aceptado || nuevo == EstadoObra::Rechazado;
    }
    // Una obra aceptada o rechazada no se vuelve a evaluar.
    return false;
}

// =============================================================================================
// Obra
// =============================================================================================

Obra::Obra(int id, std::string nombre, int idArtista)
    : id(id), nombre(std::move(nombre)), idArtista(idArtista), lienzo(new MatrizDispersa()) {
}

Obra::~Obra() {
    // Al liberar el lienzo, la matriz libera a su vez todas sus celdas y cabeceras.
    delete lienzo;
    lienzo = nullptr;
}

std::string Obra::codigo() const {
    return formatearCodigo(id);
}

std::string Obra::formatearCodigo(int id) {
    // Rellenamos con ceros a la izquierda hasta tener al menos tres dígitos.
    std::string numero = std::to_string(id);
    while (numero.size() < 3) {
        numero = "0" + numero;
    }
    return "ART-" + numero;
}

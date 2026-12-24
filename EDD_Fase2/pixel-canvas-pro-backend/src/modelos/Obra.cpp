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
// Situación comercial
// =============================================================================================

std::string situacionATexto(SituacionComercial situacion) {
    switch (situacion) {
        case SituacionComercial::SinPublicar: return "Sin publicar";
        case SituacionComercial::EnVenta: return "En venta";
        case SituacionComercial::Vendida: return "Vendida";
        case SituacionComercial::Retirada: return "Retirada";
    }
    return "Desconocida";
}

std::string situacionAClave(SituacionComercial situacion) {
    switch (situacion) {
        case SituacionComercial::SinPublicar: return "SIN_PUBLICAR";
        case SituacionComercial::EnVenta: return "EN_VENTA";
        case SituacionComercial::Vendida: return "VENDIDA";
        case SituacionComercial::Retirada: return "RETIRADA";
    }
    return "DESCONOCIDA";
}

bool cambioComercialValido(SituacionComercial actual, SituacionComercial nueva) {
    if (actual == SituacionComercial::SinPublicar) {
        return nueva == SituacionComercial::EnVenta;
    }
    if (actual == SituacionComercial::EnVenta) {
        return nueva == SituacionComercial::Vendida || nueva == SituacionComercial::Retirada;
    }
    // Una obra vendida o retirada ya no vuelve al Marketplace.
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

void Obra::cambiarSituacion(SituacionComercial nueva) {
    if (!cambioComercialValido(situacion, nueva)) {
        throw std::logic_error("La obra " + codigo() + " no puede pasar de \"" + situacionATexto(situacion) +
                               "\" a \"" + situacionATexto(nueva) + "\"");
    }
    situacion = nueva;
}

void Obra::publicar(long long precioCentavos, const std::string &departamentoOrigen) {
    if (precioCentavos <= 0) {
        throw std::invalid_argument("El precio debe ser mayor que cero");
    }
    if (departamentoOrigen.find_first_not_of(" \t\r\n") == std::string::npos) {
        throw std::invalid_argument("Falta el departamento de origen de la obra");
    }
    if (estado != EstadoObra::Aceptado) {
        throw std::logic_error("Solo se publican obras aceptadas; " + codigo() + " está en " + estadoATexto(estado));
    }
    // Cambiamos la situación primero: si no está permitido, el precio y el departamento no cambian.
    cambiarSituacion(SituacionComercial::EnVenta);
    this->precioCentavos = precioCentavos;
    this->departamentoOrigen = departamentoOrigen;
}

void Obra::marcarVendida() {
    cambiarSituacion(SituacionComercial::Vendida);
}

void Obra::marcarRetirada() {
    cambiarSituacion(SituacionComercial::Retirada);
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

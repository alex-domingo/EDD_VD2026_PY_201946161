#include "modelos/ObraJson.h"

#include "modelos/Publicacion.h"

nlohmann::ordered_json resumenObraJson(const Obra &obra, const std::string &nombreArtista) {
    nlohmann::ordered_json resumen = {
        {"id", obra.id},
        {"codigo", obra.codigo()},
        {"nombre", obra.nombre},
        {"estado", estadoAClave(obra.estado)},
        {"estadoTexto", estadoATexto(obra.estado)},
        {"idArtista", obra.idArtista},
        {"nombreArtista", nombreArtista},
        {"pixeles", obra.lienzo->cantidadPixeles()},
        {"alto", obra.lienzo->alto()},
        {"ancho", obra.lienzo->ancho()},
        {"situacion", situacionAClave(obra.situacion)},
        {"situacionTexto", situacionATexto(obra.situacion)},
        {"precioCentavos", nullptr},
        {"precioTexto", nullptr},
        {"departamentoOrigen", nullptr},
    };
    if (obra.situacion != SituacionComercial::SinPublicar) {
        resumen["precioCentavos"] = obra.precioCentavos;
        resumen["precioTexto"] = formatearQuetzales(obra.precioCentavos);
        resumen["departamentoOrigen"] = obra.departamentoOrigen;
    }
    return resumen;
}

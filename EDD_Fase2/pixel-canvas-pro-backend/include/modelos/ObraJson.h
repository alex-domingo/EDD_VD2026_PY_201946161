#ifndef PIXEL_CANVAS_PRO_OBRA_JSON_H
#define PIXEL_CANVAS_PRO_OBRA_JSON_H

#include <string>

#include <json.hpp>

#include "modelos/Obra.h"

// Resumen de una obra para la API, sin los píxeles. Lo comparten la galería, el panel del
// administrador y el catálogo del Marketplace, para que el frontend reciba siempre la misma forma.
// El precio y el departamento van en null si la obra no se ha publicado.
nlohmann::ordered_json resumenObraJson(const Obra &obra, const std::string &nombreArtista);

#endif // PIXEL_CANVAS_PRO_OBRA_JSON_H

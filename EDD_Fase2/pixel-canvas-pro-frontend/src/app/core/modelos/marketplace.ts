import { EventoBitacora, NodoBitacora } from './evaluacion';

// Filtro del catálogo en quetzales, como se escribió en el formulario; vacío = sin límite.
export interface RangoPrecios {
  minimo: string;
  maximo: string;
}

// Respuesta de DELETE /api/marketplace/{id}.
export interface ResultadoRetiro {
  mensaje: string;
  id: number;
  bitacora: NodoBitacora & { ultimoEvento: EventoBitacora };
}

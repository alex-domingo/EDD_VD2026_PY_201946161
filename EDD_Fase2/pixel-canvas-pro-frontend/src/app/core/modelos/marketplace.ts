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

// Una parada de la ruta de envío, con la distancia recorrida desde el origen.
export interface ParadaRuta {
  departamento: string;
  metrosAcumulados: number;
  distanciaTexto: string;
}

// La ruta más corta que calcula Dijkstra: GET /api/marketplace/{id}/envio.
export interface RutaEnvio {
  origen: string;
  destino: string;
  distanciaMetros: number;
  distanciaTexto: string;
  // Las paradas en una línea: "Guatemala → Petén".
  texto: string;
  // Una sola parada si el origen y el destino son el mismo departamento.
  paradas: ParadaRuta[];
}

// Respuesta de POST /api/marketplace/{id}/comprar y cada elemento de GET /api/compras.
export interface Compra {
  id: number;
  idObra: number;
  codigoObra: string;
  nombreObra: string;
  nombreArtista: string;
  nombreComprador: string;
  precioCentavos: number;
  precioTexto: string;
  ruta: RutaEnvio;
}

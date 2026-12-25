import { Lienzo } from './lienzo';

// Ciclo de vida: BORRADOR -> EN_REVISION -> ACEPTADO o RECHAZADO. Una obra no se vuelve a evaluar.
export type EstadoObra = 'BORRADOR' | 'EN_REVISION' | 'ACEPTADO' | 'RECHAZADO';

// Situación comercial, aparte del estado de revisión: una obra vendida sigue estando ACEPTADA.
export type SituacionComercial = 'SIN_PUBLICAR' | 'EN_VENTA' | 'VENDIDA' | 'RETIRADA';

// Resumen de una obra, como sale en la galería y en las listas del administrador.
export interface ResumenObra {
  id: number;
  // El id formateado: ART-001.
  codigo: string;
  nombre: string;
  estado: EstadoObra;
  estadoTexto: string;
  idArtista: number;
  nombreArtista: string;
  pixeles: number;
  alto: number;
  ancho: number;
  situacion: SituacionComercial;
  situacionTexto: string;
  // null mientras la obra no se publique.
  precioCentavos: number | null;
  // El precio con formato, listo para mostrar: Q125.50.
  precioTexto: string | null;
  departamentoOrigen: string | null;
}

// Detalle de GET /api/obras/{id}: el resumen más el lienzo en capas.
export interface Obra extends ResumenObra {
  editable: boolean;
  lienzo: Lienzo;
}

// POST /api/artistas/{id}/obras: nombre y lienzo JSON opcional; sin lienzo, una obra en blanco.
export interface DatosNuevaObra {
  nombre: string;
  lienzo?: Lienzo | string;
  filas?: number;
  columnas?: number;
}

// POST /api/obras/{id}/publicar. Mandamos el precio en quetzales como texto para no perder decimales.
export interface DatosPublicacion {
  precio: string;
  departamento: string;
}

export interface ResultadoEliminarObra {
  mensaje: string;
  id: number;
}

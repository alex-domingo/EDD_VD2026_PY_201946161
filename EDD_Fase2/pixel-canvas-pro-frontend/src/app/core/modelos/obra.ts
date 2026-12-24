import { Lienzo } from './lienzo';

// Ciclo de vida: BORRADOR -> EN_REVISION -> ACEPTADO o RECHAZADO. Una obra no se vuelve a evaluar.
export type EstadoObra = 'BORRADOR' | 'EN_REVISION' | 'ACEPTADO' | 'RECHAZADO';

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

export interface ResultadoEliminarObra {
  mensaje: string;
  id: number;
}

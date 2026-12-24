import { EstadoObra, Obra } from './obra';

// Solo se evalúa a uno de los dos estados finales.
export type Decision = Extract<EstadoObra, 'ACEPTADO' | 'RECHAZADO'>;

// Nodo de la bitácora AVL: una copia de la obra evaluada con su altura y su factor de equilibrio.
export interface NodoBitacora {
  id: number;
  codigo: string;
  nombre: string;
  estado: EstadoObra;
  estadoTexto: string;
  idArtista: number;
  ordenEvaluacion: number;
  altura: number;
  // FE = altura(der) - altura(izq).
  factorEquilibrio: number;
}

// Lo último que le pasó a una obra de la bitácora: su evaluación, su venta o su retiro.
export interface EventoBitacora {
  tipo: string;
  texto: string;
}

// Respuesta de POST /api/obras/{id}/evaluar.
export interface ResultadoEvaluacion {
  obra: Obra;
  bitacora: NodoBitacora;
}

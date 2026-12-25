import { NodoBitacora } from './evaluacion';
import { Usuario } from './usuario';

// Reportes Graphviz que genera el backend.
export type TipoReporte = 'bst' | 'avl' | 'lista' | 'arbol-b' | 'tabla-hash' | 'red-vial';

// Un reporte de estructura global, el lienzo de una obra o la red vial con la ruta de una compra.
export type SolicitudReporte =
  | { tipo: TipoReporte }
  | { tipo: 'matriz'; idObra: number }
  | { tipo: 'compra'; idCompra: number };

// Con ?formato=json la API devuelve además dónde quedaron el .dot y el .svg.
export interface ReporteJson {
  rutaDot: string;
  rutaSvg: string;
  svg: string;
}

export type EstructuraRecorrido = 'bst' | 'avl';
export type TipoRecorrido = 'pre' | 'in' | 'post';

export type FilaRecorridoBst = Usuario & { posicion: number };
export type FilaRecorridoAvl = NodoBitacora & { posicion: number };

export interface Recorrido<T> {
  estructura: EstructuraRecorrido;
  recorrido: string;
  elementos: T[];
}

// GET /api/salud.
export interface EstadoSalud {
  estado: string;
  servicio: string;
  version: string;
  graphviz: boolean;
  usuarios: number;
  sesionesAbiertas: number;
}

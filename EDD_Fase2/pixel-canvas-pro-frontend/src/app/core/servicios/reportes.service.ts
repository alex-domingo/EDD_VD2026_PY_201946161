import { HttpClient } from '@angular/common/http';
import { Injectable, inject } from '@angular/core';
import { Observable } from 'rxjs';

import { URL_API } from '../configuracion';
import {
  EstadoSalud,
  EstructuraRecorrido,
  FilaRecorridoAvl,
  FilaRecorridoBst,
  Recorrido,
  ReporteJson,
  SolicitudReporte,
  TipoRecorrido,
} from '../modelos';

// Reportes Graphviz (SVG), recorridos de los árboles y salud del backend.
@Injectable({ providedIn: 'root' })
export class ReportesService {
  private readonly http = inject(HttpClient);

  // El backend responde el SVG directo como texto; el visor lo inserta en la página.
  svg(solicitud: SolicitudReporte): Observable<string> {
    return this.http.get(rutaReporte(solicitud), { responseType: 'text' });
  }

  // Con ?formato=json obtenemos también las rutas del .dot y del .svg en reportes/.
  reporteJson(solicitud: SolicitudReporte): Observable<ReporteJson> {
    return this.http.get<ReporteJson>(rutaReporte(solicitud), { params: { formato: 'json' } });
  }

  recorrido(estructura: 'bst', tipo: TipoRecorrido): Observable<Recorrido<FilaRecorridoBst>>;
  recorrido(estructura: 'avl', tipo: TipoRecorrido): Observable<Recorrido<FilaRecorridoAvl>>;
  recorrido(
    estructura: EstructuraRecorrido,
    tipo: TipoRecorrido,
  ): Observable<Recorrido<FilaRecorridoBst | FilaRecorridoAvl>> {
    return this.http.get<Recorrido<FilaRecorridoBst | FilaRecorridoAvl>>(
      `${URL_API}/recorridos/${estructura}/${tipo}`,
    );
  }

  salud(): Observable<EstadoSalud> {
    return this.http.get<EstadoSalud>(`${URL_API}/salud`);
  }
}

export function rutaReporte(solicitud: SolicitudReporte): string {
  const base = `${URL_API}/reportes/${solicitud.tipo}`;
  switch (solicitud.tipo) {
    case 'matriz': return `${base}/${solicitud.idObra}`;
    case 'compra': return `${base}/${solicitud.idCompra}`;
    default: return base;
  }
}

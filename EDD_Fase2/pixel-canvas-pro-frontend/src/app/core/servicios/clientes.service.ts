import { HttpClient } from '@angular/common/http';
import { Injectable, inject } from '@angular/core';
import { Observable, map } from 'rxjs';

import { URL_API } from '../configuracion';
import {
  Cliente,
  ClienteEnTabla,
  MetricasTablaHash,
  ResultadoBloqueo,
  ResultadoCargaClientes,
} from '../modelos';

// Gestión de los clientes de la Tabla Hash. Todas las rutas son del administrador.
@Injectable({ providedIn: 'root' })
export class ClientesService {
  private readonly http = inject(HttpClient);
  private readonly base = `${URL_API}/clientes`;

  // Los clientes por casilla, en el mismo orden que el reporte de la Tabla Hash.
  listar(): Observable<ClienteEnTabla[]> {
    return this.http.get<ClienteEnTabla[]>(this.base);
  }

  metricas(): Observable<MetricasTablaHash> {
    return this.http.get<MetricasTablaHash>(`${this.base}/metricas`);
  }

  // Mandamos el contenido del archivo tal cual; el backend valida cada registro y explica los rechazos.
  cargaMasiva(contenidoJson: string): Observable<ResultadoCargaClientes> {
    return this.http.post<ResultadoCargaClientes>(`${this.base}/carga-masiva`, contenidoJson, {
      headers: { 'Content-Type': 'application/json' },
    });
  }

  // También cierra las sesiones que el cliente tenga abiertas.
  bloquear(dpi: string): Observable<ResultadoBloqueo> {
    return this.http.post<ResultadoBloqueo>(`${this.base}/${dpi}/bloquear`, {});
  }

  desbloquear(dpi: string): Observable<Cliente> {
    return this.http
      .post<{ cliente: Cliente }>(`${this.base}/${dpi}/desbloquear`, {})
      .pipe(map((respuesta) => respuesta.cliente));
  }
}

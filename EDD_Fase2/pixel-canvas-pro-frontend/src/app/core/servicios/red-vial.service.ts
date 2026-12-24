import { HttpClient } from '@angular/common/http';
import { Injectable, inject } from '@angular/core';
import { Observable } from 'rxjs';

import { URL_API } from '../configuracion';
import { DatosRuta, ResultadoCargaRutas, ResultadoRuta } from '../modelos';

// Red vial del Grafo Dirigido. Registrar rutas es del administrador; los departamentos los puede
// consultar cualquier cuenta con sesión.
@Injectable({ providedIn: 'root' })
export class RedVialService {
  private readonly http = inject(HttpClient);

  // Nombres en el orden en que entraron a la red.
  departamentos(): Observable<string[]> {
    return this.http.get<string[]>(`${URL_API}/departamentos`);
  }

  registrar(datos: DatosRuta): Observable<ResultadoRuta> {
    return this.http.post<ResultadoRuta>(`${URL_API}/rutas`, datos);
  }

  // Mandamos los bytes del .txt sin convertirlos a texto: el backend reconoce si se guardó en UTF-8
  // o en ANSI, y así no dañamos las tildes.
  cargaMasiva(contenido: ArrayBuffer): Observable<ResultadoCargaRutas> {
    return this.http.post<ResultadoCargaRutas>(`${URL_API}/rutas/carga-masiva`, contenido, {
      headers: { 'Content-Type': 'text/plain' },
    });
  }
}

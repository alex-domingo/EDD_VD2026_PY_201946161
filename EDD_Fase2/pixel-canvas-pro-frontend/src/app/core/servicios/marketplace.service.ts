import { HttpClient } from '@angular/common/http';
import { Injectable, inject } from '@angular/core';
import { Observable } from 'rxjs';

import { URL_API } from '../configuracion';
import { Obra, RangoPrecios, ResultadoRetiro, ResumenObra } from '../modelos';

// Catálogo comercial del Árbol B.
@Injectable({ providedIn: 'root' })
export class MarketplaceService {
  private readonly http = inject(HttpClient);
  private readonly base = `${URL_API}/marketplace`;

  // Obras en venta de menor a mayor precio. El rango incluye los extremos y lo resuelve el Árbol B.
  catalogo(rango: RangoPrecios = { minimo: '', maximo: '' }): Observable<ResumenObra[]> {
    return this.http.get<ResumenObra[]>(this.base, { params: { ...rango } });
  }

  // Detalle con el lienzo.
  obtener(id: number): Observable<Obra> {
    return this.http.get<Obra>(`${this.base}/${id}`);
  }

  // El administrador quita la publicación; la obra no se puede volver a publicar.
  retirar(id: number): Observable<ResultadoRetiro> {
    return this.http.delete<ResultadoRetiro>(`${this.base}/${id}`);
  }
}

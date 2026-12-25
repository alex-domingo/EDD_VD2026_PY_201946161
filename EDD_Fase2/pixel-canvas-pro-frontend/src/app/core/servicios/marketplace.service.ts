import { HttpClient } from '@angular/common/http';
import { Injectable, inject } from '@angular/core';
import { Observable } from 'rxjs';

import { URL_API } from '../configuracion';
import { Compra, Obra, RangoPrecios, ResultadoRetiro, ResumenObra, RutaEnvio } from '../modelos';

// Catálogo comercial del Árbol B y compras de los clientes.
@Injectable({ providedIn: 'root' })
export class MarketplaceService {
  private readonly http = inject(HttpClient);
  private readonly base = `${URL_API}/marketplace`;

  // Obras en venta de menor a mayor precio. El rango incluye los extremos y lo resuelve el Árbol B.
  catalogo(rango: RangoPrecios = { minimo: '', maximo: '' }): Observable<ResumenObra[]> {
    return this.http.get<ResumenObra[]>(this.base, { params: { ...rango } });
  }

  // Detalle con el lienzo. Un cliente ve las obras en venta y las que ya compró.
  obtener(id: number): Observable<Obra> {
    return this.http.get<Obra>(`${this.base}/${id}`);
  }

  // El administrador quita la publicación; la obra no se puede volver a publicar.
  retirar(id: number): Observable<ResultadoRetiro> {
    return this.http.delete<ResultadoRetiro>(`${this.base}/${id}`);
  }

  // ---- Cliente ----

  // Ruta más corta hasta el destino, sin comprar. Si no hay forma de llegar, el error es FUERA_DE_COBERTURA.
  cotizarEnvio(id: number, destino: string): Observable<RutaEnvio> {
    return this.http.get<RutaEnvio>(`${this.base}/${id}/envio`, { params: { destino } });
  }

  comprar(id: number, destino: string): Observable<Compra> {
    return this.http.post<Compra>(`${this.base}/${id}/comprar`, { destino });
  }

  // De la más antigua a la más reciente.
  compras(): Observable<Compra[]> {
    return this.http.get<Compra[]>(`${URL_API}/compras`);
  }
}

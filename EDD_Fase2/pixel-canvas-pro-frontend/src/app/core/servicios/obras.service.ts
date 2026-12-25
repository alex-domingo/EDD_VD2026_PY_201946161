import { HttpClient } from '@angular/common/http';
import { Injectable, inject } from '@angular/core';
import { Observable, map } from 'rxjs';

import { URL_API } from '../configuracion';
import {
  DatosNuevaObra,
  DatosPublicacion,
  Decision,
  EstadoObra,
  Lienzo,
  Obra,
  ResultadoEliminarObra,
  ResultadoEvaluacion,
  ResultadoPixel,
  ResumenObra,
} from '../modelos';

// Archivo descargado de /exportar: el contenido y el nombre que propone el backend (ART-001.json).
export interface ArchivoExportado {
  nombre: string;
  contenido: Blob;
}

// Galería, lienzo y evaluación de obras (Lista de Listas + Matriz Dispersa en el backend).
@Injectable({ providedIn: 'root' })
export class ObrasService {
  private readonly http = inject(HttpClient);
  private readonly base = `${URL_API}/obras`;

  // ---- Artista ----

  galeria(idArtista: number): Observable<ResumenObra[]> {
    return this.http.get<ResumenObra[]>(`${URL_API}/artistas/${idArtista}/obras`);
  }

  crear(idArtista: number, datos: DatosNuevaObra): Observable<Obra> {
    return this.http.post<Obra>(`${URL_API}/artistas/${idArtista}/obras`, datos);
  }

  obtener(id: number): Observable<Obra> {
    return this.http.get<Obra>(`${this.base}/${id}`);
  }

  // Botón Guardar del editor: reemplazamos el lienzo completo.
  guardarLienzo(id: number, lienzo: Lienzo): Observable<Obra> {
    return this.http.put<Obra>(`${this.base}/${id}/pixeles`, { lienzo });
  }

  pintarPixel(id: number, fila: number, columna: number, color: string): Observable<ResultadoPixel> {
    return this.http.post<ResultadoPixel>(`${this.base}/${id}/pixel`, { fila, columna, color });
  }

  borrarPixel(id: number, fila: number, columna: number): Observable<ResultadoPixel> {
    return this.http.delete<ResultadoPixel>(`${this.base}/${id}/pixel`, { params: { fila, columna } });
  }

  enviarARevision(id: number): Observable<Obra> {
    return this.http.post<Obra>(`${this.base}/${id}/enviar`, {});
  }

  // Ponemos en venta una obra aceptada. Solo se puede una vez por obra.
  publicar(id: number, datos: DatosPublicacion): Observable<Obra> {
    return this.http.post<Obra>(`${this.base}/${id}/publicar`, datos);
  }

  eliminar(id: number): Observable<ResultadoEliminarObra> {
    return this.http.delete<ResultadoEliminarObra>(`${this.base}/${id}`);
  }

  // Pedimos el archivo como Blob y leemos el nombre de Content-Disposition (el backend lo expone por CORS).
  exportar(id: number): Observable<ArchivoExportado> {
    return this.http
      .get(`${this.base}/${id}/exportar`, { observe: 'response', responseType: 'blob' })
      .pipe(
        map((respuesta) => ({
          nombre: nombreDeArchivo(respuesta.headers.get('Content-Disposition')) ?? `obra-${id}.json`,
          contenido: respuesta.body ?? new Blob([], { type: 'application/json' }),
        })),
      );
  }

  // ---- Administrador ----

  // Sin estado devuelve todas las obras de todas las carteras.
  listar(estado?: EstadoObra): Observable<ResumenObra[]> {
    const opciones = estado ? { params: { estado } } : {};
    return this.http.get<ResumenObra[]>(this.base, opciones);
  }

  evaluar(id: number, decision: Decision): Observable<ResultadoEvaluacion> {
    return this.http.post<ResultadoEvaluacion>(`${this.base}/${id}/evaluar`, { decision });
  }
}

// Sacamos el nombre de 'attachment; filename="ART-001.json"'.
export function nombreDeArchivo(cabecera: string | null): string | null {
  if (!cabecera) return null;
  const coincidencia = /filename="?([^";]+)"?/i.exec(cabecera);
  return coincidencia ? coincidencia[1] : null;
}

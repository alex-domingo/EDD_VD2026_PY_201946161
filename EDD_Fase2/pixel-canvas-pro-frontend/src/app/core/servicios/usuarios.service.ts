import { HttpClient } from '@angular/common/http';
import { Injectable, inject } from '@angular/core';
import { Observable, map } from 'rxjs';

import { URL_API } from '../configuracion';
import {
  DatosCuenta,
  DatosRegistro,
  ResultadoCargaMasiva,
  ResultadoEliminarUsuario,
  Usuario,
} from '../modelos';

// Gestión de usuarios del BST. Casi todo es del administrador; actualizarCuenta es del propio usuario.
@Injectable({ providedIn: 'root' })
export class UsuariosService {
  private readonly http = inject(HttpClient);
  private readonly base = `${URL_API}/usuarios`;

  // Todos los usuarios en inorden, cada uno con su semáforo.
  listar(): Observable<Usuario[]> {
    return this.http.get<Usuario[]>(this.base);
  }

  obtener(id: number): Observable<Usuario> {
    return this.http.get<Usuario>(`${this.base}/${id}`);
  }

  buscarPorId(id: number): Observable<Usuario> {
    return this.http.get<Usuario>(`${this.base}/buscar`, { params: { id } });
  }

  // El backend compara el correo sin importar mayúsculas.
  buscarPorCorreo(correo: string): Observable<Usuario> {
    return this.http.get<Usuario>(`${this.base}/buscar`, { params: { correo } });
  }

  registrar(datos: DatosRegistro): Observable<Usuario> {
    return this.http.post<Usuario>(this.base, datos);
  }

  // Mandamos el contenido del archivo tal cual; el backend valida cada registro y explica los rechazos.
  cargaMasiva(contenidoJson: string): Observable<ResultadoCargaMasiva> {
    return this.http.post<ResultadoCargaMasiva>(`${this.base}/carga-masiva`, contenidoJson, {
      headers: { 'Content-Type': 'application/json' },
    });
  }

  eliminar(id: number): Observable<ResultadoEliminarUsuario> {
    return this.http.delete<ResultadoEliminarUsuario>(`${this.base}/${id}`);
  }

  actualizarCuenta(datos: DatosCuenta): Observable<Usuario> {
    return this.http
      .put<{ usuario: Usuario }>(`${URL_API}/cuenta`, datos)
      .pipe(map((respuesta) => respuesta.usuario));
  }
}

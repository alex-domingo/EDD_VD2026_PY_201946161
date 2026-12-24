import { HttpClient } from '@angular/common/http';
import { Injectable, computed, inject, signal } from '@angular/core';
import { Router } from '@angular/router';
import { Observable, catchError, firstValueFrom, map, of, tap } from 'rxjs';

import { CLAVE_SESION, URL_API } from '../configuracion';
import { Credenciales, DatosRegistro, ErrorApi, RespuestaSesion, Usuario } from '../modelos';

interface SesionGuardada {
  token: string;
  usuario: Usuario;
}

// Guardamos quién tiene la sesión y con qué rol. Las pantallas leen las señales; el interceptor
// lee el token y los guards deciden por rol. La sesión vive en localStorage para soportar recargas.
@Injectable({ providedIn: 'root' })
export class AuthService {
  private readonly http = inject(HttpClient);
  private readonly router = inject(Router);

  private readonly tokenActual = signal<string | null>(null);
  private readonly usuarioActual = signal<Usuario | null>(null);

  readonly token = this.tokenActual.asReadonly();
  readonly usuario = this.usuarioActual.asReadonly();
  readonly autenticado = computed(() => this.tokenActual() !== null && this.usuarioActual() !== null);
  readonly esAdmin = computed(() => this.usuarioActual()?.rol === 'ADMIN');
  readonly esArtista = computed(() => this.usuarioActual()?.rol === 'ARTISTA');

  // A dónde mandamos al usuario después del login según su rol.
  readonly rutaInicio = computed(() => {
    const usuario = this.usuarioActual();
    if (usuario === null) return '/login';
    return usuario.rol === 'ADMIN' ? '/admin' : '/artista';
  });

  constructor() {
    this.leerSesionGuardada();
  }

  iniciarSesion(credenciales: Credenciales): Observable<Usuario> {
    return this.http
      .post<RespuestaSesion>(`${URL_API}/auth/login`, credenciales)
      .pipe(map((respuesta) => this.abrirSesion(respuesta)));
  }

  // Registro autónomo de artistas: la API ya devuelve el token, así que entramos directo.
  registrarse(datos: DatosRegistro): Observable<Usuario> {
    return this.http
      .post<RespuestaSesion>(`${URL_API}/auth/registro`, datos)
      .pipe(map((respuesta) => this.abrirSesion(respuesta)));
  }

  // Cerramos la sesión en el backend, pero limpiamos la local aunque el backend no responda.
  cerrarSesion(): void {
    if (this.tokenActual() !== null) {
      this.http
        .post(`${URL_API}/auth/logout`, {})
        .pipe(catchError(() => of(null)))
        .subscribe();
    }
    this.limpiarSesion();
    void this.router.navigateByUrl('/login');
  }

  // Al arrancar la app preguntamos al backend si el token guardado sigue vivo (el backend guarda
  // las sesiones en memoria, así que se pierden al reiniciarlo). Lo llama provideAppInitializer.
  restaurarSesion(): Promise<void> {
    if (this.tokenActual() === null) return Promise.resolve();
    const verificacion = this.http.get<{ usuario: Usuario }>(`${URL_API}/auth/sesion`).pipe(
      tap(({ usuario }) => this.actualizarUsuario(usuario)),
      map(() => undefined),
      catchError((error: unknown) => {
        // Si el backend está apagado conservamos la sesión guardada; si rechazó el token, la borramos.
        const sinConexion = error instanceof ErrorApi && error.tipo === 'SIN_CONEXION';
        if (!sinConexion) this.limpiarSesion();
        return of(undefined);
      }),
    );
    return firstValueFrom(verificacion);
  }

  // Volvemos a pedir el usuario al backend: el semáforo cambia cuando el administrador evalúa obras.
  refrescarUsuario(): Observable<Usuario> {
    return this.http.get<{ usuario: Usuario }>(`${URL_API}/auth/sesion`).pipe(
      map(({ usuario }) => usuario),
      tap((usuario) => this.actualizarUsuario(usuario)),
    );
  }

  // Refrescamos los datos del usuario (por ejemplo, el semáforo o el nombre tras editar la cuenta).
  actualizarUsuario(usuario: Usuario): void {
    this.usuarioActual.set(usuario);
    this.guardarSesion();
  }

  // El interceptor la llama cuando el backend responde 401 a una petición con token.
  sesionExpirada(): void {
    if (this.tokenActual() === null) return;
    this.limpiarSesion();
    void this.router.navigate(['/login'], { queryParams: { motivo: 'sesion' } });
  }

  private abrirSesion({ token, usuario }: RespuestaSesion): Usuario {
    this.tokenActual.set(token);
    this.usuarioActual.set(usuario);
    this.guardarSesion();
    return usuario;
  }

  private limpiarSesion(): void {
    this.tokenActual.set(null);
    this.usuarioActual.set(null);
    localStorage.removeItem(CLAVE_SESION);
  }

  private guardarSesion(): void {
    const token = this.tokenActual();
    const usuario = this.usuarioActual();
    if (token === null || usuario === null) return;
    const sesion: SesionGuardada = { token, usuario };
    localStorage.setItem(CLAVE_SESION, JSON.stringify(sesion));
  }

  private leerSesionGuardada(): void {
    const texto = localStorage.getItem(CLAVE_SESION);
    if (texto === null) return;
    try {
      const sesion = JSON.parse(texto) as Partial<SesionGuardada>;
      if (typeof sesion.token === 'string' && sesion.usuario) {
        this.tokenActual.set(sesion.token);
        this.usuarioActual.set(sesion.usuario);
        return;
      }
    } catch {
      // Si el texto está corrupto lo descartamos abajo.
    }
    localStorage.removeItem(CLAVE_SESION);
  }
}

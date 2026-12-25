import { HttpClient } from '@angular/common/http';
import { Injectable, computed, inject, signal } from '@angular/core';
import { Router } from '@angular/router';
import { Observable, catchError, firstValueFrom, map, of, tap } from 'rxjs';

import { CLAVE_SESION, URL_API } from '../configuracion';
import {
  Cliente,
  Credenciales,
  CredencialesCliente,
  CuentaSesion,
  DatosRegistro,
  ErrorApi,
  RespuestaSesion,
  Usuario,
} from '../modelos';

interface SesionGuardada {
  token: string;
  usuario: CuentaSesion;
}

const RUTAS_INICIO: Record<CuentaSesion['rol'], string> = {
  ADMIN: '/admin',
  ARTISTA: '/artista',
  CLIENTE: '/cliente',
};

// Guardamos quién tiene la sesión y con qué rol. Las pantallas leen las señales; el interceptor
// lee el token y los guards deciden por rol. La sesión vive en localStorage para soportar recargas.
@Injectable({ providedIn: 'root' })
export class AuthService {
  private readonly http = inject(HttpClient);
  private readonly router = inject(Router);

  private readonly tokenActual = signal<string | null>(null);
  private readonly cuentaActual = signal<CuentaSesion | null>(null);

  readonly token = this.tokenActual.asReadonly();
  // La cuenta con sesión, sea de un usuario o de un cliente.
  readonly cuenta = this.cuentaActual.asReadonly();
  // El administrador o el artista con sesión; null si entró un cliente.
  readonly usuario = computed<Usuario | null>(() => {
    const cuenta = this.cuentaActual();
    return cuenta === null || cuenta.rol === 'CLIENTE' ? null : cuenta;
  });
  // El cliente con sesión; null si entró otro rol.
  readonly cliente = computed<Cliente | null>(() => {
    const cuenta = this.cuentaActual();
    return cuenta?.rol === 'CLIENTE' ? cuenta : null;
  });
  readonly autenticado = computed(() => this.tokenActual() !== null && this.cuentaActual() !== null);
  readonly esAdmin = computed(() => this.cuentaActual()?.rol === 'ADMIN');
  readonly esArtista = computed(() => this.cuentaActual()?.rol === 'ARTISTA');

  // A dónde mandamos a cada cuenta después del login según su rol.
  readonly rutaInicio = computed(() => {
    const cuenta = this.cuentaActual();
    return cuenta === null ? '/login' : RUTAS_INICIO[cuenta.rol];
  });

  constructor() {
    this.leerSesionGuardada();
  }

  iniciarSesion(credenciales: Credenciales): Observable<Usuario> {
    return this.http
      .post<RespuestaSesion<Usuario>>(`${URL_API}/auth/login`, credenciales)
      .pipe(map((respuesta) => this.abrirSesion(respuesta)));
  }

  // Los clientes entran con su DPI, que el backend busca en la Tabla Hash.
  iniciarSesionCliente(credenciales: CredencialesCliente): Observable<Cliente> {
    return this.http
      .post<RespuestaSesion<Cliente>>(`${URL_API}/auth/login-cliente`, credenciales)
      .pipe(map((respuesta) => this.abrirSesion(respuesta)));
  }

  // Registro autónomo de artistas: la API ya devuelve el token, así que entramos directo.
  registrarse(datos: DatosRegistro): Observable<Usuario> {
    return this.http
      .post<RespuestaSesion<Usuario>>(`${URL_API}/auth/registro`, datos)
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
    const verificacion = this.http.get<{ usuario: CuentaSesion }>(`${URL_API}/auth/sesion`).pipe(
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
  actualizarUsuario(usuario: CuentaSesion): void {
    this.cuentaActual.set(usuario);
    this.guardarSesion();
  }

  // El interceptor la llama cuando el backend responde 401 a una petición con token.
  sesionExpirada(): void {
    if (this.tokenActual() === null) return;
    this.limpiarSesion();
    void this.router.navigate(['/login'], { queryParams: { motivo: 'sesion' } });
  }

  private abrirSesion<T extends CuentaSesion>({ token, usuario }: RespuestaSesion<T>): T {
    this.tokenActual.set(token);
    this.cuentaActual.set(usuario);
    this.guardarSesion();
    return usuario;
  }

  private limpiarSesion(): void {
    this.tokenActual.set(null);
    this.cuentaActual.set(null);
    localStorage.removeItem(CLAVE_SESION);
  }

  private guardarSesion(): void {
    const token = this.tokenActual();
    const usuario = this.cuentaActual();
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
        this.cuentaActual.set(sesion.usuario);
        return;
      }
    } catch {
      // Si el texto está corrupto lo descartamos abajo.
    }
    localStorage.removeItem(CLAVE_SESION);
  }
}

import { provideHttpClient, withInterceptors } from '@angular/common/http';
import { HttpTestingController, provideHttpClientTesting } from '@angular/common/http/testing';
import { TestBed } from '@angular/core/testing';
import { Router, provideRouter } from '@angular/router';

import { CLAVE_SESION } from '../configuracion';
import { erroresInterceptor } from '../interceptores/errores.interceptor';
import { tokenInterceptor } from '../interceptores/token.interceptor';
import { Usuario } from '../modelos';
import { ADMIN, ARTISTA, CLIENTE } from '../pruebas/usuarios-prueba';
import { AuthService } from './auth.service';

describe('AuthService', () => {
  let http: HttpTestingController;

  function crearServicio(): AuthService {
    TestBed.configureTestingModule({
      providers: [
        provideRouter([]),
        provideHttpClient(withInterceptors([tokenInterceptor, erroresInterceptor])),
        provideHttpClientTesting(),
      ],
    });
    http = TestBed.inject(HttpTestingController);
    return TestBed.inject(AuthService);
  }

  beforeEach(() => localStorage.clear());
  afterEach(() => http.verify());

  it('inicia sesión, guarda el token y calcula el rol', () => {
    const auth = crearServicio();
    let recibido: Usuario | undefined;
    auth.iniciarSesion({ correo: 'ana@pixel.com', contrasena: 'ana123' }).subscribe((u) => (recibido = u));

    const peticion = http.expectOne('/api/auth/login');
    expect(peticion.request.method).toBe('POST');
    expect(peticion.request.body).toEqual({ correo: 'ana@pixel.com', contrasena: 'ana123' });
    peticion.flush({ token: 'abc', usuario: ARTISTA });

    expect(recibido).toEqual(ARTISTA);
    expect(auth.token()).toBe('abc');
    expect(auth.autenticado()).toBe(true);
    expect(auth.esArtista()).toBe(true);
    expect(auth.esAdmin()).toBe(false);
    expect(auth.rutaInicio()).toBe('/artista');
    expect(JSON.parse(localStorage.getItem(CLAVE_SESION)!).token).toBe('abc');
  });

  it('inicia la sesión de un cliente con su DPI, aparte de los usuarios', () => {
    const auth = crearServicio();
    auth.iniciarSesionCliente({ dpi: CLIENTE.dpi, contrasena: 'ale123' }).subscribe();
    const peticion = http.expectOne('/api/auth/login-cliente');
    expect(peticion.request.body).toEqual({ dpi: CLIENTE.dpi, contrasena: 'ale123' });
    peticion.flush({ token: 'abc', usuario: CLIENTE });

    expect(auth.cliente()).toEqual(CLIENTE);
    expect(auth.usuario()).toBeNull();
    expect(auth.autenticado()).toBe(true);
    expect(auth.rutaInicio()).toBe('/cliente');
  });

  it('entrega el mensaje del backend cuando las credenciales son inválidas', () => {
    const auth = crearServicio();
    let mensaje = '';
    auth.iniciarSesion({ correo: 'x@x.com', contrasena: 'mal' }).subscribe({
      error: (error: Error) => (mensaje = error.message),
    });
    http
      .expectOne('/api/auth/login')
      .flush(
        { error: 'Correo o contraseña incorrectos', tipo: 'CREDENCIALES_INVALIDAS' },
        { status: 401, statusText: 'Unauthorized' },
      );
    return vi.waitFor(() => expect(mensaje).toBe('Correo o contraseña incorrectos')).then(() => {
      expect(auth.autenticado()).toBe(false);
    });
  });

  it('recupera la sesión guardada y la confirma con /api/auth/sesion', async () => {
    localStorage.setItem(CLAVE_SESION, JSON.stringify({ token: 'tok', usuario: ADMIN }));
    const auth = crearServicio();
    expect(auth.esAdmin()).toBe(true);

    const restaurada = auth.restaurarSesion();
    const peticion = http.expectOne('/api/auth/sesion');
    expect(peticion.request.headers.get('Authorization')).toBe('Bearer tok');
    peticion.flush({ usuario: { ...ADMIN, nombre: 'Admin actualizado' } });
    await restaurada;

    expect(auth.usuario()?.nombre).toBe('Admin actualizado');
    expect(auth.rutaInicio()).toBe('/admin');
  });

  it('descarta la sesión guardada si el backend ya no reconoce el token', async () => {
    localStorage.setItem(CLAVE_SESION, JSON.stringify({ token: 'viejo', usuario: ARTISTA }));
    const auth = crearServicio();

    const restaurada = auth.restaurarSesion();
    http
      .expectOne('/api/auth/sesion')
      .flush({ error: 'Sesión inválida', tipo: 'SESION_INVALIDA' }, { status: 401, statusText: 'Unauthorized' });
    await restaurada;

    expect(auth.autenticado()).toBe(false);
    expect(localStorage.getItem(CLAVE_SESION)).toBeNull();
  });

  it('conserva la sesión guardada si el backend está apagado', async () => {
    localStorage.setItem(CLAVE_SESION, JSON.stringify({ token: 'tok', usuario: ARTISTA }));
    const auth = crearServicio();

    const restaurada = auth.restaurarSesion();
    http.expectOne('/api/auth/sesion').error(new ProgressEvent('error'));
    await restaurada;

    expect(auth.autenticado()).toBe(true);
  });

  it('cierra la sesión: avisa al backend, limpia todo y va al login', () => {
    localStorage.setItem(CLAVE_SESION, JSON.stringify({ token: 'tok', usuario: ARTISTA }));
    const auth = crearServicio();
    const navegar = vi.spyOn(TestBed.inject(Router), 'navigateByUrl').mockResolvedValue(true);

    auth.cerrarSesion();

    const peticion = http.expectOne('/api/auth/logout');
    expect(peticion.request.headers.get('Authorization')).toBe('Bearer tok');
    peticion.flush({ mensaje: 'Sesión cerrada' });
    expect(auth.autenticado()).toBe(false);
    expect(localStorage.getItem(CLAVE_SESION)).toBeNull();
    expect(navegar).toHaveBeenCalledWith('/login');
  });
});

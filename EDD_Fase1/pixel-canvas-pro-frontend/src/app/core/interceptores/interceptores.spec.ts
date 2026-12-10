import { HttpClient, provideHttpClient, withInterceptors } from '@angular/common/http';
import { HttpTestingController, provideHttpClientTesting } from '@angular/common/http/testing';
import { TestBed } from '@angular/core/testing';
import { Router, provideRouter } from '@angular/router';

import { CLAVE_SESION } from '../configuracion';
import { ErrorApi } from '../modelos';
import { ARTISTA } from '../pruebas/usuarios-prueba';
import { AuthService } from '../servicios/auth.service';
import { erroresInterceptor } from './errores.interceptor';
import { tokenInterceptor } from './token.interceptor';

describe('Interceptores', () => {
  let http: HttpTestingController;
  let cliente: HttpClient;

  function configurar(conSesion: boolean): void {
    localStorage.clear();
    if (conSesion) localStorage.setItem(CLAVE_SESION, JSON.stringify({ token: 'tok', usuario: ARTISTA }));
    TestBed.configureTestingModule({
      providers: [
        provideRouter([]),
        provideHttpClient(withInterceptors([tokenInterceptor, erroresInterceptor])),
        provideHttpClientTesting(),
      ],
    });
    http = TestBed.inject(HttpTestingController);
    cliente = TestBed.inject(HttpClient);
  }

  afterEach(() => http.verify());

  // Atrapamos el error que llega al suscriptor, que es asíncrono porque leemos el cuerpo con from().
  async function errorDe(url: string, responder: (p: ReturnType<HttpTestingController['expectOne']>) => void) {
    let error: unknown;
    cliente.get(url, { responseType: 'text' }).subscribe({ error: (e: unknown) => (error = e) });
    responder(http.expectOne(url));
    await vi.waitFor(() => expect(error).toBeDefined());
    return error as ErrorApi;
  }

  it('agrega el token solo a las peticiones de nuestra API', () => {
    configurar(true);
    cliente.get('/api/usuarios').subscribe();
    cliente.get('https://otro.sitio/datos').subscribe();

    expect(http.expectOne('/api/usuarios').request.headers.get('Authorization')).toBe('Bearer tok');
    expect(http.expectOne('https://otro.sitio/datos').request.headers.has('Authorization')).toBe(false);
  });

  it('no agrega Authorization si no hay sesión', () => {
    configurar(false);
    cliente.get('/api/salud').subscribe();
    expect(http.expectOne('/api/salud').request.headers.has('Authorization')).toBe(false);
  });

  it('convierte { error, tipo } en ErrorApi, incluso si el cuerpo llega como texto (reportes SVG)', async () => {
    configurar(true);
    const error = await errorDe('/api/reportes/matriz/9', (p) =>
      p.flush(JSON.stringify({ error: 'No existe la obra 9', tipo: 'NO_ENCONTRADO' }), {
        status: 404,
        statusText: 'Not Found',
      }),
    );
    expect(error).toBeInstanceOf(ErrorApi);
    expect(error.estado).toBe(404);
    expect(error.tipo).toBe('NO_ENCONTRADO');
    expect(error.mensaje).toBe('No existe la obra 9');
  });

  it('explica que el backend no responde cuando no hay conexión', async () => {
    configurar(false);
    const error = await errorDe('/api/salud', (p) => p.error(new ProgressEvent('error')));
    expect(error.tipo).toBe('SIN_CONEXION');
    expect(error.mensaje).toContain('8080');
  });

  it('cierra la sesión y manda al login cuando una ruta protegida responde 401', async () => {
    configurar(true);
    const navegar = vi.spyOn(TestBed.inject(Router), 'navigate').mockResolvedValue(true);
    const auth = TestBed.inject(AuthService);

    const error = await errorDe('/api/usuarios', (p) =>
      p.flush({ error: 'Sesión inválida', tipo: 'SESION_INVALIDA' }, { status: 401, statusText: 'Unauthorized' }),
    );

    expect(error.tipo).toBe('SESION_INVALIDA');
    expect(auth.autenticado()).toBe(false);
    expect(navegar).toHaveBeenCalledWith(['/login'], { queryParams: { motivo: 'sesion' } });
  });

  it('no toca la sesión cuando el 403 es solo falta de permiso', async () => {
    configurar(true);
    const auth = TestBed.inject(AuthService);
    await errorDe('/api/usuarios', (p) =>
      p.flush({ error: 'Solo el administrador', tipo: 'SIN_PERMISO' }, { status: 403, statusText: 'Forbidden' }),
    );
    expect(auth.autenticado()).toBe(true);
  });
});

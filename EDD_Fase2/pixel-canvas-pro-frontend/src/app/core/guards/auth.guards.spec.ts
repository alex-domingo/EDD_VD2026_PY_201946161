import { provideHttpClient } from '@angular/common/http';
import { provideHttpClientTesting } from '@angular/common/http/testing';
import { TestBed } from '@angular/core/testing';
import {
  ActivatedRouteSnapshot,
  CanActivateFn,
  Router,
  RouterStateSnapshot,
  UrlTree,
  provideRouter,
} from '@angular/router';

import { CLAVE_SESION } from '../configuracion';
import { CuentaSesion } from '../modelos';
import { ADMIN, ARTISTA, CLIENTE } from '../pruebas/usuarios-prueba';
import { adminGuard, artistaGuard, clienteGuard, invitadoGuard } from './auth.guards';

describe('Guards por rol', () => {
  function evaluar(guard: CanActivateFn, usuario: CuentaSesion | null, url = '/destino') {
    TestBed.resetTestingModule();
    localStorage.clear();
    if (usuario) localStorage.setItem(CLAVE_SESION, JSON.stringify({ token: 'tok', usuario }));
    TestBed.configureTestingModule({
      providers: [provideRouter([]), provideHttpClient(), provideHttpClientTesting()],
    });
    const resultado = TestBed.runInInjectionContext(() =>
      guard({} as ActivatedRouteSnapshot, { url } as RouterStateSnapshot),
    );
    const router = TestBed.inject(Router);
    return resultado instanceof UrlTree ? router.serializeUrl(resultado) : resultado;
  }

  it('sin sesión manda al login y recuerda la ruta pedida', () => {
    expect(evaluar(artistaGuard, null, '/artista/galeria')).toBe('/login?volver=%2Fartista%2Fgaleria');
    expect(evaluar(adminGuard, null, '/admin/usuarios')).toBe('/login?volver=%2Fadmin%2Fusuarios');
  });

  it('deja pasar a cada rol a su propio panel', () => {
    expect(evaluar(artistaGuard, ARTISTA)).toBe(true);
    expect(evaluar(adminGuard, ADMIN)).toBe(true);
    expect(evaluar(clienteGuard, CLIENTE)).toBe(true);
  });

  it('manda a cada rol a su panel si intenta entrar al del otro', () => {
    expect(evaluar(adminGuard, ARTISTA)).toBe('/artista');
    expect(evaluar(artistaGuard, ADMIN)).toBe('/admin');
    expect(evaluar(clienteGuard, ARTISTA)).toBe('/artista');
    expect(evaluar(artistaGuard, CLIENTE)).toBe('/cliente');
  });

  it('saca del login a quien ya tiene sesión', () => {
    expect(evaluar(invitadoGuard, null)).toBe(true);
    expect(evaluar(invitadoGuard, ADMIN)).toBe('/admin');
  });
});

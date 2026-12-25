import { provideHttpClient, withInterceptors } from '@angular/common/http';
import { HttpTestingController, provideHttpClientTesting } from '@angular/common/http/testing';
import { TestBed } from '@angular/core/testing';
import { Router, provideRouter } from '@angular/router';

import { erroresInterceptor } from '../../core/interceptores/errores.interceptor';
import { CLIENTE } from '../../core/pruebas/usuarios-prueba';
import { Login } from './login';

describe('entrada del cliente', () => {
  let http: HttpTestingController;

  beforeEach(() => {
    localStorage.clear();
    TestBed.configureTestingModule({
      providers: [provideRouter([]), provideHttpClient(withInterceptors([erroresInterceptor])), provideHttpClientTesting()],
    });
    http = TestBed.inject(HttpTestingController);
  });
  afterEach(() => http.verify());

  function abrir() {
    const fixture = TestBed.createComponent(Login);
    fixture.detectChanges();
    const pagina = fixture.nativeElement as HTMLElement;
    [...pagina.querySelectorAll('button')].find((b) => b.textContent?.includes('Soy cliente'))!.click();
    fixture.detectChanges();
    const enviar = (dpi: string) => {
      const [campoDpi, contrasena] = pagina.querySelectorAll('input');
      campoDpi.value = dpi;
      campoDpi.dispatchEvent(new Event('input'));
      contrasena.value = 'ale123';
      contrasena.dispatchEvent(new Event('input'));
      pagina.querySelector('form')!.dispatchEvent(new Event('submit'));
      fixture.detectChanges();
    };
    return { fixture, pagina, enviar };
  }

  it('revisa que el DPI tenga 13 dígitos y entra al panel del cliente', () => {
    const navegar = vi.spyOn(TestBed.inject(Router), 'navigateByUrl').mockResolvedValue(true);
    const { pagina, enviar } = abrir();
    enviar('123');
    expect(pagina.textContent).toContain('El DPI tiene 13 dígitos');
    http.expectNone('/api/auth/login-cliente');

    enviar('1234 56789 0101');
    http.expectOne('/api/auth/login-cliente').flush({ token: 'abc', usuario: CLIENTE });
    expect(navegar).toHaveBeenCalledWith('/cliente');
  });

  it('muestra el mensaje de una cuenta bloqueada', async () => {
    const { fixture, pagina, enviar } = abrir();
    enviar(CLIENTE.dpi);
    http
      .expectOne('/api/auth/login-cliente')
      .flush({ error: 'La cuenta está bloqueada', tipo: 'CUENTA_BLOQUEADA' }, { status: 403, statusText: 'Forbidden' });
    await vi.waitFor(() => {
      fixture.detectChanges();
      expect(pagina.querySelector('[role="alert"]')?.textContent).toContain('La cuenta está bloqueada');
    });
  });
});

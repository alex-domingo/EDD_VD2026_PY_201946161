import { provideHttpClient, withInterceptors } from '@angular/common/http';
import { HttpTestingController, provideHttpClientTesting } from '@angular/common/http/testing';
import { TestBed } from '@angular/core/testing';
import { provideRouter } from '@angular/router';

import { CLAVE_SESION } from '../../../core/configuracion';
import { erroresInterceptor } from '../../../core/interceptores/errores.interceptor';
import { ResumenObra } from '../../../core/modelos';
import { ARTISTA, OBRA_ACEPTADA, OBRA_EN_VENTA } from '../../../core/pruebas/usuarios-prueba';
import { Galeria } from './galeria';

describe('venta de obras desde la galería', () => {
  let http: HttpTestingController;

  beforeEach(() => {
    localStorage.setItem(CLAVE_SESION, JSON.stringify({ token: 'tok', usuario: ARTISTA }));
    TestBed.configureTestingModule({
      providers: [provideRouter([]), provideHttpClient(withInterceptors([erroresInterceptor])), provideHttpClientTesting()],
    });
    http = TestBed.inject(HttpTestingController);
    // jsdom no implementa <dialog>.showModal().
    HTMLDialogElement.prototype.showModal ??= function (this: HTMLDialogElement) { this.open = true; };
    HTMLDialogElement.prototype.close ??= function (this: HTMLDialogElement) { this.open = false; };
  });
  afterEach(() => {
    http.verify();
    localStorage.clear();
  });

  function abrir(obras: ResumenObra[]) {
    const fixture = TestBed.createComponent(Galeria);
    fixture.detectChanges();
    http.expectOne('/api/auth/sesion').flush({ usuario: ARTISTA });
    http.expectOne('/api/artistas/7/obras').flush(obras);
    for (const obra of obras) http.expectOne(`/api/obras/${obra.id}`).flush({ ...obra, editable: false, lienzo: [] });
    fixture.detectChanges();
    return fixture;
  }

  function boton(elemento: HTMLElement, texto: string): HTMLButtonElement | undefined {
    return [...elemento.querySelectorAll('button')].find((b) => b.textContent?.includes(texto));
  }

  it('solo deja publicar las obras aceptadas que no se han publicado', () => {
    const pagina = abrir([
      { ...OBRA_ACEPTADA, id: 1, estado: 'RECHAZADO' },
      { ...OBRA_EN_VENTA, id: 2 },
      { ...OBRA_EN_VENTA, id: 3, situacion: 'VENDIDA', situacionTexto: 'Vendida' },
      { ...OBRA_EN_VENTA, id: 5, situacion: 'RETIRADA', situacionTexto: 'Retirada' },
    ]).nativeElement as HTMLElement;
    expect(boton(pagina, 'Publicar')).toBeUndefined();
    const ventas = [...pagina.querySelectorAll('.obra-venta')].map((venta) => venta.textContent);
    expect(ventas).toHaveLength(3);
    expect(ventas[0]).toContain('Retirada');
    expect(ventas[1]).toContain('Vendida');
    expect(ventas[2]).toContain('Q125.50');
  });

  it('publica con precio y un departamento de la red vial, y explica un precio inválido', async () => {
    const fixture = abrir([OBRA_ACEPTADA]);
    const pagina = fixture.nativeElement as HTMLElement;
    boton(pagina, 'Publicar')!.click();
    fixture.detectChanges();
    http.expectOne('/api/departamentos').flush(['Sololá', 'Guatemala', 'Mi Aldea']);
    await fixture.whenStable();
    fixture.detectChanges();

    const ventana = pagina.querySelector('app-ventana-publicar') as HTMLElement;
    const lista = ventana.querySelector('select')!;
    // Los nombres salen de la red, aunque no sean uno de los 22 departamentos.
    expect([...lista.options].map((o) => o.value)).toEqual(['', 'Guatemala', 'Mi Aldea', 'Sololá']);
    const publicar = boton(ventana, 'Publicar')!;
    expect(publicar.disabled).toBe(true);

    const enviar = (precio: string) => {
      const campo = ventana.querySelector('input')!;
      campo.value = precio;
      campo.dispatchEvent(new Event('input'));
      lista.value = 'Guatemala';
      lista.dispatchEvent(new Event('change'));
      fixture.detectChanges();
      expect(publicar.disabled).toBe(false);
      ventana.querySelector('form')!.dispatchEvent(new Event('submit'));
      const peticion = http.expectOne('/api/obras/4/publicar');
      expect(peticion.request.body).toEqual({ precio: precio.trim(), departamento: 'Guatemala' });
      return peticion;
    };

    enviar('0').flush(
      { error: 'El precio debe ser mayor que cero', tipo: 'DATOS_INVALIDOS' },
      { status: 400, statusText: 'Bad Request' },
    );
    await vi.waitFor(() => {
      fixture.detectChanges();
      expect(ventana.textContent).toContain('El precio debe ser mayor que cero');
    });

    enviar(' 125.50 ').flush({ ...OBRA_EN_VENTA, editable: false, lienzo: [] });
    fixture.detectChanges();
    expect(pagina.querySelector('app-ventana-publicar')).toBeNull();
    expect(pagina.querySelector('.obra-venta')!.textContent).toContain('En venta');
  });
});

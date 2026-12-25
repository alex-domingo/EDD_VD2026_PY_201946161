import { provideHttpClient, withInterceptors } from '@angular/common/http';
import { HttpTestingController, provideHttpClientTesting } from '@angular/common/http/testing';
import { TestBed } from '@angular/core/testing';
import { Router, provideRouter, withComponentInputBinding } from '@angular/router';
import { RouterTestingHarness } from '@angular/router/testing';

import { NotificacionesService } from '../../compartido/notificaciones/notificaciones.service';
import { CLAVE_SESION } from '../../core/configuracion';
import { erroresInterceptor } from '../../core/interceptores/errores.interceptor';
import { Compra, CuentaSesion, RutaEnvio } from '../../core/modelos';
import { ARTISTA, CLIENTE, OBRA_EN_VENTA } from '../../core/pruebas/usuarios-prueba';
import { Catalogo } from '../marketplace/catalogo/catalogo';
import { Compras } from './compras/compras';
import { DetalleObra } from './detalle-obra/detalle-obra';

// Pruebas de las pantallas del cliente contra un backend simulado, con las rutas reales del panel para
// revisar también lo que viaja en la dirección.

const DETALLE = { ...OBRA_EN_VENTA, editable: false, lienzo: [] };

const RUTA: RutaEnvio = {
  origen: 'Guatemala',
  destino: 'Chimaltenango',
  distanciaMetros: 54000,
  distanciaTexto: '54 km',
  texto: 'Guatemala → Sacatepéquez → Chimaltenango',
  paradas: [
    { departamento: 'Guatemala', metrosAcumulados: 0, distanciaTexto: '0 km' },
    { departamento: 'Sacatepéquez', metrosAcumulados: 36000, distanciaTexto: '36 km' },
    { departamento: 'Chimaltenango', metrosAcumulados: 54000, distanciaTexto: '54 km' },
  ],
};

const COMPRA: Compra = {
  id: 1,
  idObra: 4,
  codigoObra: 'ART-004',
  nombreObra: 'Corazón',
  nombreArtista: 'Ana Pixel',
  nombreComprador: 'Alejandra Ruiz',
  precioCentavos: 12550,
  precioTexto: 'Q125.50',
  ruta: RUTA,
};

describe('pantallas del cliente', () => {
  let http: HttpTestingController;

  async function abrir(url: string, cuenta: CuentaSesion = CLIENTE) {
    localStorage.setItem(CLAVE_SESION, JSON.stringify({ token: 'tok', usuario: cuenta }));
    TestBed.configureTestingModule({
      providers: [
        provideRouter(
          [
            { path: 'cliente/catalogo', component: Catalogo },
            { path: 'cliente/obras/:id', component: DetalleObra },
            { path: 'cliente/compras', component: Compras },
          ],
          withComponentInputBinding(),
        ),
        provideHttpClient(withInterceptors([erroresInterceptor])),
        provideHttpClientTesting(),
      ],
    });
    http = TestBed.inject(HttpTestingController);
    // jsdom no implementa las URL de blobs que usa el visor.
    URL.createObjectURL ??= () => 'blob:reporte';
    URL.revokeObjectURL ??= () => undefined;
    const arnes = await RouterTestingHarness.create(url);
    return { arnes, pagina: arnes.routeNativeElement as HTMLElement };
  }

  afterEach(() => {
    http.verify();
    localStorage.clear();
  });

  function boton(elemento: HTMLElement, texto: string): HTMLButtonElement {
    return [...elemento.querySelectorAll('button')].find((b) => b.textContent?.includes(texto))!;
  }

  function pedirCatalogo() {
    return http.expectOne((p) => p.url === '/api/marketplace');
  }

  it('el catálogo toma el rango de la dirección y lo cambia al filtrar', async () => {
    const { arnes, pagina } = await abrir('/cliente/catalogo?minimo=100');
    const primera = pedirCatalogo();
    expect(primera.request.params.get('minimo')).toBe('100');
    primera.flush([OBRA_EN_VENTA]);
    http.expectOne('/api/marketplace/4').flush(DETALLE);
    await arnes.fixture.whenStable();
    arnes.detectChanges();
    for (const dato of ['Ana Pixel', 'Guatemala', 'Q125.50']) expect(pagina.querySelector('.obra')!.textContent).toContain(dato);
    expect(pagina.querySelector('a.vista')!.getAttribute('href')).toBe('/cliente/obras/4?minimo=100');

    const [minimo, maximo] = pagina.querySelectorAll('input');
    expect(minimo.value).toBe('100');
    maximo.value = ' 110 ';
    maximo.dispatchEvent(new Event('input'));
    pagina.querySelector('form')!.dispatchEvent(new Event('submit'));
    await arnes.fixture.whenStable();
    expect(TestBed.inject(Router).url).toBe('/cliente/catalogo?minimo=100&maximo=110');
    const segunda = pedirCatalogo();
    expect(segunda.request.params.get('maximo')).toBe('110');
    segunda.flush([]);
    arnes.detectChanges();
    expect(pagina.textContent).toContain('Ninguna obra en venta está en ese rango');

    boton(pagina, 'Ver todo').click();
    await arnes.fixture.whenStable();
    expect(pedirCatalogo().request.params.get('minimo')).toBe('');
  });

  it('el artista ve el mismo catálogo sin la opción de comprar', async () => {
    const { arnes, pagina } = await abrir('/cliente/catalogo', ARTISTA);
    pedirCatalogo().flush([OBRA_EN_VENTA]);
    http.expectOne('/api/marketplace/4').flush(DETALLE);
    arnes.detectChanges();
    expect(pagina.querySelectorAll('.obra').length).toBe(1);
    expect(pagina.textContent).not.toContain('Ver y comprar');
    expect(pagina.querySelector('a.vista')).toBeNull();
  });

  async function abrirDetalle() {
    const { arnes, pagina } = await abrir('/cliente/obras/4');
    http.expectOne('/api/marketplace/4').flush(DETALLE);
    arnes.detectChanges();
    http.expectOne('/api/departamentos').flush(['Guatemala', 'Chimaltenango', 'Izabal']);
    await arnes.fixture.whenStable();
    arnes.detectChanges();
    const elegir = (destino: string) => {
      const lista = pagina.querySelector('select')!;
      lista.value = destino;
      lista.dispatchEvent(new Event('change'));
      arnes.detectChanges();
      return http.expectOne((p) => p.url === '/api/marketplace/4/envio' && p.params.get('destino') === destino);
    };
    return { arnes, pagina, elegir };
  }

  function fueraDeCobertura(peticion: ReturnType<HttpTestingController['expectOne']>): void {
    peticion.flush(
      { error: 'Izabal está fuera de cobertura: no hay ruta desde Guatemala', tipo: 'FUERA_DE_COBERTURA' },
      { status: 409, statusText: 'Conflict' },
    );
  }

  it('avisa que el destino está fuera de cobertura y no deja comprar', async () => {
    const { arnes, pagina, elegir } = await abrirDetalle();
    expect(boton(pagina, 'Comprar').disabled).toBe(true);
    fueraDeCobertura(elegir('Izabal'));
    await vi.waitFor(() => {
      arnes.detectChanges();
      expect(pagina.querySelector('.sin-cobertura')?.textContent).toContain('no hay ruta desde Guatemala');
    });
    expect(boton(pagina, 'Comprar').disabled).toBe(true);

    // Al cambiar la dirección por una con ruta, el aviso desaparece.
    elegir('Chimaltenango').flush(RUTA);
    arnes.detectChanges();
    expect(pagina.querySelector('.sin-cobertura')).toBeNull();
    expect(pagina.querySelectorAll('.paradas li').length).toBe(3);
    expect(boton(pagina, 'Comprar').disabled).toBe(false);
  });

  it('descarta la ruta anterior si el destino cambia antes de recibirla', async () => {
    const { arnes, pagina, elegir } = await abrirDetalle();
    const primera = elegir('Chimaltenango');
    const segunda = elegir('Guatemala');
    expect(primera.cancelled).toBe(true);
    segunda.flush({ ...RUTA, destino: 'Guatemala', distanciaTexto: '0 km', paradas: RUTA.paradas.slice(0, 1) });
    arnes.detectChanges();
    expect(pagina.querySelector('app-ruta-envio')!.textContent).toContain('ya está en Guatemala');
  });

  it('compra después de confirmar y abre la compra con su ruta', async () => {
    const { arnes, pagina, elegir } = await abrirDetalle();
    elegir('Chimaltenango').flush(RUTA);
    arnes.detectChanges();
    const confirmar = vi.spyOn(TestBed.inject(NotificacionesService), 'confirmar').mockResolvedValueOnce(false);
    boton(pagina, 'Comprar').click();
    await arnes.fixture.whenStable();
    http.expectNone('/api/marketplace/4/comprar');

    confirmar.mockResolvedValueOnce(true);
    boton(pagina, 'Comprar').click();
    await arnes.fixture.whenStable();
    expect(confirmar).toHaveBeenLastCalledWith(expect.objectContaining({ mensaje: expect.stringContaining('54 km') }));
    const compra = http.expectOne('/api/marketplace/4/comprar');
    expect(compra.request.body).toEqual({ destino: 'Chimaltenango' });
    compra.flush(COMPRA);
    await arnes.fixture.whenStable();
    expect(TestBed.inject(Router).url).toBe('/cliente/compras?compra=1');
    http.expectOne('/api/compras').flush([COMPRA]);
    arnes.detectChanges();
    http.expectOne('/api/marketplace/4').flush(DETALLE);
    http.expectOne('/api/reportes/compra/1').flush('<svg></svg>');
  });

  it('si la obra se vendió mientras la mirábamos, lo explica y no deja insistir', async () => {
    const { arnes, pagina, elegir } = await abrirDetalle();
    elegir('Chimaltenango').flush(RUTA);
    arnes.detectChanges();
    vi.spyOn(TestBed.inject(NotificacionesService), 'confirmar').mockResolvedValue(true);
    boton(pagina, 'Comprar').click();
    await arnes.fixture.whenStable();
    const vendida = [{ error: 'La obra ART-004 ya se vendió', tipo: 'CONFLICTO' }, { status: 409, statusText: 'Conflict' }] as const;
    http.expectOne('/api/marketplace/4/comprar').flush(...vendida);
    await vi.waitFor(() => http.expectOne((p) => p.url === '/api/marketplace/4/envio').flush(...vendida));
    await vi.waitFor(() => {
      arnes.detectChanges();
      expect(pagina.querySelector('[role="alert"]')?.textContent).toContain('ya se vendió');
    });
    expect(boton(pagina, 'Comprar').disabled).toBe(true);
  });

  it('Mis compras muestra la más reciente y cambia de ruta al elegir otra', async () => {
    const { arnes, pagina } = await abrir('/cliente/compras');
    http.expectOne('/api/compras').flush([COMPRA, { ...COMPRA, id: 3, idObra: 9, codigoObra: 'ART-009', nombreObra: 'Cohete' }]);
    arnes.detectChanges();
    http.expectOne('/api/reportes/compra/3').flush('<svg></svg>');
    // El artista eliminó su cuenta: la obra ya no existe, pero la compra se sigue viendo.
    http.expectOne('/api/marketplace/9').flush({ error: 'No existe', tipo: 'NO_ENCONTRADO' }, { status: 404, statusText: 'Not Found' });
    arnes.detectChanges();
    expect(pagina.querySelector('.resumen h2')!.textContent).toBe('Cohete');
    expect(pagina.querySelector('.lienzo')).toBeNull();

    (pagina.querySelectorAll('.opcion')[1] as HTMLElement).click();
    await arnes.fixture.whenStable();
    arnes.detectChanges();
    http.expectOne('/api/reportes/compra/1').flush('<svg></svg>');
    http.expectOne('/api/marketplace/4').flush(DETALLE);
    expect(pagina.querySelector('.resumen h2')!.textContent).toBe('Corazón');
  });
});

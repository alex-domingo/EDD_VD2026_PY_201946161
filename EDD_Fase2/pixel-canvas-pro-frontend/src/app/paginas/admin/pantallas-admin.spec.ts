import { provideHttpClient, withInterceptors } from '@angular/common/http';
import { HttpTestingController, provideHttpClientTesting } from '@angular/common/http/testing';
import { TestBed } from '@angular/core/testing';
import { provideRouter } from '@angular/router';

import { NotificacionesService } from '../../compartido/notificaciones/notificaciones.service';
import { erroresInterceptor } from '../../core/interceptores/errores.interceptor';
import { ResumenObra } from '../../core/modelos';
import { ADMIN, ARTISTA } from '../../core/pruebas/usuarios-prueba';
import { GestionObras } from './obras/gestion-obras';
import { Recorridos } from './recorridos/recorridos';
import { GestionUsuarios } from './usuarios/gestion-usuarios';

// Pruebas de las pantallas del administrador contra un backend simulado (HttpTestingController).

const EN_REVISION: ResumenObra = {
  id: 4,
  codigo: 'ART-004',
  nombre: 'Corazón',
  estado: 'EN_REVISION',
  estadoTexto: 'En Revisión',
  idArtista: 7,
  nombreArtista: 'Ana Pixel',
  pixeles: 2,
  alto: 8,
  ancho: 8,
};

describe('pantallas del administrador', () => {
  let http: HttpTestingController;
  let notificaciones: NotificacionesService;

  beforeEach(() => {
    TestBed.configureTestingModule({
      providers: [provideRouter([]), provideHttpClient(withInterceptors([erroresInterceptor])), provideHttpClientTesting()],
    });
    http = TestBed.inject(HttpTestingController);
    notificaciones = TestBed.inject(NotificacionesService);
    // jsdom no implementa <dialog>.showModal().
    HTMLDialogElement.prototype.showModal ??= function (this: HTMLDialogElement) { this.open = true; };
    HTMLDialogElement.prototype.close ??= function (this: HTMLDialogElement) { this.open = false; };
  });

  afterEach(() => http.verify());

  // Sacamos de la cola las peticiones del detalle de cada obra (miniaturas).
  function responderDetalles(): void {
    for (const peticion of http.match((p) => /^\/api\/obras\/\d+$/.test(p.url))) {
      peticion.flush({ ...EN_REVISION, editable: false, lienzo: [] });
    }
  }

  it('Gestión de obras acepta una obra en revisión y registra el nodo del AVL', async () => {
    const fixture = TestBed.createComponent(GestionObras);
    fixture.detectChanges();
    http.expectOne('/api/obras').flush([EN_REVISION]);
    responderDetalles();
    fixture.detectChanges();

    const texto = fixture.nativeElement.textContent as string;
    expect(texto).toContain('ART-004');
    expect(texto).toContain('Ana Pixel');

    const confirmar = vi.spyOn(notificaciones, 'confirmar').mockResolvedValue(true);
    const aceptar = [...fixture.nativeElement.querySelectorAll('button')].find((b: HTMLButtonElement) =>
      b.textContent?.includes('Aceptar'),
    ) as HTMLButtonElement;
    aceptar.click();
    await fixture.whenStable();
    expect(confirmar).toHaveBeenCalled();

    const evaluar = http.expectOne('/api/obras/4/evaluar');
    expect(evaluar.request.method).toBe('POST');
    expect(evaluar.request.body).toEqual({ decision: 'ACEPTADO' });
    evaluar.flush({
      obra: { ...EN_REVISION, estado: 'ACEPTADO', estadoTexto: 'Aceptado', editable: false, lienzo: [] },
      bitacora: { ...EN_REVISION, estado: 'ACEPTADO', estadoTexto: 'Aceptado', ordenEvaluacion: 1, altura: 1, factorEquilibrio: 0 },
    });
    fixture.detectChanges();

    // La obra ya no está en revisión y aparece en las evaluaciones recientes.
    expect(fixture.nativeElement.querySelector('.bitacora-datos').textContent).toContain('#1');
    expect(fixture.nativeElement.querySelectorAll('.rejilla .obra').length).toBe(0);
  });

  it('Gestión de obras no evalúa si el administrador cancela', async () => {
    const fixture = TestBed.createComponent(GestionObras);
    fixture.detectChanges();
    http.expectOne('/api/obras').flush([EN_REVISION]);
    responderDetalles();
    fixture.detectChanges();

    vi.spyOn(notificaciones, 'confirmar').mockResolvedValue(false);
    const rechazar = [...fixture.nativeElement.querySelectorAll('button')].find((b: HTMLButtonElement) =>
      b.textContent?.includes('Rechazar'),
    ) as HTMLButtonElement;
    rechazar.click();
    await fixture.whenStable();
    http.expectNone('/api/obras/4/evaluar');
  });

  it('Gestión de usuarios manda la carga masiva y muestra los rechazos', async () => {
    const fixture = TestBed.createComponent(GestionUsuarios);
    fixture.detectChanges();
    http.expectOne('/api/usuarios').flush([ADMIN, ARTISTA]);
    fixture.detectChanges();

    const botones = (): HTMLButtonElement[] => [...fixture.nativeElement.querySelectorAll('button')];
    botones().find((b) => b.textContent?.includes('Usar ejemplo'))!.click();
    fixture.detectChanges();
    botones().find((b) => b.textContent?.includes('Cargar usuarios'))!.click();

    const carga = http.expectOne('/api/usuarios/carga-masiva');
    expect(JSON.parse(carga.request.body as string)).toHaveLength(16);
    carga.flush({
      total: 16,
      insertados: 14,
      cantidadRechazados: 2,
      rechazados: [
        { posicion: 15, id: 90, correo: 'repetido@example.com', motivo: 'Ya existe un usuario con el id 90' },
        { posicion: 16, id: 300, correo: 'sin-arroba.com', motivo: 'El correo no es válido' },
      ],
    });
    // Después de cargar volvemos a pedir la lista.
    http.expectOne('/api/usuarios').flush([ADMIN, ARTISTA]);
    fixture.detectChanges();

    const texto = fixture.nativeElement.textContent as string;
    expect(texto).toContain('Ya existe un usuario con el id 90');
    expect(texto).toContain('El correo no es válido');
  });

  it('Gestión de usuarios busca por id en el BST y no deja eliminar al administrador', async () => {
    const fixture = TestBed.createComponent(GestionUsuarios);
    fixture.detectChanges();
    http.expectOne('/api/usuarios').flush([ADMIN, ARTISTA]);
    fixture.detectChanges();
    await fixture.whenStable();

    // Solo el artista tiene botón de eliminar.
    expect(fixture.nativeElement.querySelectorAll('tbody .boton-peligro').length).toBe(1);

    const entrada = fixture.nativeElement.querySelector('input[type="search"]') as HTMLInputElement;
    entrada.value = '7';
    entrada.dispatchEvent(new Event('input'));
    fixture.detectChanges();
    (fixture.nativeElement.querySelector('form.busqueda') as HTMLFormElement).dispatchEvent(new Event('submit'));

    const buscar = http.expectOne((p) => p.url === '/api/usuarios/buscar');
    expect(buscar.request.params.get('id')).toBe('7');
    buscar.flush(ARTISTA);
    fixture.detectChanges();
    expect(fixture.nativeElement.querySelector('.ficha').textContent).toContain('Ana Pixel');
  });

  it('Recorridos pide el inorden del BST al abrir y cambia al postorden del AVL', () => {
    const fixture = TestBed.createComponent(Recorridos);
    fixture.detectChanges();
    http.expectOne('/api/recorridos/bst/in').flush({
      estructura: 'bst',
      recorrido: 'Inorden',
      elementos: [{ posicion: 1, ...ADMIN }, { posicion: 2, ...ARTISTA }],
    });
    fixture.detectChanges();
    expect(fixture.nativeElement.querySelectorAll('.secuencia-lista li').length).toBe(2);

    const botones = (): HTMLButtonElement[] => [...fixture.nativeElement.querySelectorAll('button')];
    botones().find((b) => b.textContent?.includes('Bitácora de Arte'))!.click();
    fixture.detectChanges();
    http.expectOne('/api/recorridos/avl/in').flush({ estructura: 'avl', recorrido: 'Inorden', elementos: [] });
    botones().find((b) => b.textContent?.includes('Postorden'))!.click();
    fixture.detectChanges();
    http.expectOne('/api/recorridos/avl/post').flush({
      estructura: 'avl',
      recorrido: 'Postorden',
      elementos: [
        { posicion: 1, ...EN_REVISION, estado: 'ACEPTADO', estadoTexto: 'Aceptado', ordenEvaluacion: 1, altura: 1, factorEquilibrio: 0 },
      ],
    });
    fixture.detectChanges();
    expect(fixture.nativeElement.querySelector('.secuencia-lista').textContent).toContain('ART-004');
    expect(fixture.nativeElement.querySelector('tbody').textContent).toContain('Corazón');
  });
});

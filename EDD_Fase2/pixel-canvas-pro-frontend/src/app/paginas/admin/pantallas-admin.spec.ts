import { provideHttpClient, withInterceptors } from '@angular/common/http';
import { HttpTestingController, provideHttpClientTesting } from '@angular/common/http/testing';
import { TestBed } from '@angular/core/testing';
import { provideRouter } from '@angular/router';

import { NotificacionesService } from '../../compartido/notificaciones/notificaciones.service';
import { erroresInterceptor } from '../../core/interceptores/errores.interceptor';
import { ClienteEnTabla, MetricasTablaHash, ResumenObra } from '../../core/modelos';
import { ADMIN, ARTISTA } from '../../core/pruebas/usuarios-prueba';
import { GestionClientes } from './clientes/gestion-clientes';
import { SupervisionMarketplace } from './marketplace/supervision-marketplace';
import { GestionObras } from './obras/gestion-obras';
import { Recorridos } from './recorridos/recorridos';
import { RedVial } from './red-vial/red-vial';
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
  situacion: 'SIN_PUBLICAR',
  situacionTexto: 'Sin publicar',
  precioCentavos: null,
  precioTexto: null,
  departamentoOrigen: null,
};

const EN_VENTA: ResumenObra = {
  ...EN_REVISION,
  estado: 'ACEPTADO',
  estadoTexto: 'Aceptado',
  situacion: 'EN_VENTA',
  situacionTexto: 'En venta',
  precioCentavos: 12550,
  precioTexto: 'Q125.50',
  departamentoOrigen: 'Petén',
};

const JENS: ClienteEnTabla = {
  dpi: '1234567890101',
  nombre: 'Jens Pablo',
  rol: 'CLIENTE',
  rolTexto: 'Cliente',
  bloqueado: false,
  casilla: 7,
};

const METRICAS: MetricasTablaHash = {
  cantidad: 3,
  capacidad: 11,
  factorCarga: 3 / 11,
  factorCargaMaximo: 1,
  colisiones: 1,
  casillasOcupadas: 2,
  cadenaMasLarga: 2,
  bloqueados: 0,
  distribucion: [0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 1],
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

  // El visor pide su reporte al abrir la pantalla y después de cada cambio.
  function responderReporte(tipo: string): void {
    http.expectOne(`/api/reportes/${tipo}`).flush('<svg></svg>');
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

  describe('Fase 2', () => {
    beforeEach(() => {
      // jsdom no implementa las URL de blobs que usa el visor.
      URL.createObjectURL ??= () => 'blob:reporte';
      URL.revokeObjectURL ??= () => undefined;
    });

    // detectChanges() también ejecuta el efecto con el que el visor pide el reporte.
    function abrirClientes() {
      const fixture = TestBed.createComponent(GestionClientes);
      fixture.detectChanges();
      responderClientes([JENS]);
      responderReporte('tabla-hash');
      fixture.detectChanges();
      return fixture;
    }

    function responderClientes(clientes: ClienteEnTabla[]): void {
      http.expectOne('/api/clientes').flush(clientes);
      http.expectOne('/api/clientes/metricas').flush(METRICAS);
    }

    function boton(elemento: HTMLElement, texto: string): HTMLButtonElement {
      return [...elemento.querySelectorAll('button')].find((b) => b.textContent?.includes(texto))!;
    }

    it('Gestión de clientes muestra las métricas y la distribución por casilla', () => {
      const pagina = abrirClientes().nativeElement as HTMLElement;
      expect(pagina.querySelector('.metricas')!.textContent).toContain('0.27');
      expect(pagina.querySelectorAll('.casillas li').length).toBe(11);
      expect(pagina.querySelectorAll('.torre i').length).toBe(3);
      expect(pagina.querySelectorAll('.torre i.colision').length).toBe(1);
    });

    it('Gestión de clientes bloquea una cuenta y refresca la lista, las métricas y el reporte', async () => {
      const fixture = abrirClientes();
      vi.spyOn(notificaciones, 'confirmar').mockResolvedValue(true);
      boton(fixture.nativeElement, 'Bloquear').click();
      await fixture.whenStable();

      const bloqueo = http.expectOne('/api/clientes/1234567890101/bloquear');
      expect(bloqueo.request.method).toBe('POST');
      bloqueo.flush({ cliente: { ...JENS, bloqueado: true }, sesionesCerradas: 1 });
      responderClientes([{ ...JENS, bloqueado: true }]);
      fixture.detectChanges();
      responderReporte('tabla-hash');
      expect(boton(fixture.nativeElement, 'Desbloquear')).toBeTruthy();
    });

    it('Gestión de clientes explica los rechazos de la carga masiva, también con un DPI numérico', () => {
      const fixture = abrirClientes();
      boton(fixture.nativeElement, 'Usar ejemplo').click();
      fixture.detectChanges();
      boton(fixture.nativeElement, 'Cargar clientes').click();
      http.expectOne('/api/clientes/carga-masiva').flush({
        total: 1,
        insertados: 0,
        cantidadRechazados: 1,
        rechazados: [{ posicion: 1, dpi: 12345, nombre: 'X', motivo: 'El DPI debe ser texto' }],
      });
      fixture.detectChanges();
      const resumen = fixture.nativeElement.querySelector('.resultado').textContent as string;
      expect(resumen).toContain('12345');
      expect(resumen).toContain('El DPI debe ser texto');
    });

    function abrirRedVial() {
      const fixture = TestBed.createComponent(RedVial);
      fixture.detectChanges();
      http.expectOne('/api/departamentos').flush(['Guatemala']);
      responderReporte('red-vial');
      fixture.detectChanges();
      return fixture;
    }

    it('Red vial manda los bytes del .txt sin convertirlos y vuelve a dibujar el grafo', () => {
      const fixture = abrirRedVial();
      boton(fixture.nativeElement, 'Usar ejemplo').click();
      fixture.detectChanges();
      boton(fixture.nativeElement, 'Cargar rutas').click();
      const carga = http.expectOne('/api/rutas/carga-masiva');
      expect(typeof carga.request.body).not.toBe('string');
      expect(carga.request.body.byteLength).toBeGreaterThan(0);
      carga.flush({ total: 10, insertados: 9, actualizados: 0, cantidadRechazados: 1,
        rechazados: [{ linea: 10, texto: 'Petén, Izabal, -240', motivo: 'La distancia debe ser mayor que cero' }] });
      http.expectOne('/api/departamentos').flush(['Guatemala', 'Petén']);
      fixture.detectChanges();
      responderReporte('red-vial');
      const texto = fixture.nativeElement.textContent as string;
      expect(texto).toContain('La distancia debe ser mayor que cero');
      expect(texto).toContain('Departamentos (2)');
    });

    function elegir(formulario: HTMLElement, campo: string, valor: string): void {
      const lista = formulario.querySelector(`select[formcontrolname="${campo}"]`) as HTMLSelectElement;
      lista.value = valor;
      lista.dispatchEvent(new Event('change'));
    }

    it('Red vial propone la distancia real al elegir dos departamentos y deja cambiarla', () => {
      const fixture = abrirRedVial();
      const formulario = fixture.nativeElement.querySelector('form') as HTMLFormElement;
      const distancia = formulario.querySelector('input')!;
      elegir(formulario, 'origen', 'Guatemala');
      expect(distancia.value).toBe('');
      fixture.detectChanges();
      elegir(formulario, 'destino', 'Petén');
      fixture.detectChanges();
      expect(distancia.value).toBe('481');
      expect(formulario.querySelector('.distancia-real')!.textContent).toContain('481 km');
      expect(boton(formulario, 'Usar esta')).toBeUndefined();

      distancia.value = '200';
      distancia.dispatchEvent(new Event('input'));
      fixture.detectChanges();
      boton(formulario, 'Usar esta').click();
      expect(distancia.value).toBe('481');
    });

    it('Red vial registra una ruta a mano y muestra el error del backend', () => {
      const fixture = abrirRedVial();
      const formulario = fixture.nativeElement.querySelector('form') as HTMLFormElement;
      // Con el formulario vacío no mandamos nada.
      formulario.dispatchEvent(new Event('submit'));
      http.expectNone('/api/rutas');

      elegir(formulario, 'origen', 'Guatemala');
      elegir(formulario, 'destino', 'Petén');
      const distancia = formulario.querySelector('input')!;
      distancia.value = '-5';
      distancia.dispatchEvent(new Event('input'));
      formulario.dispatchEvent(new Event('submit'));
      const registro = http.expectOne('/api/rutas');
      expect(registro.request.body).toEqual({ origen: 'Guatemala', destino: 'Petén', distancia: '-5' });
      registro.flush(
        { error: 'La distancia debe ser mayor que cero', tipo: 'DATOS_INVALIDOS' },
        { status: 400, statusText: 'Bad Request' },
      );
      return fixture.whenStable().then(() => {
        fixture.detectChanges();
        expect(formulario.textContent).toContain('La distancia debe ser mayor que cero');
      });
    });

    function abrirMarketplace() {
      const fixture = TestBed.createComponent(SupervisionMarketplace);
      fixture.detectChanges();
      http.expectOne((p) => p.url === '/api/marketplace').flush([EN_VENTA]);
      http.expectOne('/api/marketplace/4').flush({ ...EN_VENTA, editable: false, lienzo: [] });
      responderReporte('arbol-b');
      fixture.detectChanges();
      return fixture;
    }

    it('Marketplace muestra artista, departamento y precio, y filtra por rango en el Árbol B', async () => {
      const fixture = abrirMarketplace();
      await fixture.whenStable();
      const tarjeta = fixture.nativeElement.querySelector('.obra').textContent as string;
      for (const dato of ['Ana Pixel', 'Petén', 'Q125.50']) expect(tarjeta).toContain(dato);

      const [minimo] = fixture.nativeElement.querySelectorAll('.filtro-precio input');
      minimo.value = ' 200 ';
      minimo.dispatchEvent(new Event('input'));
      fixture.nativeElement.querySelector('.filtro-precio').dispatchEvent(new Event('submit'));
      const filtro = http.expectOne((p) => p.url === '/api/marketplace');
      expect(filtro.request.params.get('minimo')).toBe('200');
      expect(filtro.request.params.get('maximo')).toBe('');
      filtro.flush([]);
      fixture.detectChanges();
      expect(fixture.nativeElement.textContent).toContain('Ninguna obra en venta está en ese rango');
    });

    it('Marketplace retira una publicación y refresca el catálogo y el Árbol B', async () => {
      const fixture = abrirMarketplace();
      vi.spyOn(notificaciones, 'confirmar').mockResolvedValue(true);
      const exito = vi.spyOn(notificaciones, 'exito');
      boton(fixture.nativeElement, 'Retirar').click();
      await fixture.whenStable();

      const retiro = http.expectOne('/api/marketplace/4');
      expect(retiro.request.method).toBe('DELETE');
      retiro.flush({
        mensaje: 'Obra ART-004 retirada del Marketplace',
        id: 4,
        bitacora: { ultimoEvento: { tipo: 'ELIMINADA', texto: 'El admin ha eliminado la obra' } },
      });
      expect(exito).toHaveBeenCalledWith(expect.stringContaining('El admin ha eliminado la obra'));
      http.expectOne((p) => p.url === '/api/marketplace').flush([]);
      fixture.detectChanges();
      responderReporte('arbol-b');
      expect(fixture.nativeElement.querySelectorAll('.obra').length).toBe(0);
    });
  });
});

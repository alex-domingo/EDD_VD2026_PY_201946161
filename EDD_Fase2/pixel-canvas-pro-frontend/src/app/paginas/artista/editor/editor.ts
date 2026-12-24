import { Component, computed, effect, inject, input, signal, untracked } from '@angular/core';
import { FormsModule } from '@angular/forms';
import { Router, RouterLink } from '@angular/router';
import { Observable, of, switchMap, tap } from 'rxjs';

import { InsigniaEstado } from '../../../compartido/insignias/insignia-estado';
import {
  Celda,
  MapaPixeles,
  TAMANO_MAXIMO,
  aplanarLienzo,
  celdasDeRelleno,
  clave,
  coloresUsados,
  leerLienzoJson,
  mapaALienzo,
  normalizarColor,
} from '../../../compartido/lienzo/lienzo';
import { NotificacionesService } from '../../../compartido/notificaciones/notificaciones.service';
import { descargarArchivo } from '../../../compartido/utilidades/descargas';
import { VisorSvg } from '../../../compartido/visor-svg/visor-svg';
import { ConCambiosPendientes } from '../../../core/guards/cambios.guard';
import { Obra, SolicitudReporte, mensajeDeError } from '../../../core/modelos';
import { ObrasService } from '../../../core/servicios/obras.service';
import { CuadriculaLienzo, EventoTrazo } from './cuadricula-lienzo';
import { HistorialLienzo } from './historial';

type Herramienta = 'lapiz' | 'borrador' | 'relleno' | 'gotero';

const HERRAMIENTAS: { id: Herramienta; texto: string; icono: string; tecla: string; cursor: string }[] = [
  { id: 'lapiz', texto: 'Lápiz', icono: '✎', tecla: 'B', cursor: 'crosshair' },
  { id: 'borrador', texto: 'Borrador', icono: '⌫', tecla: 'E', cursor: 'cell' },
  { id: 'relleno', texto: 'Relleno', icono: '◧', tecla: 'G', cursor: 'copy' },
  { id: 'gotero', texto: 'Gotero', icono: '⊙', tecla: 'I', cursor: 'help' },
];

// Paleta retro de 24 colores (tonos de consola de 8 y 16 bits).
const PALETA = [
  '#000000', '#5C5A55', '#9D9D9D', '#FFFFFF', '#BE2633', '#E06F8B', '#F0453A', '#FF6FBF',
  '#493C2B', '#A46422', '#EB8931', '#FFD23F', '#F7E26B', '#2F484E', '#44891A', '#2FD47A',
  '#A3CE27', '#1B2632', '#005784', '#31A2F2', '#3CB4F0', '#B2DCEF', '#6A4BA3', '#A879F4',
];

const ZOOM_MINIMO = 4;
const ZOOM_MAXIMO = 48;

// Editor de lienzo: pintamos y borramos en el navegador y "Guardar" manda el lienzo completo al
// backend, que lo carga en la Matriz Dispersa (PUT /api/obras/{id}/pixeles). Solo los borradores
// se pueden editar; las demás obras se abren en modo de solo lectura.
@Component({
  selector: 'app-editor',
  imports: [FormsModule, RouterLink, InsigniaEstado, CuadriculaLienzo, VisorSvg],
  templateUrl: './editor.html',
  styleUrl: './editor.css',
  host: {
    '(document:keydown)': 'alPresionarTecla($event)',
    '(window:beforeunload)': 'antesDeCerrar($event)',
  },
})
export class Editor implements ConCambiosPendientes {
  private readonly obras = inject(ObrasService);
  private readonly notificaciones = inject(NotificacionesService);
  private readonly router = inject(Router);

  // El :id de la ruta (withComponentInputBinding).
  readonly id = input.required<string>();

  protected readonly herramientas = HERRAMIENTAS;
  protected readonly paleta = PALETA;

  protected readonly obra = signal<Obra | null>(null);
  protected readonly error = signal<string | null>(null);
  protected readonly ocupado = signal<string | null>(null);

  // Los píxeles viven en un Map que mutamos; "version" avisa a la cuadrícula que lo redibuje.
  protected mapa: MapaPixeles = new Map();
  private historial = new HistorialLienzo(this.mapa);
  protected readonly version = signal(0);
  protected readonly sinGuardar = signal(false);

  protected readonly alto = signal(16);
  protected readonly ancho = signal(16);
  protected readonly herramienta = signal<Herramienta>('lapiz');
  protected readonly color = signal('#000000');
  protected readonly recientes = signal<string[]>([]);
  protected readonly zoom = signal(16);
  protected readonly cuadricula = signal(true);
  protected readonly posicion = signal<Celda | null>(null);
  protected readonly mostrarGrafico = signal(false);

  protected readonly editable = computed(() => this.obra()?.editable ?? false);
  protected readonly cursor = computed(() => HERRAMIENTAS.find((h) => h.id === this.herramienta())?.cursor ?? 'crosshair');
  protected readonly cantidadPixeles = computed(() => (this.version(), this.mapa.size));
  protected readonly coloresLienzo = computed(() => (this.version(), coloresUsados(this.mapa).slice(0, 16)));
  protected readonly colorEnPosicion = computed(() => {
    this.version();
    const celda = this.posicion();
    return celda ? (this.mapa.get(clave(celda.fila, celda.columna)) ?? null) : null;
  });
  protected readonly puedeDeshacer = computed(() => (this.version(), this.historial.puedeDeshacer));
  protected readonly puedeRehacer = computed(() => (this.version(), this.historial.puedeRehacer));
  protected readonly solicitudGrafico = signal<SolicitudReporte>({ tipo: 'matriz', idObra: 0 });
  // Limitamos el zoom para que el canvas no pase de ~8000 px de lado (límite de los navegadores).
  protected readonly zoomMaximo = computed(() => {
    const lado = Math.max(this.alto(), this.ancho(), 1) * (window.devicePixelRatio || 1);
    return Math.max(ZOOM_MINIMO, Math.min(ZOOM_MAXIMO, Math.floor(8000 / lado)));
  });

  // Herramienta a la que volvemos después de usar el gotero.
  private herramientaAnterior: Herramienta = 'lapiz';

  constructor() {
    effect(() => {
      const id = Number(this.id());
      untracked(() => this.cargar(id));
    });
  }

  tieneCambiosPendientes(): boolean {
    return this.sinGuardar();
  }

  // ---- Carga ----

  private cargar(id: number): void {
    this.obra.set(null);
    this.error.set(null);
    if (!Number.isInteger(id) || id < 1) {
      this.error.set('El id de la obra no es válido.');
      return;
    }
    this.obras.obtener(id).subscribe({
      next: (obra) => this.mostrar(obra, true),
      error: (error: unknown) => this.error.set(mensajeDeError(error)),
    });
  }

  private mostrar(obra: Obra, reiniciar: boolean): void {
    this.obra.set(obra);
    this.solicitudGrafico.set({ tipo: 'matriz', idObra: obra.id });
    if (!reiniciar) return;
    this.mapa = aplanarLienzo(obra.lienzo);
    this.historial = new HistorialLienzo(this.mapa);
    this.alto.set(Math.max(obra.alto, 1));
    this.ancho.set(Math.max(obra.ancho, 1));
    // Ajustamos el zoom para que el lienzo entero quepa en unos 640 px.
    const ajuste = Math.floor(640 / Math.max(obra.alto, obra.ancho, 1));
    this.zoom.set(Math.max(ZOOM_MINIMO, Math.min(this.zoomMaximo(), ajuste)));
    const usados = coloresUsados(this.mapa);
    if (usados.length > 0) this.color.set(usados[0]);
    this.sinGuardar.set(false);
    this.version.update((v) => v + 1);
  }

  // ---- Pintura ----

  protected alIniciarTrazo(evento: EventoTrazo): void {
    const celda = evento.celdas[0];
    const herramienta = evento.secundario ? 'borrador' : this.herramienta();
    if (herramienta === 'gotero') {
      const color = this.mapa.get(clave(celda.fila, celda.columna));
      if (color) this.elegirColor(color);
      this.herramienta.set(this.herramientaAnterior);
      return;
    }
    this.historial.abrirPaso();
    if (herramienta === 'relleno') {
      for (const k of celdasDeRelleno(this.mapa, celda, this.alto(), this.ancho())) {
        this.historial.cambiar(k, this.color());
      }
      this.terminarPaso();
      return;
    }
    this.pintar(evento.celdas, herramienta);
  }

  protected alMoverTrazo(evento: EventoTrazo): void {
    const herramienta = evento.secundario ? 'borrador' : this.herramienta();
    if (herramienta === 'lapiz' || herramienta === 'borrador') this.pintar(evento.celdas, herramienta);
  }

  protected alTerminarTrazo(): void {
    this.terminarPaso();
  }

  private pintar(celdas: Celda[], herramienta: 'lapiz' | 'borrador'): void {
    let cambio = false;
    for (const { fila, columna } of celdas) {
      if (fila < 0 || columna < 0 || fila >= this.alto() || columna >= this.ancho()) continue;
      const color = herramienta === 'lapiz' ? this.color() : undefined;
      cambio = this.historial.cambiar(clave(fila, columna), color) || cambio;
    }
    if (cambio) this.huboCambios();
  }

  private terminarPaso(): void {
    this.historial.cerrarPaso();
    this.huboCambios();
  }

  private huboCambios(): void {
    this.version.update((v) => v + 1);
    if (this.historial.puedeDeshacer) this.sinGuardar.set(true);
  }

  protected elegirHerramienta(herramienta: Herramienta): void {
    if (herramienta === 'gotero' && this.herramienta() !== 'gotero') this.herramientaAnterior = this.herramienta();
    this.herramienta.set(herramienta);
  }

  protected elegirColor(color: string): void {
    const normalizado = normalizarColor(color);
    if (normalizado === null) return;
    this.color.set(normalizado);
    if (this.herramienta() === 'borrador') this.herramienta.set('lapiz');
    this.recientes.update((lista) => [normalizado, ...lista.filter((c) => c !== normalizado)].slice(0, 8));
  }

  protected escribirColor(texto: string): void {
    const conAlmohadilla = texto.startsWith('#') ? texto : `#${texto}`;
    if (normalizarColor(conAlmohadilla) !== null) this.elegirColor(conAlmohadilla);
  }

  protected deshacer(): void {
    if (this.historial.deshacer()) this.huboCambios();
  }

  protected rehacer(): void {
    if (this.historial.rehacer()) this.huboCambios();
  }

  protected cambiarZoom(paso: number): void {
    this.zoom.update((zoom) => Math.max(ZOOM_MINIMO, Math.min(this.zoomMaximo(), zoom + paso)));
  }

  protected async limpiar(): Promise<void> {
    if (this.mapa.size === 0) return;
    const confirmado = await this.notificaciones.confirmar({
      titulo: 'Limpiar lienzo',
      mensaje: `Borramos los ${this.mapa.size} píxeles del lienzo. Puedes deshacerlo con Ctrl+Z mientras no salgas.`,
      aceptar: 'Limpiar',
      peligro: true,
    });
    if (!confirmado) return;
    this.historial.abrirPaso();
    for (const k of [...this.mapa.keys()]) this.historial.cambiar(k, undefined);
    this.terminarPaso();
  }

  // Importamos un JSON de capas dentro del editor: encima del dibujo o reemplazándolo.
  protected async importar(evento: Event, reemplazar: boolean): Promise<void> {
    const entrada = evento.target as HTMLInputElement;
    const archivo = entrada.files?.[0];
    entrada.value = '';
    if (!archivo) return;
    try {
      const lectura = leerLienzoJson(await archivo.text());
      this.historial.abrirPaso();
      if (reemplazar) {
        for (const k of [...this.mapa.keys()]) {
          if (!lectura.mapa.has(k)) this.historial.cambiar(k, undefined);
        }
      }
      for (const [k, color] of lectura.mapa) this.historial.cambiar(k, color);
      // Si el archivo pinta fuera del lienzo, lo agrandamos (el backend hará lo mismo al guardar).
      this.alto.update((alto) => Math.min(TAMANO_MAXIMO, Math.max(alto, lectura.alto)));
      this.ancho.update((ancho) => Math.min(TAMANO_MAXIMO, Math.max(ancho, lectura.ancho)));
      this.terminarPaso();
      this.notificaciones.info(
        `Importamos ${lectura.mapa.size} píxel(es) de ${archivo.name}. Recuerda guardar.`,
      );
    } catch (error) {
      this.notificaciones.error((error as Error).message);
    }
  }

  // ---- Acciones con el backend ----

  protected guardar(): void {
    this.guardarSiHaceFalta().subscribe({
      next: () => undefined,
      error: (error: unknown) => this.fallo(error),
    });
  }

  protected exportar(): void {
    const obra = this.obra();
    if (obra === null) return;
    // Exportar descarga lo que tiene el backend, así que guardamos antes si hay cambios.
    this.guardarSiHaceFalta()
      .pipe(
        tap(() => this.ocupado.set('exportar')),
        switchMap(() => this.obras.exportar(obra.id)),
      )
      .subscribe({
        next: (archivo) => {
          descargarArchivo(archivo.contenido, archivo.nombre);
          this.notificaciones.exito(`Descargamos ${archivo.nombre}`);
          this.ocupado.set(null);
        },
        error: (error: unknown) => this.fallo(error),
      });
  }

  protected async enviar(): Promise<void> {
    const obra = this.obra();
    if (obra === null) return;
    const confirmado = await this.notificaciones.confirmar({
      titulo: 'Enviar a revisión',
      mensaje:
        (this.sinGuardar() ? 'Primero guardamos tus cambios. ' : '') +
        `¿Enviamos "${obra.nombre}" al administrador? Después ya no podrás editarla.`,
      aceptar: 'Enviar',
    });
    if (!confirmado) return;
    this.guardarSiHaceFalta()
      .pipe(
        tap(() => this.ocupado.set('enviar')),
        switchMap(() => this.obras.enviarARevision(obra.id)),
      )
      .subscribe({
        next: (actualizada) => {
          this.mostrar(actualizada, false);
          this.historial.limpiar();
          this.version.update((v) => v + 1);
          this.notificaciones.exito(`${actualizada.codigo} quedó En revisión`);
          this.ocupado.set(null);
        },
        error: (error: unknown) => this.fallo(error),
      });
  }

  protected async eliminar(): Promise<void> {
    const obra = this.obra();
    if (obra === null) return;
    const confirmado = await this.notificaciones.confirmar({
      titulo: 'Eliminar borrador',
      mensaje: `¿Eliminamos "${obra.nombre}" (${obra.codigo})? No se puede deshacer.`,
      aceptar: 'Eliminar',
      peligro: true,
    });
    if (!confirmado) return;
    this.ocupado.set('eliminar');
    this.obras.eliminar(obra.id).subscribe({
      next: (resultado) => {
        this.sinGuardar.set(false);
        this.notificaciones.exito(resultado.mensaje);
        void this.router.navigateByUrl('/artista/galeria');
      },
      error: (error: unknown) => this.fallo(error),
    });
  }

  protected alternarGrafico(): void {
    this.mostrarGrafico.update((visible) => !visible);
  }

  private guardarSiHaceFalta(): Observable<unknown> {
    const obra = this.obra();
    if (obra === null || !obra.editable || !this.sinGuardar()) return of(null);
    this.ocupado.set('guardar');
    // Recordamos la versión que mandamos: si el usuario sigue pintando mientras guardamos,
    // esos trazos nuevos siguen marcados como pendientes.
    const versionEnviada = this.version();
    return this.obras.guardarLienzo(obra.id, mapaALienzo(this.mapa)).pipe(
      tap((guardada) => {
        this.mostrar(guardada, false);
        if (this.version() === versionEnviada) this.sinGuardar.set(false);
        this.ocupado.set(null);
        this.notificaciones.exito(`Guardamos ${guardada.codigo} con ${guardada.pixeles} píxel(es)`);
      }),
    );
  }

  private fallo(error: unknown): void {
    this.notificaciones.error(mensajeDeError(error));
    this.ocupado.set(null);
  }

  // ---- Teclado y salida ----

  protected alPresionarTecla(evento: KeyboardEvent): void {
    const destino = evento.target as HTMLElement | null;
    if (destino && ['INPUT', 'TEXTAREA', 'SELECT'].includes(destino.tagName)) return;
    if (document.querySelector('dialog[open]')) return;
    const tecla = evento.key.toLowerCase();
    const control = evento.ctrlKey || evento.metaKey;

    if (control && tecla === 's') {
      evento.preventDefault();
      if (this.editable()) this.guardar();
      return;
    }
    if (!this.editable()) return;
    if (control && tecla === 'z') {
      evento.preventDefault();
      if (evento.shiftKey) this.rehacer();
      else this.deshacer();
    } else if (control && tecla === 'y') {
      evento.preventDefault();
      this.rehacer();
    } else if (!control && !evento.altKey) {
      const elegida = HERRAMIENTAS.find((h) => h.tecla.toLowerCase() === tecla);
      if (elegida) this.elegirHerramienta(elegida.id);
      else if (tecla === '+' || tecla === '=') this.cambiarZoom(2);
      else if (tecla === '-') this.cambiarZoom(-2);
    }
  }

  protected antesDeCerrar(evento: BeforeUnloadEvent): void {
    // El navegador muestra su propio aviso de "cambios sin guardar".
    if (this.sinGuardar()) evento.preventDefault();
  }
}

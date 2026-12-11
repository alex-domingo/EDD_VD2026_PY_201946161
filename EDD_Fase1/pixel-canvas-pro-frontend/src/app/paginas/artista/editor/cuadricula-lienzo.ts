import { Component, ElementRef, computed, effect, input, output, signal, viewChild } from '@angular/core';

import { Celda, MapaPixeles, celdasDeLinea, dibujarPixeles } from '../../../compartido/lienzo/lienzo';

// Trazo con el mouse o el dedo: "secundario" es el botón derecho, que el editor usa para borrar.
export interface EventoTrazo {
  celdas: Celda[];
  secundario: boolean;
}

// La cuadrícula del editor. Dibujamos en un <canvas> (un lienzo de 1024 x 1024 tendría un millón de celdas,
// demasiadas para el DOM) y traducimos el puntero a (fila, columna). La lógica de cada herramienta
// vive en el editor; aquí solo avisamos qué celdas tocó el trazo.
@Component({
  selector: 'app-cuadricula-lienzo',
  template: `
    <div class="marco" [style.width.px]="anchoPx()" [style.height.px]="altoPx()">
      <canvas #canvas class="lienzo" [class.solo-lectura]="soloLectura()" [style.cursor]="cursor()"
              [style.background-size]="tamano() * 2 + 'px ' + tamano() * 2 + 'px'"
              (pointerdown)="alPresionar($event)" (pointermove)="alMover($event)"
              (pointerup)="alSoltar($event)" (pointercancel)="alSoltar($event)" (pointerleave)="alSalir()"
              (contextmenu)="$event.preventDefault()"></canvas>
      @if (hover(); as celda) {
        <div class="marca-celda" aria-hidden="true" [style.width.px]="tamano()" [style.height.px]="tamano()"
             [style.left.px]="celda.columna * tamano()" [style.top.px]="celda.fila * tamano()"></div>
      }
    </div>
  `,
  styles: `
    :host { display: inline-block; }
    .marco { position: relative; border: var(--borde); box-shadow: var(--sombra); box-sizing: content-box; }
    .lienzo {
      display: block;
      width: 100%;
      height: 100%;
      touch-action: none;
      /* Fondo de tablero: cada cuadro mide lo mismo que una celda y marca las celdas vacías. */
      background: repeating-conic-gradient(#e6e4de 0 25%, #ffffff 0 50%);
    }
    .lienzo.solo-lectura { cursor: default !important; }
    .marca-celda {
      position: absolute;
      outline: 2px solid var(--negro);
      box-shadow: inset 0 0 0 1px var(--blanco);
      pointer-events: none;
    }
  `,
})
export class CuadriculaLienzo {
  readonly mapa = input.required<MapaPixeles>();
  // El editor cambia el mismo Map; la versión nos avisa que hay que volver a dibujar.
  readonly version = input(0);
  readonly alto = input.required<number>();
  readonly ancho = input.required<number>();
  // Lado de cada celda en píxeles de pantalla.
  readonly tamano = input(16);
  readonly mostrarCuadricula = input(true);
  readonly soloLectura = input(false);
  readonly cursor = input('crosshair');

  readonly trazoInicio = output<EventoTrazo>();
  readonly trazoMover = output<EventoTrazo>();
  readonly trazoFin = output<void>();
  readonly posicion = output<Celda | null>();

  protected readonly hover = signal<Celda | null>(null);
  protected readonly anchoPx = computed(() => this.ancho() * this.tamano());
  protected readonly altoPx = computed(() => this.alto() * this.tamano());

  private readonly canvas = viewChild.required<ElementRef<HTMLCanvasElement>>('canvas');
  private ultima: Celda | null = null;
  private secundario = false;

  constructor() {
    effect(() => this.dibujar());
  }

  protected alPresionar(evento: PointerEvent): void {
    if (this.soloLectura() || (evento.button !== 0 && evento.button !== 2)) return;
    const celda = this.celdaDe(evento);
    if (celda === null) return;
    evento.preventDefault();
    this.canvas().nativeElement.setPointerCapture(evento.pointerId);
    this.ultima = celda;
    this.secundario = evento.button === 2;
    this.trazoInicio.emit({ celdas: [celda], secundario: this.secundario });
  }

  protected alMover(evento: PointerEvent): void {
    const celda = this.celdaDe(evento);
    this.marcar(celda);
    if (this.ultima === null || celda === null) return;
    if (celda.fila === this.ultima.fila && celda.columna === this.ultima.columna) return;
    // Rellenamos el hueco entre la posición anterior y la actual (sin repetir la anterior).
    const celdas = celdasDeLinea(this.ultima, celda).slice(1);
    this.ultima = celda;
    this.trazoMover.emit({ celdas, secundario: this.secundario });
  }

  protected alSoltar(evento: PointerEvent): void {
    if (this.ultima === null) return;
    this.ultima = null;
    const lienzo = this.canvas().nativeElement;
    if (lienzo.hasPointerCapture(evento.pointerId)) lienzo.releasePointerCapture(evento.pointerId);
    this.trazoFin.emit();
  }

  protected alSalir(): void {
    if (this.ultima === null) this.marcar(null);
  }

  private marcar(celda: Celda | null): void {
    const anterior = this.hover();
    if (anterior?.fila === celda?.fila && anterior?.columna === celda?.columna) return;
    this.hover.set(celda);
    this.posicion.emit(celda);
  }

  // Convertimos la posición del puntero en (fila, columna); null si cae fuera del lienzo.
  private celdaDe(evento: PointerEvent): Celda | null {
    const caja = this.canvas().nativeElement.getBoundingClientRect();
    const columna = Math.floor(((evento.clientX - caja.left) / caja.width) * this.ancho());
    const fila = Math.floor(((evento.clientY - caja.top) / caja.height) * this.alto());
    if (fila < 0 || columna < 0 || fila >= this.alto() || columna >= this.ancho()) return null;
    return { fila, columna };
  }

  private dibujar(): void {
    const mapa = this.mapa();
    this.version();
    const tamano = this.tamano();
    const alto = this.alto();
    const ancho = this.ancho();
    const cuadricula = this.mostrarCuadricula();

    // Multiplicamos por devicePixelRatio para que se vea nítido en pantallas de alta densidad.
    const densidad = window.devicePixelRatio || 1;
    const lienzo = this.canvas().nativeElement;
    lienzo.width = Math.round(ancho * tamano * densidad);
    lienzo.height = Math.round(alto * tamano * densidad);
    const contexto = lienzo.getContext('2d');
    if (contexto === null) return;
    contexto.setTransform(densidad, 0, 0, densidad, 0, 0);
    contexto.clearRect(0, 0, ancho * tamano, alto * tamano);
    dibujarPixeles(contexto, mapa, tamano);

    if (!cuadricula || tamano < 6) return;
    // Líneas finas en cada celda y una más marcada cada 8, como en papel cuadriculado.
    for (let i = 0; i <= Math.max(alto, ancho); i++) {
      const fuerte = i % 8 === 0;
      contexto.fillStyle = fuerte ? 'rgb(0 0 0 / 35%)' : 'rgb(0 0 0 / 12%)';
      const grosor = fuerte ? 1.5 : 1;
      if (i <= ancho) contexto.fillRect(i * tamano - grosor / 2, 0, grosor, alto * tamano);
      if (i <= alto) contexto.fillRect(0, i * tamano - grosor / 2, ancho * tamano, grosor);
    }
  }
}

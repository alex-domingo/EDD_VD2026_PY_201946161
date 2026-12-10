import { Component, ElementRef, effect, input, viewChild } from '@angular/core';

import { MapaPixeles, dibujarPixeles } from './lienzo';

// Vista previa de un lienzo. Dibujamos cada celda como 1 píxel del canvas y dejamos que el CSS lo
// agrande con image-rendering: pixelated, así se ve nítido a cualquier tamaño.
@Component({
  selector: 'app-miniatura-lienzo',
  template: `
    <div class="marco">
      <canvas #canvas [attr.aria-label]="etiqueta()" role="img"></canvas>
      @if (mapa() === null) {
        <span class="cargando pixel">···</span>
      } @else if (mapa()!.size === 0) {
        <span class="vacio pixel">Lienzo vacío</span>
      }
    </div>
  `,
  styles: `
    :host { display: block; width: 100%; height: 100%; }
    .marco { position: relative; width: 100%; height: 100%; }
    /* object-fit conserva la proporción del lienzo; el fondo blanco del canvas marca su borde. */
    canvas {
      display: block;
      width: 100%;
      height: 100%;
      object-fit: contain;
      image-rendering: pixelated;
      filter: drop-shadow(2px 0 0 var(--negro)) drop-shadow(-2px 0 0 var(--negro))
        drop-shadow(0 2px 0 var(--negro)) drop-shadow(0 -2px 0 var(--negro));
    }
    .cargando, .vacio {
      position: absolute;
      top: 50%;
      left: 50%;
      transform: translate(-50%, -50%);
      white-space: nowrap;
      padding: 0.1rem 0.4rem;
      background: var(--blanco);
      border: 2px solid var(--negro);
      font-size: 0.7rem;
      text-transform: uppercase;
    }
  `,
})
export class MiniaturaLienzo {
  // null mientras el lienzo se carga.
  readonly mapa = input<MapaPixeles | null>(null);
  readonly alto = input.required<number>();
  readonly ancho = input.required<number>();
  readonly etiqueta = input('Vista previa del lienzo');
  // Cambia cuando el mapa se modifica en el mismo objeto (el editor reutiliza el Map).
  readonly version = input(0);

  private readonly canvas = viewChild.required<ElementRef<HTMLCanvasElement>>('canvas');

  constructor() {
    effect(() => {
      const mapa = this.mapa();
      this.version();
      const lienzo = this.canvas().nativeElement;
      // Cambiar el tamaño del canvas lo limpia, así que lo fijamos aquí, justo antes de dibujar.
      lienzo.width = Math.max(this.ancho(), 1);
      lienzo.height = Math.max(this.alto(), 1);
      const contexto = lienzo.getContext('2d');
      if (contexto === null) return;
      contexto.fillStyle = '#FFFFFF';
      contexto.fillRect(0, 0, lienzo.width, lienzo.height);
      if (mapa) dibujarPixeles(contexto, mapa, 1);
    });
  }
}

import { Component, input } from '@angular/core';

import { RutaEnvio } from '../../../core/modelos';

// La ruta más corta que calculó Dijkstra, parada por parada con los km acumulados.
@Component({
  selector: 'app-ruta-envio',
  template: `
    <p class="total">
      <span class="pixel">{{ ruta().distanciaTexto }}</span>
      @if (ruta().paradas.length > 1) {
        de {{ ruta().origen }} a {{ ruta().destino }}, por la ruta más corta
      } @else {
        La obra ya está en {{ ruta().destino }}: no hay que recorrer ninguna ruta
      }
    </p>
    @if (ruta().paradas.length > 1) {
      <ol class="paradas">
        @for (parada of ruta().paradas; track parada.departamento) {
          <li>
            <strong>{{ parada.departamento }}</strong>
            <span class="pixel">{{ $first ? 'Salida' : parada.distanciaTexto }}</span>
          </li>
        }
      </ol>
    }
  `,
  styles: `
    :host { display: block; }
    .total { margin: 0; font-weight: 500; }
    .total .pixel { margin-right: var(--espacio-1); padding: 0.1rem 0.5rem; border: 2px solid var(--negro); background: var(--verde); }
    .paradas { margin: var(--espacio-3) 0 0; padding: 0; list-style: none; }
    .paradas li { position: relative; display: flex; justify-content: space-between; gap: var(--espacio-3); padding: 0 0 var(--espacio-3) 1.75rem; }
    .paradas li:last-child { padding-bottom: 0; }
    .paradas .pixel { font-size: 0.8rem; }
    /* Un cuadro por parada, unidos por una línea; el del destino es naranja, como en el gráfico. */
    .paradas li::before { content: ''; position: absolute; z-index: 1; top: 0.2rem; left: 0; width: 1rem; height: 1rem; border: 2px solid var(--negro); background: var(--blanco); }
    .paradas li:first-child::before { background: var(--verde); }
    .paradas li:last-child::before { background: #ffb38a; }
    .paradas li:not(:last-child)::after { content: ''; position: absolute; top: 0.6rem; bottom: -0.6rem; left: calc(0.5rem - 1.5px); width: 3px; background: var(--negro); }
  `,
})
export class RutaEnvioVista {
  readonly ruta = input.required<RutaEnvio>();
}

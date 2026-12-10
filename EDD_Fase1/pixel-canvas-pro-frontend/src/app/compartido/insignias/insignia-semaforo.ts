import { Component, computed, input } from '@angular/core';

import { Semaforo } from '../../core/modelos';

// Pastilla con el color del semáforo del artista (los mismos colores que usa el reporte del BST).
@Component({
  selector: 'app-insignia-semaforo',
  template: `<span [class]="'insignia semaforo-' + clase()" [title]="titulo()">
    <span class="punto"></span>{{ texto() }}
  </span>`,
})
export class InsigniaSemaforo {
  readonly semaforo = input.required<Semaforo>();
  readonly aprobadas = input<number | null>(null);

  protected readonly clase = computed(() => this.semaforo().toLowerCase().replace('_', '-'));
  protected readonly texto = computed(() => {
    switch (this.semaforo()) {
      case 'AMARILLO': return 'Amarillo';
      case 'AZUL': return 'Azul';
      case 'VERDE': return 'Verde';
      default: return 'N/A';
    }
  });
  protected readonly titulo = computed(() => {
    const aprobadas = this.aprobadas();
    return aprobadas === null ? 'Sin cartera de obras' : `${aprobadas} obra(s) aprobada(s)`;
  });
}

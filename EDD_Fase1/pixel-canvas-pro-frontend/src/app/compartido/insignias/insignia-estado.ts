import { Component, computed, input } from '@angular/core';

import { EstadoObra } from '../../core/modelos';

const TEXTOS: Record<EstadoObra, string> = {
  BORRADOR: 'Borrador',
  EN_REVISION: 'En revisión',
  ACEPTADO: 'Aceptado',
  RECHAZADO: 'Rechazado',
};

// Pastilla con el estado de una obra; la usan la galería y el panel del administrador.
@Component({
  selector: 'app-insignia-estado',
  template: `<span [class]="'insignia estado-' + clase()">{{ texto() }}</span>`,
})
export class InsigniaEstado {
  readonly estado = input.required<EstadoObra>();

  protected readonly clase = computed(() => this.estado().toLowerCase().replace('_', '-'));
  protected readonly texto = computed(() => TEXTOS[this.estado()] ?? this.estado());
}

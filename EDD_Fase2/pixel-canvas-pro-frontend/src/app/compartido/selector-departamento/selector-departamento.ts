import { Component, inject, input, model, signal } from '@angular/core';
import { FormsModule } from '@angular/forms';

import { mensajeDeError } from '../../core/modelos';
import { RedVialService } from '../../core/servicios/red-vial.service';

// Lista para elegir un departamento de la red vial que cargó el administrador. La usan el artista (de
// dónde sale su obra) y el cliente (a dónde se la enviamos).
@Component({
  selector: 'app-selector-departamento',
  imports: [FormsModule],
  template: `
    <label class="campo">
      <span>{{ etiqueta() }}</span>
      <select name="departamento" [ngModel]="valor()" (ngModelChange)="valor.set($event)"
              [disabled]="deshabilitado() || departamentos().length === 0">
        <option value="" disabled>Elige un departamento</option>
        @for (departamento of departamentos(); track departamento) {
          <option [value]="departamento">{{ departamento }}</option>
        }
      </select>
      @if (error(); as mensaje) {
        <small class="campo-error" role="alert">{{ mensaje }}</small>
      }
    </label>
  `,
})
export class SelectorDepartamento {
  readonly etiqueta = input('Departamento');
  readonly deshabilitado = input(false);
  // "" mientras no se elige ninguno.
  readonly valor = model('');

  protected readonly departamentos = signal<string[]>([]);
  protected readonly error = signal<string | null>(null);

  constructor() {
    inject(RedVialService).departamentos().subscribe({
      next: (nombres) => {
        this.departamentos.set(nombres.sort((a, b) => a.localeCompare(b, 'es')));
        if (nombres.length === 0) this.error.set('El administrador todavía no carga las rutas entre departamentos.');
      },
      error: (error: unknown) => this.error.set(mensajeDeError(error)),
    });
  }
}

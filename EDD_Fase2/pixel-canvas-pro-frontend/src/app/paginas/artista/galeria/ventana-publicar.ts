import { Component, ElementRef, effect, inject, input, output, signal, viewChild } from '@angular/core';
import { FormsModule } from '@angular/forms';

import { SelectorDepartamento } from '../../../compartido/selector-departamento/selector-departamento';
import { ResumenObra, mensajeDeError } from '../../../core/modelos';
import { ObrasService } from '../../../core/servicios/obras.service';

// Ventana para poner en venta una obra aceptada: pedimos el precio y el departamento del que sale.
// Se abre al crearse, así que la galería solo la dibuja mientras hay una obra por publicar.
@Component({
  selector: 'app-ventana-publicar',
  imports: [FormsModule, SelectorDepartamento],
  template: `
    <dialog #ventana class="ventana" (cancel)="$event.preventDefault(); cerrar()">
      <header class="ventana-cabecera"><h2>Publicar {{ obra().codigo }}</h2></header>
      <form (submit)="$event.preventDefault(); publicar()">
        <div class="ventana-cuerpo campos">
          <p>Ponemos <strong>{{ obra().nombre }}</strong> a la venta en el Marketplace.</p>
          <label class="campo">
            <span>Precio (Q)</span>
            <input name="precio" inputmode="decimal" autocomplete="off" placeholder="125.50" [ngModel]="precio()"
                   (ngModelChange)="precio.set($event)" />
          </label>
          <app-selector-departamento etiqueta="Departamento de origen" [(valor)]="departamento" />
          <p class="alerta alerta-info">Cada obra se publica una sola vez: después no podrás cambiar el precio ni el departamento.</p>
          @if (error(); as mensaje) {
            <p class="alerta alerta-error" role="alert">{{ mensaje }}</p>
          }
        </div>
        <footer class="ventana-acciones">
          <button type="button" class="boton" (click)="cerrar()" [disabled]="publicando()">Cancelar</button>
          <button type="submit" class="boton boton-primario"
                  [disabled]="precio().trim() === '' || departamento() === '' || publicando()">
            {{ publicando() ? 'Publicando…' : '◆ Publicar' }}
          </button>
        </footer>
      </form>
    </dialog>
  `,
  styles: `
    .campos { display: grid; gap: var(--espacio-3); }
    .campos p { margin: 0; }
  `,
})
export class VentanaPublicar {
  private readonly obras = inject(ObrasService);

  readonly obra = input.required<ResumenObra>();
  readonly publicada = output<ResumenObra>();
  readonly cerrada = output<void>();

  protected readonly precio = signal('');
  protected readonly departamento = signal('');
  protected readonly publicando = signal(false);
  protected readonly error = signal<string | null>(null);
  private readonly ventana = viewChild.required<ElementRef<HTMLDialogElement>>('ventana');

  constructor() {
    effect(() => this.ventana().nativeElement.showModal());
  }

  // Mientras publicamos no dejamos cerrar, para no perder la respuesta.
  protected cerrar(): void {
    if (!this.publicando()) this.cerrada.emit();
  }

  // El backend valida el precio y explica qué está mal.
  protected publicar(): void {
    this.publicando.set(true);
    this.error.set(null);
    const datos = { precio: this.precio().trim(), departamento: this.departamento() };
    this.obras.publicar(this.obra().id, datos).subscribe({
      next: (obra) => this.publicada.emit(obra),
      error: (error: unknown) => {
        this.error.set(mensajeDeError(error));
        this.publicando.set(false);
      },
    });
  }
}

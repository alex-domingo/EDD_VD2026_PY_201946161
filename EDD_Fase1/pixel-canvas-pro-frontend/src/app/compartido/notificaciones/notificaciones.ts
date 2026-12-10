import { Component, ElementRef, effect, inject, viewChild } from '@angular/core';

import { NotificacionesService } from './notificaciones.service';

// Dibujamos los avisos flotantes y la ventana de confirmación. La colocamos una sola vez, en LayoutPanel.
@Component({
  selector: 'app-notificaciones',
  template: `
    <div class="avisos" aria-live="polite">
      @for (aviso of servicio.avisos(); track aviso.id) {
        <div class="aviso" [class]="'aviso aviso-' + aviso.tipo" role="status">
          <span class="aviso-icono pixel" aria-hidden="true">
            {{ aviso.tipo === 'exito' ? '✓' : aviso.tipo === 'error' ? '!' : 'i' }}
          </span>
          <span class="aviso-texto">{{ aviso.texto }}</span>
          <button type="button" class="aviso-cerrar" (click)="servicio.cerrarAviso(aviso.id)" aria-label="Cerrar aviso">×</button>
        </div>
      }
    </div>

    <dialog #dialogo class="ventana" (cancel)="$event.preventDefault(); servicio.responder(false)">
      @if (servicio.confirmacion(); as pregunta) {
        <header class="ventana-cabecera" [class.peligro]="pregunta.peligro">
          <h2>{{ pregunta.titulo }}</h2>
        </header>
        <p class="ventana-mensaje">{{ pregunta.mensaje }}</p>
        <footer class="ventana-acciones">
          <button type="button" class="boton" (click)="servicio.responder(false)">
            {{ pregunta.cancelar ?? 'Cancelar' }}
          </button>
          <button type="button" class="boton" [class.boton-peligro]="pregunta.peligro"
                  [class.boton-primario]="!pregunta.peligro" (click)="servicio.responder(true)" autofocus>
            {{ pregunta.aceptar ?? 'Aceptar' }}
          </button>
        </footer>
      }
    </dialog>
  `,
  styles: `
    .avisos {
      position: fixed;
      right: var(--espacio-4);
      bottom: var(--espacio-4);
      z-index: 50;
      display: flex;
      flex-direction: column;
      gap: var(--espacio-2);
      width: min(24rem, calc(100vw - 2rem));
    }
    .aviso {
      display: flex;
      align-items: flex-start;
      gap: var(--espacio-2);
      padding: var(--espacio-2) var(--espacio-3);
      border: var(--borde);
      background: var(--blanco);
      box-shadow: var(--sombra-chica);
      font-weight: 500;
      animation: entrar 0.15s steps(3);
    }
    .aviso-exito { background: #ccf5dc; }
    .aviso-error { background: #ffd6d3; }
    .aviso-info { background: #d4efff; }
    .aviso-icono {
      flex: none;
      display: grid;
      place-items: center;
      width: 1.4rem;
      height: 1.4rem;
      background: var(--negro);
      color: var(--blanco);
      font-size: 0.8rem;
    }
    .aviso-texto { flex: 1; }
    .aviso-cerrar { border: none; background: none; font-size: 1.2rem; line-height: 1; cursor: pointer; }
    @keyframes entrar { from { transform: translateY(12px); opacity: 0; } }
  `,
})
export class Notificaciones {
  protected readonly servicio = inject(NotificacionesService);
  private readonly dialogo = viewChild.required<ElementRef<HTMLDialogElement>>('dialogo');

  constructor() {
    // Abrimos el <dialog> como modal cuando hay una pregunta y lo cerramos cuando se responde.
    effect(() => {
      const abierta = this.servicio.confirmacion() !== null;
      const dialogo = this.dialogo().nativeElement;
      if (abierta && !dialogo.open) dialogo.showModal();
      if (!abierta && dialogo.open) dialogo.close();
    });
  }
}

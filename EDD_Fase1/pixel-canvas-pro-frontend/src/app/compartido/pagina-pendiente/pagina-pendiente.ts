import { Component, inject } from '@angular/core';
import { toSignal } from '@angular/core/rxjs-interop';
import { ActivatedRoute } from '@angular/router';
import { map } from 'rxjs';

interface DatosPendiente {
  titulo?: string;
  fase?: number;
  descripcion?: string;
}

// Marcador para las pantallas que construimos en las fases 9 y 10. Lee el texto de la ruta.
@Component({
  selector: 'app-pagina-pendiente',
  template: `
    <h1>{{ datos().titulo }}</h1>
    <section class="tarjeta tarjeta-color fondo-amarillo pendiente">
      <p class="pixel aviso">En construcción</p>
      <p>{{ datos().descripcion }}</p>
      @if (datos().fase) {
        <p class="fase">Esta pantalla se completa en la Fase {{ datos().fase }}.</p>
      }
    </section>
  `,
  styles: `
    .pendiente { max-width: 44rem; font-size: 1.1rem; font-weight: 500; }
    .aviso { margin: 0; font-size: 1.4rem; text-transform: uppercase; }
    .fase { margin-bottom: 0; font-family: var(--fuente-pixel); font-size: 0.85rem; text-transform: uppercase; }
  `,
})
export class PaginaPendiente {
  protected readonly datos = toSignal(
    inject(ActivatedRoute).data.pipe(map((datos) => datos as DatosPendiente)),
    { initialValue: {} as DatosPendiente },
  );
}

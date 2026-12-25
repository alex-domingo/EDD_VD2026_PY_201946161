import { Component, computed, effect, inject, input, linkedSignal, signal, untracked } from '@angular/core';
import { FormsModule } from '@angular/forms';
import { ActivatedRoute, Router, RouterLink } from '@angular/router';
import { Subscription, from, mergeMap } from 'rxjs';

import { MapaPixeles, aplanarLienzo } from '../../../compartido/lienzo/lienzo';
import { MiniaturaLienzo } from '../../../compartido/lienzo/miniatura-lienzo';
import { ResumenObra, mensajeDeError } from '../../../core/modelos';
import { AuthService } from '../../../core/servicios/auth.service';
import { MarketplaceService } from '../../../core/servicios/marketplace.service';

// Catálogo del Marketplace con el filtro por rango de precios que resuelve el Árbol B. El cliente abre
// cada obra para comprarla; el artista solo mira lo que está en venta.
@Component({
  selector: 'app-catalogo',
  imports: [FormsModule, RouterLink, MiniaturaLienzo],
  templateUrl: './catalogo.html',
  // Compartimos la rejilla, las tarjetas y el filtro con las pantallas del administrador.
  styleUrls: [
    '../../admin/obras/gestion-obras.css',
    '../../admin/marketplace/supervision-marketplace.css',
    './catalogo.css',
  ],
})
export class Catalogo {
  private readonly marketplace = inject(MarketplaceService);
  private readonly router = inject(Router);
  private readonly ruta = inject(ActivatedRoute);
  protected readonly esCliente = inject(AuthService).cliente() !== null;

  // El rango vive en la dirección (?minimo=25&maximo=100): lo llevamos también a la obra que se abre y
  // se conserva al volver.
  readonly minimo = input<string>();
  readonly maximo = input<string>();
  protected readonly filtrado = computed(() => Boolean(this.minimo() || this.maximo()));

  // Lo que hay escrito en el formulario.
  protected readonly textoMinimo = linkedSignal(() => this.minimo() ?? '');
  protected readonly textoMaximo = linkedSignal(() => this.maximo() ?? '');

  // Obras en venta de menor a mayor precio, como las entrega el Árbol B.
  protected readonly obras = signal<ResumenObra[] | null>(null);
  protected readonly error = signal<string | null>(null);
  protected readonly mapas = signal<ReadonlyMap<number, MapaPixeles>>(new Map());

  private peticion?: Subscription;
  private miniaturas?: Subscription;

  constructor() {
    effect(() => {
      this.minimo();
      this.maximo();
      untracked(() => this.cargar());
    });
  }

  protected cargar(): void {
    this.error.set(null);
    this.peticion?.unsubscribe();
    const rango = { minimo: this.minimo() ?? '', maximo: this.maximo() ?? '' };
    this.peticion = this.marketplace.catalogo(rango).subscribe({
      next: (obras) => {
        this.obras.set(obras);
        this.cargarMiniaturas(obras);
      },
      error: (error: unknown) => {
        this.error.set(mensajeDeError(error));
        this.obras.set([]);
      },
    });
  }

  protected filtrar(): void {
    this.irARango(this.textoMinimo().trim(), this.textoMaximo().trim());
  }

  protected quitarFiltro(): void {
    // Borramos también lo que se haya escrito sin aplicar.
    this.textoMinimo.set('');
    this.textoMaximo.set('');
    this.irARango('', '');
  }

  protected miniatura(id: number): MapaPixeles | null {
    return this.mapas().get(id) ?? null;
  }

  private irARango(minimo: string, maximo: string): void {
    void this.router.navigate([], {
      relativeTo: this.ruta,
      queryParams: { minimo: minimo || null, maximo: maximo || null },
    });
  }

  // Pedimos el detalle de las obras que todavía no dibujamos, de cuatro en cuatro. El lienzo de una
  // obra en venta ya no cambia, así que conservamos las miniaturas al filtrar.
  private cargarMiniaturas(obras: ResumenObra[]): void {
    this.miniaturas?.unsubscribe();
    this.miniaturas = from(obras.filter((obra) => !this.mapas().has(obra.id)))
      .pipe(mergeMap((obra) => this.marketplace.obtener(obra.id), 4))
      .subscribe({
        next: (detalle) =>
          this.mapas.update((mapas) => new Map(mapas).set(detalle.id, aplanarLienzo(detalle.lienzo))),
        error: () => undefined,
      });
  }
}

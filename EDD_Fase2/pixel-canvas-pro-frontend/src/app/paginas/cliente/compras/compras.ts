import { Component, computed, effect, inject, input, signal, untracked } from '@angular/core';
import { RouterLink } from '@angular/router';
import { Subscription } from 'rxjs';

import { aplanarLienzo } from '../../../compartido/lienzo/lienzo';
import { MiniaturaLienzo } from '../../../compartido/lienzo/miniatura-lienzo';
import { VisorSvg } from '../../../compartido/visor-svg/visor-svg';
import { Compra, Obra, SolicitudReporte, mensajeDeError } from '../../../core/modelos';
import { MarketplaceService } from '../../../core/servicios/marketplace.service';
import { RutaEnvioVista } from '../ruta-envio/ruta-envio';

// Compras del cliente y el detalle de entrega de la elegida: su ruta más corta y la red vial de
// Graphviz con esa ruta resaltada.
@Component({
  selector: 'app-compras',
  imports: [RouterLink, MiniaturaLienzo, VisorSvg, RutaEnvioVista],
  templateUrl: './compras.html',
  styleUrl: './compras.css',
})
export class Compras {
  private readonly marketplace = inject(MarketplaceService);

  // La compra elegida va en la dirección (?compra=3); sin ella mostramos la más reciente.
  readonly compra = input<string>();

  // De la más reciente a la más antigua.
  protected readonly compras = signal<Compra[] | null>(null);
  protected readonly error = signal<string | null>(null);
  protected readonly elegida = computed(() => {
    const compras = this.compras() ?? [];
    return compras.find((compra) => compra.id === Number(this.compra())) ?? compras[0] ?? null;
  });
  protected readonly solicitud = computed<SolicitudReporte>(() => ({
    tipo: 'compra',
    idCompra: this.elegida()?.id ?? 0,
  }));

  // El lienzo de la obra elegida. Si se eliminó la cuenta del artista la obra ya no existe, pero la
  // compra conserva sus datos y su ruta.
  protected readonly obra = signal<Obra | null>(null);
  protected readonly mapa = computed(() => {
    const obra = this.obra();
    return obra === null ? null : aplanarLienzo(obra.lienzo);
  });

  private peticionObra?: Subscription;

  constructor() {
    this.marketplace.compras().subscribe({
      next: (compras) => this.compras.set(compras.reverse()),
      error: (error: unknown) => {
        this.error.set(mensajeDeError(error));
        this.compras.set([]);
      },
    });
    effect(() => {
      const elegida = this.elegida();
      untracked(() => this.cargarObra(elegida));
    });
  }

  private cargarObra(compra: Compra | null): void {
    this.peticionObra?.unsubscribe();
    this.obra.set(null);
    if (compra === null) return;
    this.peticionObra = this.marketplace.obtener(compra.idObra).subscribe({
      next: (obra) => this.obra.set(obra),
      error: () => undefined,
    });
  }
}

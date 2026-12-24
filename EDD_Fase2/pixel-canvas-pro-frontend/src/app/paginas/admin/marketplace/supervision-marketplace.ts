import { Component, inject, signal } from '@angular/core';
import { FormsModule } from '@angular/forms';
import { RouterLink } from '@angular/router';
import { Subscription, from, mergeMap } from 'rxjs';

import { MapaPixeles, aplanarLienzo } from '../../../compartido/lienzo/lienzo';
import { MiniaturaLienzo } from '../../../compartido/lienzo/miniatura-lienzo';
import { NotificacionesService } from '../../../compartido/notificaciones/notificaciones.service';
import { VisorSvg } from '../../../compartido/visor-svg/visor-svg';
import { RangoPrecios, ResumenObra, SolicitudReporte, mensajeDeError } from '../../../core/modelos';
import { MarketplaceService } from '../../../core/servicios/marketplace.service';

const SIN_LIMITES: RangoPrecios = { minimo: '', maximo: '' };

// Supervisión del Marketplace: el catálogo del Árbol B con el pixel art, el artista, el departamento
// y el precio de cada obra, y la opción de retirar una publicación.
@Component({
  selector: 'app-supervision-marketplace',
  imports: [FormsModule, RouterLink, MiniaturaLienzo, VisorSvg],
  templateUrl: './supervision-marketplace.html',
  // Compartimos la rejilla y las tarjetas con la gestión de obras.
  styleUrls: ['../obras/gestion-obras.css', './supervision-marketplace.css'],
})
export class SupervisionMarketplace {
  private readonly marketplace = inject(MarketplaceService);
  private readonly notificaciones = inject(NotificacionesService);

  // Obras en venta de menor a mayor precio, como las entrega el Árbol B.
  protected readonly obras = signal<ResumenObra[] | null>(null);
  protected readonly error = signal<string | null>(null);
  protected readonly mapas = signal<ReadonlyMap<number, MapaPixeles>>(new Map());
  protected readonly ocupada = signal<number | null>(null);

  // Lo que hay escrito en el filtro y el último rango que buscamos.
  protected readonly minimo = signal('');
  protected readonly maximo = signal('');
  protected readonly rango = signal<RangoPrecios>(SIN_LIMITES);

  // El visor vuelve a generar el reporte cada vez que recibe una solicitud nueva.
  protected readonly solicitud = signal<SolicitudReporte>({ tipo: 'arbol-b' });

  private peticion?: Subscription;
  private miniaturas?: Subscription;

  constructor() {
    this.cargar();
  }

  protected cargar(): void {
    this.error.set(null);
    this.peticion?.unsubscribe();
    this.peticion = this.marketplace.catalogo(this.rango()).subscribe({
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

  protected refrescar(): void {
    this.cargar();
    this.solicitud.set({ tipo: 'arbol-b' });
  }

  protected filtrar(): void {
    this.rango.set({ minimo: this.minimo().trim(), maximo: this.maximo().trim() });
    this.cargar();
  }

  protected quitarFiltro(): void {
    this.minimo.set('');
    this.maximo.set('');
    this.filtrar();
  }

  protected miniatura(id: number): MapaPixeles | null {
    return this.mapas().get(id) ?? null;
  }

  protected async retirar(obra: ResumenObra): Promise<void> {
    const confirmado = await this.notificaciones.confirmar({
      titulo: 'Retirar publicación',
      mensaje:
        `¿Retiramos "${obra.nombre}" (${obra.codigo}) de ${obra.nombreArtista} del Marketplace?\n` +
        'La obra sigue en la galería del artista, pero no se puede volver a publicar.',
      aceptar: 'Retirar',
      peligro: true,
    });
    if (!confirmado) return;
    this.ocupada.set(obra.id);
    this.marketplace.retirar(obra.id).subscribe({
      next: ({ mensaje, bitacora }) => {
        this.notificaciones.exito(`${mensaje}. Bitácora: "${bitacora.ultimoEvento.texto}"`);
        this.ocupada.set(null);
        this.refrescar();
      },
      error: (error: unknown) => {
        this.notificaciones.error(mensajeDeError(error));
        this.ocupada.set(null);
        // Si la obra se vendió mientras la mirábamos, refrescamos para ver el catálogo real.
        this.refrescar();
      },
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

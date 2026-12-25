import { Component, computed, effect, inject, input, signal, untracked } from '@angular/core';
import { Router, RouterLink } from '@angular/router';
import { Subscription } from 'rxjs';

import { aplanarLienzo } from '../../../compartido/lienzo/lienzo';
import { MiniaturaLienzo } from '../../../compartido/lienzo/miniatura-lienzo';
import { NotificacionesService } from '../../../compartido/notificaciones/notificaciones.service';
import { SelectorDepartamento } from '../../../compartido/selector-departamento/selector-departamento';
import { ErrorApi, Obra, RutaEnvio, mensajeDeError } from '../../../core/modelos';
import { MarketplaceService } from '../../../core/servicios/marketplace.service';
import { RutaEnvioVista } from '../ruta-envio/ruta-envio';

// Detalle de una obra para el cliente. Al elegir el departamento de destino pedimos la ruta más corta;
// solo dejamos comprar si hay cobertura.
@Component({
  selector: 'app-detalle-obra',
  imports: [RouterLink, MiniaturaLienzo, SelectorDepartamento, RutaEnvioVista],
  templateUrl: './detalle-obra.html',
  styleUrl: './detalle-obra.css',
})
export class DetalleObra {
  private readonly marketplace = inject(MarketplaceService);
  private readonly notificaciones = inject(NotificacionesService);
  private readonly router = inject(Router);

  // El :id de la ruta (withComponentInputBinding).
  readonly id = input.required<string>();

  protected readonly obra = signal<Obra | null>(null);
  protected readonly error = signal<string | null>(null);
  protected readonly mapa = computed(() => {
    const obra = this.obra();
    return obra === null ? null : aplanarLienzo(obra.lienzo);
  });

  // ---- Envío ----
  protected readonly destino = signal('');
  // null mientras no haya una ruta calculada para el destino elegido.
  protected readonly envio = signal<RutaEnvio | null>(null);
  protected readonly calculando = signal(false);
  protected readonly sinCobertura = signal<string | null>(null);
  protected readonly errorEnvio = signal<string | null>(null);
  protected readonly comprando = signal(false);

  private peticion?: Subscription;
  private cotizacion?: Subscription;

  constructor() {
    effect(() => {
      const id = Number(this.id());
      untracked(() => this.cargar(id));
    });
  }

  private cargar(id: number): void {
    this.peticion?.unsubscribe();
    this.obra.set(null);
    this.error.set(null);
    if (!Number.isInteger(id) || id < 1) {
      this.error.set('El id de la obra no es válido.');
      return;
    }
    this.peticion = this.marketplace.obtener(id).subscribe({
      next: (obra) => this.obra.set(obra),
      error: (error: unknown) => this.error.set(mensajeDeError(error)),
    });
  }

  protected elegirDestino(destino: string): void {
    this.destino.set(destino);
    this.cotizar();
  }

  protected cotizar(): void {
    const obra = this.obra();
    if (obra === null || this.destino() === '') return;
    // Si cambia el destino antes de recibir la respuesta anterior, la descartamos.
    this.cotizacion?.unsubscribe();
    this.envio.set(null);
    this.sinCobertura.set(null);
    this.errorEnvio.set(null);
    this.calculando.set(true);
    this.cotizacion = this.marketplace.cotizarEnvio(obra.id, this.destino()).subscribe({
      next: (ruta) => {
        this.envio.set(ruta);
        this.calculando.set(false);
      },
      error: (error: unknown) => {
        const fuera = error instanceof ErrorApi && error.tipo === 'FUERA_DE_COBERTURA';
        (fuera ? this.sinCobertura : this.errorEnvio).set(mensajeDeError(error));
        this.calculando.set(false);
      },
    });
  }

  protected async comprar(): Promise<void> {
    const obra = this.obra();
    const envio = this.envio();
    if (obra === null || envio === null) return;
    const confirmado = await this.notificaciones.confirmar({
      titulo: 'Confirmar compra',
      mensaje:
        `¿Compramos "${obra.nombre}" (${obra.codigo}) de ${obra.nombreArtista} por ${obra.precioTexto}?\n` +
        `La enviamos a ${envio.destino}: ${envio.distanciaTexto}.`,
      aceptar: 'Comprar',
    });
    if (!confirmado) return;
    this.comprando.set(true);
    this.marketplace.comprar(obra.id, envio.destino).subscribe({
      next: (compra) => {
        this.notificaciones.exito(`¡${compra.nombreObra} es tuya! Esta es la ruta de tu envío.`);
        void this.router.navigate(['/cliente/compras'], { queryParams: { compra: compra.id } });
      },
      error: (error: unknown) => {
        this.notificaciones.error(mensajeDeError(error));
        this.comprando.set(false);
        // Pudo venderse o retirarse mientras la mirábamos, o cambiar la red vial: volvemos a consultar.
        this.cotizar();
      },
    });
  }
}

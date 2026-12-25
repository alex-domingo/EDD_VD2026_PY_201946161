import { Component, DestroyRef, effect, inject, input, signal, untracked } from '@angular/core';
import { Subscription } from 'rxjs';

import { SolicitudReporte, mensajeDeError } from '../../core/modelos';
import { ReportesService } from '../../core/servicios/reportes.service';
import { descargarArchivo } from '../utilidades/descargas';

// Mostramos un reporte Graphviz que genera el backend. Lo reutilizamos en la galería (lienzo de una obra)
// y en el panel del administrador (BST, AVL y Lista de Listas).
// Dibujamos el SVG dentro de un <img> con una URL blob: así ningún texto del SVG se ejecuta como
// código, y podemos acercar, alejar, descargar o abrirlo en otra pestaña.
@Component({
  selector: 'app-visor-svg',
  templateUrl: './visor-svg.html',
  styleUrl: './visor-svg.css',
})
export class VisorSvg {
  private readonly reportes = inject(ReportesService);

  // Qué reporte pedimos; si cambia, volvemos a generarlo.
  readonly solicitud = input.required<SolicitudReporte>();
  readonly titulo = input('Reporte');
  // Nombre del archivo al descargar, sin extensión.
  readonly nombreArchivo = input('reporte');
  // Mostramos el gráfico completo, sin recortar el alto. Lo usa la red vial, que con los 22
  // departamentos es casi cuadrada y escondía parte de la ruta.
  readonly completo = input(false);

  protected readonly cargando = signal(false);
  protected readonly error = signal<string | null>(null);
  protected readonly urlSvg = signal<string | null>(null);
  // null = ajustado al ancho disponible sin agrandar; un número = porcentaje del ancho del visor.
  protected readonly zoom = signal<number | null>(null);

  private svgActual: Blob | null = null;
  private peticion?: Subscription;

  constructor() {
    // Cada vez que cambia la solicitud generamos el reporte de nuevo.
    effect(() => {
      const solicitud = this.solicitud();
      untracked(() => this.generar(solicitud));
    });
    inject(DestroyRef).onDestroy(() => {
      this.peticion?.unsubscribe();
      this.liberarUrl();
    });
  }

  // También lo llama el botón "Generar Gráfico" para refrescar con los datos actuales.
  generar(solicitud: SolicitudReporte = this.solicitud()): void {
    this.peticion?.unsubscribe();
    this.cargando.set(true);
    this.error.set(null);
    this.peticion = this.reportes.svg(solicitud).subscribe({
      next: (svg) => {
        this.liberarUrl();
        this.svgActual = new Blob([svg], { type: 'image/svg+xml' });
        this.urlSvg.set(URL.createObjectURL(this.svgActual));
        this.cargando.set(false);
      },
      error: (error: unknown) => {
        this.error.set(mensajeDeError(error));
        this.cargando.set(false);
      },
    });
  }

  protected acercar(): void {
    this.zoom.update((zoom) => Math.min((zoom ?? 100) + 25, 400));
  }

  protected alejar(): void {
    this.zoom.update((zoom) => Math.max((zoom ?? 100) - 25, 25));
  }

  protected restablecer(): void {
    this.zoom.set(null);
  }

  protected descargar(): void {
    if (this.svgActual) descargarArchivo(this.svgActual, `${this.nombreArchivo()}.svg`);
  }

  protected abrirEnPestana(): void {
    const url = this.urlSvg();
    if (url) window.open(url, '_blank', 'noopener');
  }

  private liberarUrl(): void {
    const url = this.urlSvg();
    if (url) URL.revokeObjectURL(url);
    this.urlSvg.set(null);
    this.svgActual = null;
  }
}

import { Component, ElementRef, computed, effect, inject, signal, viewChild } from '@angular/core';
import { FormsModule } from '@angular/forms';
import { RouterLink } from '@angular/router';
import { Subscription, from, mergeMap } from 'rxjs';

import { InsigniaEstado } from '../../../compartido/insignias/insignia-estado';
import { MapaPixeles, aplanarLienzo } from '../../../compartido/lienzo/lienzo';
import { MiniaturaLienzo } from '../../../compartido/lienzo/miniatura-lienzo';
import { NotificacionesService } from '../../../compartido/notificaciones/notificaciones.service';
import { VisorSvg } from '../../../compartido/visor-svg/visor-svg';
import { Decision, NodoBitacora, ResumenObra, SolicitudReporte, mensajeDeError } from '../../../core/modelos';
import { ObrasService } from '../../../core/servicios/obras.service';
import { FiltroObras, contarPorEstado, filtrarObras, textoFactor } from '../admin-utilidades';

const FILTROS: { valor: FiltroObras; texto: string; color: string }[] = [
  { valor: 'EN_REVISION', texto: 'En revisión', color: 'amarillo' },
  { valor: 'ACEPTADO', texto: 'Aceptadas', color: 'verde' },
  { valor: 'RECHAZADO', texto: 'Rechazadas', color: 'rojo' },
  { valor: 'BORRADOR', texto: 'Borradores', color: 'blanco' },
  { valor: 'TODAS', texto: 'Todas', color: 'morado' },
];

// Una evaluación hecha en esta visita, para mostrar cómo crece la bitácora AVL.
interface Evaluacion {
  obra: ResumenObra;
  nodo: NodoBitacora;
}

// Gestión de obras (4.5.3): supervisamos las carteras de la Lista de Listas, revisamos el lienzo de
// cada obra en revisión y la aceptamos o rechazamos. Cada evaluación entra a la bitácora AVL.
@Component({
  selector: 'app-gestion-obras',
  imports: [FormsModule, RouterLink, InsigniaEstado, MiniaturaLienzo, VisorSvg],
  templateUrl: './gestion-obras.html',
  styleUrl: './gestion-obras.css',
})
export class GestionObras {
  private readonly obrasService = inject(ObrasService);
  private readonly notificaciones = inject(NotificacionesService);

  protected readonly filtros = FILTROS;
  protected readonly textoFactor = textoFactor;
  protected readonly obras = signal<ResumenObra[] | null>(null);
  protected readonly error = signal<string | null>(null);
  protected readonly mapas = signal<ReadonlyMap<number, MapaPixeles>>(new Map());
  protected readonly ocupada = signal<number | null>(null);
  protected readonly filtro = signal<FiltroObras>('EN_REVISION');
  protected readonly busqueda = signal('');
  protected readonly evaluaciones = signal<Evaluacion[]>([]);

  protected readonly conteo = computed(() => contarPorEstado(this.obras() ?? []));
  protected readonly visibles = computed(() => filtrarObras(this.obras() ?? [], this.filtro(), this.busqueda()));

  // Obra abierta en la ventana de revisión; null con la ventana cerrada.
  protected readonly obraAbierta = signal<ResumenObra | null>(null);
  protected readonly verGrafico = signal(false);
  protected readonly solicitudGrafico = computed<SolicitudReporte>(() => ({
    tipo: 'matriz',
    idObra: this.obraAbierta()?.id ?? 0,
  }));
  private readonly ventana = viewChild.required<ElementRef<HTMLDialogElement>>('ventana');

  private miniaturas?: Subscription;

  constructor() {
    this.cargar();
    effect(() => {
      const abierta = this.obraAbierta() !== null;
      const ventana = this.ventana().nativeElement;
      if (abierta && !ventana.open) ventana.showModal();
      if (!abierta && ventana.open) ventana.close();
    });
  }

  protected cargar(): void {
    this.error.set(null);
    this.obrasService.listar().subscribe({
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

  protected miniatura(id: number): MapaPixeles | null {
    return this.mapas().get(id) ?? null;
  }

  protected abrir(obra: ResumenObra): void {
    this.verGrafico.set(false);
    this.obraAbierta.set(obra);
  }

  protected cerrar(): void {
    this.obraAbierta.set(null);
  }

  protected async evaluar(obra: ResumenObra, decision: Decision): Promise<void> {
    const aceptar = decision === 'ACEPTADO';
    const confirmado = await this.notificaciones.confirmar({
      titulo: aceptar ? 'Aceptar obra' : 'Rechazar obra',
      mensaje:
        `¿${aceptar ? 'Aceptamos' : 'Rechazamos'} "${obra.nombre}" (${obra.codigo}) de ${obra.nombreArtista}?\n` +
        'La decisión es final y la obra entra a la Bitácora de Arte (AVL).',
      aceptar: aceptar ? '✓ Aceptar' : '✕ Rechazar',
      peligro: !aceptar,
    });
    if (!confirmado) return;
    this.ocupada.set(obra.id);
    this.obrasService.evaluar(obra.id, decision).subscribe({
      next: ({ obra: actualizada, bitacora }) => {
        this.obras.update((obras) => (obras ?? []).map((o) => (o.id === obra.id ? { ...o, ...actualizada } : o)));
        this.evaluaciones.update((lista) => [{ obra: actualizada, nodo: bitacora }, ...lista].slice(0, 5));
        if (this.obraAbierta()?.id === obra.id) this.obraAbierta.set(null);
        this.notificaciones.exito(
          `${obra.codigo} ${aceptar ? 'aceptada' : 'rechazada'}: entró a la bitácora como evaluación #${bitacora.ordenEvaluacion}`,
        );
        this.ocupada.set(null);
      },
      error: (error: unknown) => {
        this.notificaciones.error(mensajeDeError(error));
        this.ocupada.set(null);
        // Si otro administrador ya la evaluó, refrescamos para ver el estado real.
        this.cargar();
      },
    });
  }

  // Pedimos el detalle de cada obra (de cuatro en cuatro) para dibujar las miniaturas.
  private cargarMiniaturas(obras: ResumenObra[]): void {
    this.miniaturas?.unsubscribe();
    this.mapas.set(new Map());
    this.miniaturas = from(obras)
      .pipe(mergeMap((obra) => this.obrasService.obtener(obra.id), 4))
      .subscribe({
        next: (detalle) =>
          this.mapas.update((mapas) => new Map(mapas).set(detalle.id, aplanarLienzo(detalle.lienzo))),
        error: () => undefined,
      });
  }
}

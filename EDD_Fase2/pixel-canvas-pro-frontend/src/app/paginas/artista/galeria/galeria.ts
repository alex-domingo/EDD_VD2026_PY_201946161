import { Component, ElementRef, computed, effect, inject, signal, viewChild } from '@angular/core';
import { FormsModule } from '@angular/forms';
import { RouterLink } from '@angular/router';
import { from, mergeMap } from 'rxjs';

import { InsigniaEstado } from '../../../compartido/insignias/insignia-estado';
import { InsigniaSemaforo } from '../../../compartido/insignias/insignia-semaforo';
import { MapaPixeles, aplanarLienzo } from '../../../compartido/lienzo/lienzo';
import { MiniaturaLienzo } from '../../../compartido/lienzo/miniatura-lienzo';
import { NotificacionesService } from '../../../compartido/notificaciones/notificaciones.service';
import { descargarArchivo } from '../../../compartido/utilidades/descargas';
import { progresoSemaforo } from '../../../compartido/utilidades/semaforo';
import { VisorSvg } from '../../../compartido/visor-svg/visor-svg';
import { EstadoObra, ResumenObra, SolicitudReporte, mensajeDeError } from '../../../core/modelos';
import { AuthService } from '../../../core/servicios/auth.service';
import { ObrasService } from '../../../core/servicios/obras.service';
import { VentanaPublicar } from './ventana-publicar';

type Filtro = EstadoObra | 'TODAS';
type Orden = 'recientes' | 'antiguas' | 'nombre';

const FILTROS: { valor: Filtro; texto: string; color: string }[] = [
  { valor: 'TODAS', texto: 'Todas', color: 'morado' },
  { valor: 'BORRADOR', texto: 'Borradores', color: 'blanco' },
  { valor: 'EN_REVISION', texto: 'En revisión', color: 'amarillo' },
  { valor: 'ACEPTADO', texto: 'Aceptadas', color: 'verde' },
  { valor: 'RECHAZADO', texto: 'Rechazadas', color: 'rojo' },
];

// Galería del artista (4.5.2): su cartera de la Lista de Listas en tarjetas, con el estado de cada
// obra, una miniatura del lienzo y las acciones que permite su estado. Una obra aceptada se puede
// publicar en el Marketplace, y desde entonces mostramos si está en venta, vendida o retirada. "Generar Gráfico" pide al
// backend el reporte Graphviz de la Matriz Dispersa de esa obra.
@Component({
  selector: 'app-galeria',
  imports: [RouterLink, FormsModule, InsigniaEstado, InsigniaSemaforo, MiniaturaLienzo, VentanaPublicar, VisorSvg],
  templateUrl: './galeria.html',
  styleUrl: './galeria.css',
})
export class Galeria {
  private readonly obrasService = inject(ObrasService);
  private readonly notificaciones = inject(NotificacionesService);
  protected readonly auth = inject(AuthService);

  protected readonly filtros = FILTROS;
  protected readonly obras = signal<ResumenObra[] | null>(null);
  protected readonly error = signal<string | null>(null);
  // Píxeles de cada obra para las miniaturas, por id de obra.
  protected readonly mapas = signal<ReadonlyMap<number, MapaPixeles>>(new Map());
  // Obra con una acción en curso, para deshabilitar sus botones.
  protected readonly ocupada = signal<number | null>(null);

  protected readonly filtro = signal<Filtro>('TODAS');
  protected readonly busqueda = signal('');
  protected readonly orden = signal<Orden>('recientes');

  // Obra que estamos por publicar; null con la ventana cerrada.
  protected readonly obraPublicar = signal<ResumenObra | null>(null);

  // Obra cuyo gráfico mostramos en la ventana; null con la ventana cerrada.
  protected readonly obraGrafico = signal<ResumenObra | null>(null);
  protected readonly solicitudGrafico = computed<SolicitudReporte>(() => ({
    tipo: 'matriz',
    idObra: this.obraGrafico()?.id ?? 0,
  }));
  private readonly ventanaGrafico = viewChild.required<ElementRef<HTMLDialogElement>>('ventanaGrafico');

  protected readonly conteo = computed(() => {
    const conteo: Record<Filtro, number> = { TODAS: 0, BORRADOR: 0, EN_REVISION: 0, ACEPTADO: 0, RECHAZADO: 0 };
    for (const obra of this.obras() ?? []) {
      conteo.TODAS++;
      conteo[obra.estado]++;
    }
    return conteo;
  });

  protected readonly visibles = computed(() => {
    const texto = this.busqueda().trim().toLowerCase();
    const filtro = this.filtro();
    const lista = (this.obras() ?? []).filter(
      (obra) =>
        (filtro === 'TODAS' || obra.estado === filtro) &&
        (texto === '' || obra.nombre.toLowerCase().includes(texto) || obra.codigo.toLowerCase().includes(texto)),
    );
    switch (this.orden()) {
      case 'antiguas': return lista.sort((a, b) => a.id - b.id);
      case 'nombre': return lista.sort((a, b) => a.nombre.localeCompare(b.nombre, 'es'));
      default: return lista.sort((a, b) => b.id - a.id);
    }
  });

  protected readonly progreso = computed(() => progresoSemaforo(this.auth.usuario()?.obrasAprobadas ?? 0));

  constructor() {
    this.cargar();
    effect(() => {
      const abierta = this.obraGrafico() !== null;
      const ventana = this.ventanaGrafico().nativeElement;
      if (abierta && !ventana.open) ventana.showModal();
      if (!abierta && ventana.open) ventana.close();
    });
  }

  protected cargar(): void {
    const usuario = this.auth.usuario();
    if (usuario === null) return;
    this.error.set(null);
    // Refrescamos el semáforo: pudo cambiar si el administrador evaluó alguna obra.
    this.auth.refrescarUsuario().subscribe({ error: () => undefined });
    this.obrasService.galeria(usuario.id).subscribe({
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

  protected verGrafico(obra: ResumenObra): void {
    this.obraGrafico.set(obra);
  }

  protected cerrarGrafico(): void {
    this.obraGrafico.set(null);
  }

  protected publicada(obra: ResumenObra): void {
    this.obraPublicar.set(null);
    this.reemplazar(obra);
    this.notificaciones.exito(`${obra.codigo} está en venta por ${obra.precioTexto}`);
  }

  protected exportar(obra: ResumenObra): void {
    this.ocupada.set(obra.id);
    this.obrasService.exportar(obra.id).subscribe({
      next: (archivo) => {
        descargarArchivo(archivo.contenido, archivo.nombre);
        this.notificaciones.exito(`Descargamos ${archivo.nombre}`);
        this.ocupada.set(null);
      },
      error: (error: unknown) => this.fallo(error),
    });
  }

  protected async enviar(obra: ResumenObra): Promise<void> {
    const confirmado = await this.notificaciones.confirmar({
      titulo: 'Enviar a revisión',
      mensaje: `¿Enviamos "${obra.nombre}" (${obra.codigo}) al administrador?\nDespués ya no podrás editarla.`,
      aceptar: 'Enviar',
    });
    if (!confirmado) return;
    this.ocupada.set(obra.id);
    this.obrasService.enviarARevision(obra.id).subscribe({
      next: (actualizada) => {
        this.reemplazar(actualizada);
        this.notificaciones.exito(`${obra.codigo} está en revisión`);
        this.ocupada.set(null);
      },
      error: (error: unknown) => this.fallo(error),
    });
  }

  protected async eliminar(obra: ResumenObra): Promise<void> {
    const confirmado = await this.notificaciones.confirmar({
      titulo: 'Eliminar borrador',
      mensaje: `¿Eliminamos "${obra.nombre}" (${obra.codigo})? Se borra de tu cartera y no se puede deshacer.`,
      aceptar: 'Eliminar',
      peligro: true,
    });
    if (!confirmado) return;
    this.ocupada.set(obra.id);
    this.obrasService.eliminar(obra.id).subscribe({
      next: (resultado) => {
        this.obras.update((obras) => (obras ?? []).filter((o) => o.id !== obra.id));
        this.notificaciones.exito(resultado.mensaje);
        this.ocupada.set(null);
      },
      error: (error: unknown) => this.fallo(error),
    });
  }

  // Pedimos el detalle de cada obra (de cuatro en cuatro) para dibujar su miniatura.
  private cargarMiniaturas(obras: ResumenObra[]): void {
    this.mapas.set(new Map());
    from(obras)
      .pipe(mergeMap((obra) => this.obrasService.obtener(obra.id), 4))
      .subscribe({
        next: (detalle) =>
          this.mapas.update((mapas) => new Map(mapas).set(detalle.id, aplanarLienzo(detalle.lienzo))),
        error: () => undefined,
      });
  }

  private reemplazar(obra: ResumenObra): void {
    this.obras.update((obras) => (obras ?? []).map((o) => (o.id === obra.id ? { ...o, ...obra } : o)));
  }

  private fallo(error: unknown): void {
    this.notificaciones.error(mensajeDeError(error));
    this.ocupada.set(null);
  }
}

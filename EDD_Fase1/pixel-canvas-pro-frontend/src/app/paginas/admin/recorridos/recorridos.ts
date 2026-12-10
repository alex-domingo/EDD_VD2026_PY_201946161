import { Component, computed, effect, inject, signal, untracked } from '@angular/core';
import { Subscription } from 'rxjs';

import { InsigniaEstado } from '../../../compartido/insignias/insignia-estado';
import { InsigniaSemaforo } from '../../../compartido/insignias/insignia-semaforo';
import { VisorSvg } from '../../../compartido/visor-svg/visor-svg';
import {
  EstructuraRecorrido,
  FilaRecorridoAvl,
  FilaRecorridoBst,
  TipoRecorrido,
  mensajeDeError,
} from '../../../core/modelos';
import { ReportesService } from '../../../core/servicios/reportes.service';
import { textoFactor } from '../admin-utilidades';

const ESTRUCTURAS: { valor: EstructuraRecorrido; texto: string; detalle: string }[] = [
  { valor: 'bst', texto: 'Árbol de Artistas', detalle: 'BST de usuarios' },
  { valor: 'avl', texto: 'Bitácora de Arte', detalle: 'AVL de obras evaluadas' },
];

const TIPOS: { valor: TipoRecorrido; texto: string; orden: string }[] = [
  { valor: 'pre', texto: 'Preorden', orden: 'raíz → izquierdo → derecho' },
  { valor: 'in', texto: 'Inorden', orden: 'izquierdo → raíz → derecho' },
  { valor: 'post', texto: 'Postorden', orden: 'izquierdo → derecho → raíz' },
];

// Recorridos (4.5.3): elegimos el árbol y el orden, y mostramos los nodos en una tabla en el orden
// en que los visita el backend. El inorden de los dos árboles sale ordenado por id.
@Component({
  selector: 'app-recorridos',
  imports: [InsigniaEstado, InsigniaSemaforo, VisorSvg],
  templateUrl: './recorridos.html',
  styleUrl: './recorridos.css',
})
export class Recorridos {
  private readonly reportes = inject(ReportesService);

  protected readonly estructuras = ESTRUCTURAS;
  protected readonly tipos = TIPOS;
  protected readonly textoFactor = textoFactor;

  protected readonly estructura = signal<EstructuraRecorrido>('bst');
  protected readonly tipo = signal<TipoRecorrido>('in');
  protected readonly verArbol = signal(false);

  protected readonly cargando = signal(false);
  protected readonly error = signal<string | null>(null);
  // Guardamos cada resultado con su tipo para no mezclar filas del BST y del AVL en la tabla.
  protected readonly filasBst = signal<FilaRecorridoBst[] | null>(null);
  protected readonly filasAvl = signal<FilaRecorridoAvl[] | null>(null);

  protected readonly ordenActual = computed(() => TIPOS.find((t) => t.valor === this.tipo())!);
  protected readonly secuencia = computed(() => {
    const filas = this.estructura() === 'bst' ? this.filasBst() : this.filasAvl();
    return (filas ?? []).map((fila) => ('codigo' in fila ? fila.codigo : String(fila.id)));
  });
  protected readonly solicitudArbol = computed(() => ({ tipo: this.estructura() }));

  private peticion?: Subscription;

  constructor() {
    effect(() => {
      const estructura = this.estructura();
      const tipo = this.tipo();
      untracked(() => this.recorrer(estructura, tipo));
    });
  }

  protected recorrer(estructura = this.estructura(), tipo = this.tipo()): void {
    this.peticion?.unsubscribe();
    this.cargando.set(true);
    this.error.set(null);
    const fallo = (error: unknown) => {
      this.error.set(mensajeDeError(error));
      this.cargando.set(false);
    };
    if (estructura === 'bst') {
      this.peticion = this.reportes.recorrido('bst', tipo).subscribe({
        next: ({ elementos }) => {
          this.filasBst.set(elementos);
          this.cargando.set(false);
        },
        error: fallo,
      });
    } else {
      this.peticion = this.reportes.recorrido('avl', tipo).subscribe({
        next: ({ elementos }) => {
          this.filasAvl.set(elementos);
          this.cargando.set(false);
        },
        error: fallo,
      });
    }
  }
}

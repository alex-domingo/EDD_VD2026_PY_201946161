import { Component, computed, inject, signal } from '@angular/core';
import { FormsModule } from '@angular/forms';
import { ActivatedRoute } from '@angular/router';

import { VisorSvg } from '../../../compartido/visor-svg/visor-svg';
import { ReporteJson, ResumenObra, SolicitudReporte, TipoReporte, mensajeDeError } from '../../../core/modelos';
import { ObrasService } from '../../../core/servicios/obras.service';
import { ReportesService } from '../../../core/servicios/reportes.service';

type Pestana = TipoReporte | 'matriz';

interface OpcionReporte {
  tipo: Pestana;
  nombre: string;
  estructura: string;
  color: string;
  descripcion: string;
}

// Los reportes de las dos fases, más el lienzo de una obra para revisar su Matriz Dispersa.
const REPORTES: OpcionReporte[] = [
  {
    tipo: 'lista',
    nombre: 'Inventario de Arte',
    estructura: 'Lista de Listas',
    color: 'azul',
    descripcion: 'Cada artista es un nodo de la lista principal y cuelga de él la lista doble de sus obras con su estado.',
  },
  {
    tipo: 'bst',
    nombre: 'Árbol de Artistas',
    estructura: 'BST',
    color: 'morado',
    descripcion: 'Los usuarios ordenados por id; cada nodo lleva el color de su semáforo de actividad.',
  },
  {
    tipo: 'avl',
    nombre: 'Bitácora de Arte',
    estructura: 'AVL',
    color: 'verde',
    descripcion: 'Las obras evaluadas ordenadas por id, con la altura y el factor de equilibrio de cada nodo.',
  },
  {
    tipo: 'matriz',
    nombre: 'Lienzo de una obra',
    estructura: 'Matriz Dispersa',
    color: 'rosa',
    descripcion: 'Las cabeceras de filas y columnas y solo las celdas pintadas del lienzo elegido.',
  },
  {
    tipo: 'arbol-b',
    nombre: 'Marketplace',
    estructura: 'Árbol B',
    color: 'amarillo',
    descripcion: 'Las obras en venta ordenadas por precio en un árbol de orden 5; cambia con cada publicación, venta o retiro.',
  },
  {
    tipo: 'tabla-hash',
    nombre: 'Clientes',
    estructura: 'Tabla Hash',
    color: 'naranja',
    descripcion: 'Las casillas de la tabla y la cadena de clientes de cada una; las cuentas bloqueadas llevan otro color.',
  },
  {
    tipo: 'red-vial',
    nombre: 'Red vial',
    estructura: 'Grafo Dirigido',
    color: 'rojo',
    descripcion: 'Los departamentos y las rutas dirigidas entre ellos, con su distancia en kilómetros.',
  },
];

// Reportes (4.5.3): el backend genera el .dot, llama a Graphviz y nos devuelve el SVG.
// Permitimos entrar directo a uno con ?ver=avl (lo usa el botón de la gestión de obras).
@Component({
  selector: 'app-reportes',
  imports: [FormsModule, VisorSvg],
  template: `
    <header class="encabezado-pagina">
      <div>
        <h1>Reportes</h1>
        <p class="texto-tenue subtitulo">Cada reporte se genera al momento con Graphviz a partir de las estructuras en memoria.</p>
      </div>
    </header>

    <div class="pestanas" role="tablist" aria-label="Elegir reporte">
      @for (reporte of reportes; track reporte.tipo) {
        <button type="button" role="tab" class="pestana" [attr.data-color]="reporte.color"
                [class.elegida]="pestana() === reporte.tipo" [attr.aria-selected]="pestana() === reporte.tipo"
                (click)="elegir(reporte.tipo)">
          <span class="pixel pestana-estructura">{{ reporte.estructura }}</span>
          <span class="pestana-nombre">{{ reporte.nombre }}</span>
        </button>
      }
    </div>

    <p class="tarjeta descripcion">{{ actual().descripcion }}</p>

    @if (pestana() === 'matriz') {
      <label class="campo selector-obra">
        <span>Obra</span>
        <select [ngModel]="idObra()" (ngModelChange)="idObra.set(+$event)">
          @for (obra of obras(); track obra.id) {
            <option [value]="obra.id">{{ obra.codigo }} · {{ obra.nombre }} ({{ obra.nombreArtista }}, {{ obra.estadoTexto }})</option>
          }
        </select>
      </label>
      @if (errorObras(); as mensaje) {
        <p class="alerta alerta-error" role="alert">{{ mensaje }}</p>
      } @else if (obras().length === 0) {
        <p class="alerta alerta-info">Todavía no hay obras en ninguna cartera.</p>
      }
    }

    @if (solicitud(); as solicitud) {
      <app-visor-svg [solicitud]="solicitud" [titulo]="titulo()" [nombreArchivo]="nombreArchivo()"
                     [completo]="pestana() === 'red-vial'" />

      <div class="archivos">
        <button type="button" class="boton boton-chico" (click)="verRutas(solicitud)" [disabled]="buscandoRutas()">
          ¿Dónde se guardó?
        </button>
        @if (rutas(); as rutas) {
          <span class="pixel ruta">.dot → {{ rutas.rutaDot }}</span>
          <span class="pixel ruta">.svg → {{ rutas.rutaSvg }}</span>
        }
      </div>
    }
  `,
  styles: `
    .subtitulo { margin: var(--espacio-2) 0 0; font-weight: 500; }
    .pestanas { display: grid; grid-template-columns: repeat(auto-fit, minmax(10rem, 1fr)); gap: var(--espacio-3); }
    .pestana {
      display: flex; flex-direction: column; align-items: flex-start; gap: var(--espacio-1);
      padding: var(--espacio-3); border: var(--borde); background: var(--blanco); box-shadow: var(--sombra-chica);
      font-family: var(--fuente-titulo); text-align: left; text-transform: uppercase; cursor: pointer;
    }
    .pestana[data-color='azul'] { background: var(--azul); }
    .pestana[data-color='morado'] { background: var(--morado); }
    .pestana[data-color='verde'] { background: var(--verde); }
    .pestana[data-color='rosa'] { background: var(--rosa); }
    .pestana[data-color='amarillo'] { background: var(--amarillo); }
    .pestana[data-color='rojo'] { background: var(--rojo); color: var(--blanco); }
    .pestana[data-color='naranja'] { background: #ff9f43; }
    .pestana.elegida { transform: translate(3px, 3px); box-shadow: none; outline: 3px dashed var(--negro); outline-offset: 3px; }
    .pestana-estructura { font-size: 0.75rem; }
    .pestana-nombre { font-size: 0.9rem; }
    .descripcion { margin: var(--espacio-4) 0; padding: var(--espacio-3); font-weight: 500; box-shadow: var(--sombra-chica); }
    .selector-obra { max-width: 36rem; margin-bottom: var(--espacio-4); }
    .archivos { display: flex; flex-wrap: wrap; align-items: center; gap: var(--espacio-2); margin-top: var(--espacio-3); }
    .ruta { padding: 0.1rem 0.4rem; background: var(--negro); color: var(--amarillo); font-size: 0.7rem; overflow-wrap: anywhere; }
  `,
})
export class Reportes {
  private readonly reportesService = inject(ReportesService);
  private readonly obrasService = inject(ObrasService);

  protected readonly reportes = REPORTES;
  protected readonly pestana = signal<Pestana>(pestanaInicial(inject(ActivatedRoute).snapshot.queryParamMap.get('ver')));
  protected readonly actual = computed(() => REPORTES.find((r) => r.tipo === this.pestana()) ?? REPORTES[0]);

  protected readonly obras = signal<ResumenObra[]>([]);
  protected readonly errorObras = signal<string | null>(null);
  protected readonly idObra = signal<number | null>(null);
  private obrasCargadas = false;

  protected readonly rutas = signal<ReporteJson | null>(null);
  protected readonly buscandoRutas = signal(false);

  // null mientras no haya obra elegida en la pestaña del lienzo.
  protected readonly solicitud = computed<SolicitudReporte | null>(() => {
    const pestana = this.pestana();
    if (pestana !== 'matriz') return { tipo: pestana };
    const idObra = this.idObra();
    return idObra === null ? null : { tipo: 'matriz', idObra };
  });

  protected readonly titulo = computed(() => {
    const reporte = this.actual();
    if (reporte.tipo !== 'matriz') return `${reporte.nombre} (${reporte.estructura})`;
    const obra = this.obras().find((o) => o.id === this.idObra());
    return obra ? `Matriz Dispersa de ${obra.codigo}` : reporte.nombre;
  });

  protected readonly nombreArchivo = computed(() => {
    const solicitud = this.solicitud();
    if (solicitud === null) return 'reporte';
    return solicitud.tipo === 'matriz' ? `reporte_lienzo_${solicitud.idObra}` : `reporte_${solicitud.tipo}`;
  });

  constructor() {
    if (this.pestana() === 'matriz') this.cargarObras();
  }

  protected elegir(tipo: Pestana): void {
    this.pestana.set(tipo);
    this.rutas.set(null);
    if (tipo === 'matriz') this.cargarObras();
  }

  protected verRutas(solicitud: SolicitudReporte): void {
    this.buscandoRutas.set(true);
    this.reportesService.reporteJson(solicitud).subscribe({
      next: (rutas) => {
        this.rutas.set(rutas);
        this.buscandoRutas.set(false);
      },
      error: () => this.buscandoRutas.set(false),
    });
  }

  private cargarObras(): void {
    if (this.obrasCargadas) return;
    this.obrasCargadas = true;
    this.obrasService.listar().subscribe({
      next: (obras) => {
        this.obras.set(obras);
        if (this.idObra() === null && obras.length > 0) this.idObra.set(obras[0].id);
      },
      error: (error: unknown) => {
        this.errorObras.set(mensajeDeError(error));
        this.obrasCargadas = false;
      },
    });
  }
}

function pestanaInicial(ver: string | null): Pestana {
  return REPORTES.some((r) => r.tipo === ver) ? (ver as Pestana) : 'lista';
}

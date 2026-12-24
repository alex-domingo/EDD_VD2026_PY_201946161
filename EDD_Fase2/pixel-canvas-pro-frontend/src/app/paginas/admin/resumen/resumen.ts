import { Component, computed, inject, signal } from '@angular/core';

import { VisorSvg } from '../../../compartido/visor-svg/visor-svg';
import { EstadoSalud, TipoReporte, mensajeDeError } from '../../../core/modelos';
import { ReportesService } from '../../../core/servicios/reportes.service';

const ESTRUCTURAS: { tipo: TipoReporte; nombre: string; color: string }[] = [
  { tipo: 'bst', nombre: 'Árbol de Artistas (BST)', color: 'morado' },
  { tipo: 'avl', nombre: 'Bitácora de Arte (AVL)', color: 'verde' },
  { tipo: 'lista', nombre: 'Inventario de Arte (Lista de Listas)', color: 'azul' },
  { tipo: 'arbol-b', nombre: 'Marketplace (Árbol B)', color: 'amarillo' },
  { tipo: 'tabla-hash', nombre: 'Clientes (Tabla Hash)', color: 'rosa' },
  { tipo: 'red-vial', nombre: 'Red vial (Grafo Dirigido)', color: 'rojo' },
];

// Pantalla de inicio del administrador: el estado del backend y un vistazo rápido a cada estructura.
// Sirve también para comprobar de punta a punta el token, el proxy y el visor de SVG.
@Component({
  selector: 'app-resumen',
  imports: [VisorSvg],
  template: `
    <h1>Resumen del sistema<span class="cursor" aria-hidden="true"></span></h1>

    @if (error(); as mensaje) {
      <p class="alerta alerta-error">{{ mensaje }}</p>
    }
    @if (salud(); as datos) {
      <div class="cifras">
        <div class="tarjeta tarjeta-color fondo-morado cifra">
          <span class="etiqueta">Usuarios</span><span class="numero pixel">{{ datos.usuarios }}</span>en el BST
        </div>
        <div class="tarjeta tarjeta-color fondo-rojo cifra">
          <span class="etiqueta">Sesiones</span><span class="numero pixel">{{ datos.sesionesAbiertas }}</span>abiertas
        </div>
        <div class="tarjeta tarjeta-color fondo-azul cifra">
          <span class="etiqueta">Graphviz</span>
          <span class="numero pixel">{{ datos.graphviz ? 'OK' : 'NO' }}</span>{{ datos.graphviz ? 'disponible' : 'no instalado' }}
        </div>
        <div class="tarjeta tarjeta-color fondo-verde cifra">
          <span class="etiqueta">API</span><span class="numero pixel">{{ datos.version }}</span>versión
        </div>
      </div>
    }

    <h2 class="titulo-seccion">Estructuras</h2>
    <div class="selector">
      @for (estructura of estructuras; track estructura.tipo) {
        <button type="button" class="boton" [class]="seleccion() === estructura.tipo ? 'boton fondo-' + estructura.color : 'boton'"
                (click)="seleccion.set(estructura.tipo)">
          {{ estructura.nombre }}
        </button>
      }
    </div>

    <app-visor-svg [solicitud]="solicitud()" [titulo]="titulo()" [nombreArchivo]="'reporte_' + seleccion()" />
  `,
  styles: `
    .cursor { display: inline-block; width: 0.4em; height: 0.4em; margin-left: 0.3em; background: var(--amarillo); }
    .cifras { display: grid; grid-template-columns: repeat(auto-fit, minmax(13rem, 1fr)); gap: var(--espacio-4); }
    .cifra { font-weight: 500; }
    .etiqueta { display: block; font-family: var(--fuente-titulo); font-size: 1.2rem; text-transform: uppercase; }
    .numero { display: block; margin-top: var(--espacio-3); font-size: 2.6rem; line-height: 1; }
    .titulo-seccion { margin-bottom: var(--espacio-3); }
    .selector { display: flex; flex-wrap: wrap; gap: var(--espacio-3); margin-bottom: var(--espacio-4); }
  `,
})
export class Resumen {
  protected readonly estructuras = ESTRUCTURAS;
  protected readonly salud = signal<EstadoSalud | null>(null);
  protected readonly error = signal<string | null>(null);
  protected readonly seleccion = signal<TipoReporte>('bst');
  protected readonly solicitud = computed(() => ({ tipo: this.seleccion() }));
  protected readonly titulo = computed(
    () => ESTRUCTURAS.find((estructura) => estructura.tipo === this.seleccion())?.nombre ?? '',
  );

  constructor() {
    inject(ReportesService).salud().subscribe({
      next: (datos) => this.salud.set(datos),
      error: (error: unknown) => this.error.set(mensajeDeError(error)),
    });
  }
}

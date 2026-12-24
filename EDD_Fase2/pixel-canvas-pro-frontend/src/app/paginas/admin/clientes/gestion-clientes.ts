import { Component, computed, inject, signal } from '@angular/core';
import { FormsModule } from '@angular/forms';
import { Subscription, forkJoin } from 'rxjs';

import { NotificacionesService } from '../../../compartido/notificaciones/notificaciones.service';
import { VisorSvg } from '../../../compartido/visor-svg/visor-svg';
import { ZonaArchivo } from '../../../compartido/zona-archivo/zona-archivo';
import {
  Cliente,
  ClienteEnTabla,
  MetricasTablaHash,
  ResultadoCargaClientes,
  SolicitudReporte,
  mensajeDeError,
} from '../../../core/modelos';
import { ClientesService } from '../../../core/servicios/clientes.service';
import { EJEMPLO_CLIENTES, LecturaCargaMasiva, filtrarClientes, leerCargaMasiva } from '../admin-utilidades';

// Gestión de clientes sobre la Tabla Hash: métricas y distribución de las claves, carga masiva desde
// JSON y bloqueo de cuentas. Después de cada operación refrescamos la lista, las métricas y el gráfico.
@Component({
  selector: 'app-gestion-clientes',
  imports: [FormsModule, VisorSvg, ZonaArchivo],
  templateUrl: './gestion-clientes.html',
  // Compartimos las columnas, la búsqueda y el resumen de la carga con la gestión de usuarios.
  styleUrls: ['../usuarios/gestion-usuarios.css', './gestion-clientes.css'],
})
export class GestionClientes {
  private readonly clientesService = inject(ClientesService);
  private readonly notificaciones = inject(NotificacionesService);

  protected readonly clientes = signal<ClienteEnTabla[] | null>(null);
  protected readonly metricas = signal<MetricasTablaHash | null>(null);
  protected readonly error = signal<string | null>(null);
  // DPI de la cuenta que estamos bloqueando o desbloqueando.
  protected readonly ocupado = signal<string | null>(null);

  protected readonly busqueda = signal('');
  protected readonly visibles = computed(() => filtrarClientes(this.clientes() ?? [], this.busqueda()));

  // Cada casilla con un bloque por cliente, para ver las cadenas de un vistazo.
  protected readonly casillas = computed(() =>
    (this.metricas()?.distribucion ?? []).map((cantidad, casilla) => ({
      casilla,
      cantidad,
      bloques: Array.from({ length: cantidad }, (_, i) => i),
    })),
  );

  // El visor vuelve a generar el reporte cada vez que recibe una solicitud nueva.
  protected readonly solicitud = signal<SolicitudReporte>({ tipo: 'tabla-hash' });

  // ---- Carga masiva ----
  protected readonly nombreArchivo = signal<string | null>(null);
  protected readonly lectura = signal<LecturaCargaMasiva | null>(null);
  protected readonly cargando = signal(false);
  protected readonly resultadoCarga = signal<ResultadoCargaClientes | null>(null);

  private peticion?: Subscription;

  constructor() {
    this.cargar();
  }

  protected cargar(): void {
    this.error.set(null);
    this.peticion?.unsubscribe();
    this.peticion = forkJoin({
      clientes: this.clientesService.listar(),
      metricas: this.clientesService.metricas(),
    }).subscribe({
      next: ({ clientes, metricas }) => {
        this.clientes.set(clientes);
        this.metricas.set(metricas);
      },
      error: (error: unknown) => {
        this.error.set(mensajeDeError(error));
        this.clientes.update((clientes) => clientes ?? []);
      },
    });
  }

  protected refrescar(): void {
    this.cargar();
    this.solicitud.set({ tipo: 'tabla-hash' });
  }

  protected async bloquear(cliente: Cliente): Promise<void> {
    const confirmado = await this.notificaciones.confirmar({
      titulo: 'Bloquear cuenta',
      mensaje:
        `¿Bloqueamos a ${cliente.nombre} (DPI ${cliente.dpi})?\n` +
        'Se cierran sus sesiones y no podrá entrar hasta que desbloqueemos la cuenta.',
      aceptar: 'Bloquear',
      peligro: true,
    });
    if (!confirmado) return;
    this.ocupado.set(cliente.dpi);
    this.clientesService.bloquear(cliente.dpi).subscribe({
      next: ({ sesionesCerradas }) =>
        this.terminarCambio(`Bloqueamos a ${cliente.nombre} y cerramos ${sesionesCerradas} sesión(es)`),
      error: (error: unknown) => this.fallarCambio(error),
    });
  }

  protected desbloquear(cliente: Cliente): void {
    this.ocupado.set(cliente.dpi);
    this.clientesService.desbloquear(cliente.dpi).subscribe({
      next: () => this.terminarCambio(`${cliente.nombre} ya puede volver a entrar`),
      error: (error: unknown) => this.fallarCambio(error),
    });
  }

  private terminarCambio(mensaje: string): void {
    this.notificaciones.exito(mensaje);
    this.ocupado.set(null);
    this.refrescar();
  }

  private fallarCambio(error: unknown): void {
    this.notificaciones.error(mensajeDeError(error));
    this.ocupado.set(null);
  }

  // ---- Carga masiva ----

  protected async leerArchivo(archivo: File): Promise<void> {
    this.prepararCarga(archivo.name, await archivo.text());
  }

  protected usarEjemplo(): void {
    this.prepararCarga('ejemplo (clientes.json)', EJEMPLO_CLIENTES);
  }

  protected descartarArchivo(): void {
    this.nombreArchivo.set(null);
    this.lectura.set(null);
  }

  protected enviarCarga(): void {
    const lectura = this.lectura();
    if (!lectura?.valido) return;
    this.cargando.set(true);
    this.clientesService.cargaMasiva(lectura.contenido).subscribe({
      next: (resultado) => {
        this.resultadoCarga.set(resultado);
        this.cargando.set(false);
        this.descartarArchivo();
        if (resultado.insertados > 0) {
          this.notificaciones.exito(`Cargamos ${resultado.insertados} de ${resultado.total} cliente(s)`);
          this.refrescar();
        } else {
          this.notificaciones.info('No entró ningún cliente; revisa los motivos en el resumen.');
        }
      },
      error: (error: unknown) => {
        this.notificaciones.error(mensajeDeError(error));
        this.cargando.set(false);
      },
    });
  }

  // El DPI rechazado puede faltar o venir como número en el archivo.
  protected textoDpi(dpi: unknown): string {
    if (dpi === null || dpi === '') return '—';
    return typeof dpi === 'string' ? dpi : JSON.stringify(dpi);
  }

  private prepararCarga(nombre: string, texto: string): void {
    this.nombreArchivo.set(nombre);
    this.resultadoCarga.set(null);
    this.lectura.set(leerCargaMasiva(texto, 'clientes: [ { dpi, nombre, password } ]'));
  }
}

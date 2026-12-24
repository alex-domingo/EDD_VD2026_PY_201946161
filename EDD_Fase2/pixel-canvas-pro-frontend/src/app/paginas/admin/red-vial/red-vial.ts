import { Component, computed, inject, signal } from '@angular/core';
import { toSignal } from '@angular/core/rxjs-interop';
import { NonNullableFormBuilder, ReactiveFormsModule, Validators } from '@angular/forms';

import { NotificacionesService } from '../../../compartido/notificaciones/notificaciones.service';
import { VisorSvg } from '../../../compartido/visor-svg/visor-svg';
import { ZonaArchivo } from '../../../compartido/zona-archivo/zona-archivo';
import { ResultadoCargaRutas, SolicitudReporte, mensajeDeError } from '../../../core/modelos';
import { RedVialService } from '../../../core/servicios/red-vial.service';
import { EJEMPLO_RUTAS, LecturaRutas, leerArchivoRutas } from '../admin-utilidades';
import { DEPARTAMENTOS, distanciaReal, esDepartamento } from './departamentos-guatemala';

// Red vial sobre el Grafo Dirigido: carga masiva desde un .txt, registro manual de rutas y el grafo
// dibujado, que se vuelve a generar después de cada cambio.
@Component({
  selector: 'app-red-vial',
  imports: [ReactiveFormsModule, VisorSvg, ZonaArchivo],
  templateUrl: './red-vial.html',
  // Compartimos las columnas y el resumen de la carga con la gestión de usuarios.
  styleUrls: ['../usuarios/gestion-usuarios.css', './red-vial.css'],
})
export class RedVial {
  private readonly redVial = inject(RedVialService);
  private readonly notificaciones = inject(NotificacionesService);
  private readonly fb = inject(NonNullableFormBuilder);

  protected readonly departamentos = signal<string[] | null>(null);
  protected readonly error = signal<string | null>(null);
  // El visor vuelve a generar el reporte cada vez que recibe una solicitud nueva.
  protected readonly solicitud = signal<SolicitudReporte>({ tipo: 'red-vial' });

  // ---- Registro manual ----
  protected readonly registrando = signal(false);
  protected readonly errorRegistro = signal<string | null>(null);
  protected readonly formRuta = this.fb.group({
    origen: ['', Validators.required],
    destino: ['', Validators.required],
    distancia: ['', Validators.required],
  });

  protected readonly origen = toSignal(this.formRuta.controls.origen.valueChanges, { initialValue: '' });
  protected readonly destino = toSignal(this.formRuta.controls.destino.valueChanges, { initialValue: '' });
  protected readonly real = computed(() => distanciaReal(this.origen(), this.destino()));

  // Con el origen elegido, cada destino muestra a cuántos km está.
  protected readonly opciones = computed(() =>
    DEPARTAMENTOS.map((nombre) => ({ nombre, km: distanciaReal(this.origen(), nombre) })),
  );
  // Un .txt puede traer otros nombres: los ofrecemos aparte para poder conectarlos a mano.
  protected readonly otros = computed(() => (this.departamentos() ?? []).filter((nombre) => !esDepartamento(nombre)));

  // ---- Carga masiva ----
  protected readonly nombreArchivo = signal<string | null>(null);
  protected readonly lectura = signal<LecturaRutas | null>(null);
  protected readonly cargando = signal(false);
  protected readonly resultadoCarga = signal<ResultadoCargaRutas | null>(null);

  constructor() {
    this.cargarDepartamentos();
  }

  protected refrescar(): void {
    this.cargarDepartamentos();
    this.solicitud.set({ tipo: 'red-vial' });
  }

  // Al elegir los dos departamentos proponemos la distancia real; se puede cambiar a mano.
  protected proponerDistancia(): void {
    this.formRuta.controls.distancia.setValue(this.real()?.toString() ?? '');
  }

  // El backend valida la distancia y los nombres, y explica qué está mal.
  protected registrar(): void {
    if (this.formRuta.invalid) {
      this.formRuta.markAllAsTouched();
      return;
    }
    this.registrando.set(true);
    this.errorRegistro.set(null);
    this.redVial.registrar(this.formRuta.getRawValue()).subscribe({
      next: ({ nueva, origen, destino, distanciaTexto }) => {
        this.registrando.set(false);
        this.formRuta.reset();
        this.notificaciones.exito(
          nueva
            ? `Agregamos la ruta ${origen} → ${destino} (${distanciaTexto})`
            : `La ruta ${origen} → ${destino} ya existía: ahora mide ${distanciaTexto}`,
        );
        this.refrescar();
      },
      error: (error: unknown) => {
        this.errorRegistro.set(mensajeDeError(error));
        this.registrando.set(false);
      },
    });
  }

  // ---- Carga masiva ----

  protected async leerArchivo(archivo: File): Promise<void> {
    this.prepararCarga(archivo.name, await archivo.arrayBuffer());
  }

  protected usarEjemplo(): void {
    this.prepararCarga('ejemplo (rutas.txt)', new TextEncoder().encode(EJEMPLO_RUTAS).buffer);
  }

  protected descartarArchivo(): void {
    this.nombreArchivo.set(null);
    this.lectura.set(null);
  }

  protected enviarCarga(): void {
    const lectura = this.lectura();
    if (!lectura?.valido) return;
    this.cargando.set(true);
    this.redVial.cargaMasiva(lectura.contenido).subscribe({
      next: (resultado) => {
        this.resultadoCarga.set(resultado);
        this.cargando.set(false);
        this.descartarArchivo();
        if (resultado.insertados + resultado.actualizados > 0) {
          this.notificaciones.exito(
            `Agregamos ${resultado.insertados} ruta(s) y actualizamos ${resultado.actualizados}`,
          );
          this.refrescar();
        } else {
          this.notificaciones.info('No entró ninguna ruta; revisa los motivos en el resumen.');
        }
      },
      error: (error: unknown) => {
        this.notificaciones.error(mensajeDeError(error));
        this.cargando.set(false);
      },
    });
  }

  private prepararCarga(nombre: string, contenido: ArrayBuffer): void {
    this.nombreArchivo.set(nombre);
    this.resultadoCarga.set(null);
    this.lectura.set(leerArchivoRutas(contenido));
  }

  private cargarDepartamentos(): void {
    this.error.set(null);
    this.redVial.departamentos().subscribe({
      next: (departamentos) => this.departamentos.set(departamentos),
      error: (error: unknown) => this.error.set(mensajeDeError(error)),
    });
  }
}

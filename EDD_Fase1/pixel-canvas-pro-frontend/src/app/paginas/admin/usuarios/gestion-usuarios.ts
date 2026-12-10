import { Component, computed, inject, signal } from '@angular/core';
import { FormsModule, NonNullableFormBuilder, ReactiveFormsModule, Validators } from '@angular/forms';
import { Observable } from 'rxjs';

import { InsigniaSemaforo } from '../../../compartido/insignias/insignia-semaforo';
import { NotificacionesService } from '../../../compartido/notificaciones/notificaciones.service';
import { DatosRegistro, ResultadoCargaMasiva, Usuario, mensajeDeError } from '../../../core/modelos';
import { UsuariosService } from '../../../core/servicios/usuarios.service';
import {
  EJEMPLO_CARGA_MASIVA,
  LecturaCargaMasiva,
  filtrarUsuarios,
  interpretarBusqueda,
  leerCargaMasiva,
} from '../admin-utilidades';

// Gestión de usuarios (4.5.3) sobre el BST: buscar por id o correo, registrar a mano, carga masiva
// desde un archivo JSON con el resumen de lo que entró y lo que no, y eliminar con confirmación.
@Component({
  selector: 'app-gestion-usuarios',
  imports: [FormsModule, ReactiveFormsModule, InsigniaSemaforo],
  templateUrl: './gestion-usuarios.html',
  styleUrl: './gestion-usuarios.css',
})
export class GestionUsuarios {
  private readonly usuariosService = inject(UsuariosService);
  private readonly notificaciones = inject(NotificacionesService);
  private readonly fb = inject(NonNullableFormBuilder);

  protected readonly usuarios = signal<Usuario[] | null>(null);
  protected readonly error = signal<string | null>(null);
  protected readonly ocupado = signal<number | null>(null);

  // ---- Búsqueda ----
  protected readonly busqueda = signal('');
  protected readonly visibles = computed(() => filtrarUsuarios(this.usuarios() ?? [], this.busqueda()));
  // Resultado de buscar en el BST: el usuario encontrado o el mensaje del backend.
  protected readonly encontrado = signal<Usuario | null>(null);
  protected readonly errorBusqueda = signal<string | null>(null);
  protected readonly buscando = signal(false);
  protected readonly busquedaValida = computed(() => interpretarBusqueda(this.busqueda()) !== null);

  // ---- Registro manual ----
  protected readonly registrando = signal(false);
  protected readonly errorRegistro = signal<string | null>(null);
  protected readonly formRegistro = this.fb.group({
    id: [''],
    nombre: ['', Validators.required],
    correo: ['', [Validators.required, Validators.email]],
    contrasena: ['', Validators.required],
  });

  // ---- Carga masiva ----
  protected readonly nombreArchivo = signal<string | null>(null);
  protected readonly lectura = signal<LecturaCargaMasiva | null>(null);
  protected readonly cargando = signal(false);
  protected readonly resultadoCarga = signal<ResultadoCargaMasiva | null>(null);
  protected readonly arrastrando = signal(false);

  constructor() {
    this.cargar();
  }

  protected cargar(): void {
    this.error.set(null);
    this.usuariosService.listar().subscribe({
      next: (usuarios) => this.usuarios.set(usuarios),
      error: (error: unknown) => {
        this.error.set(mensajeDeError(error));
        this.usuarios.set([]);
      },
    });
  }

  // Búsqueda en el BST: por id baja por el árbol; por correo lo recorre completo.
  protected buscar(): void {
    const busqueda = interpretarBusqueda(this.busqueda());
    if (busqueda === null) return;
    const peticion: Observable<Usuario> =
      busqueda.por === 'id'
        ? this.usuariosService.buscarPorId(busqueda.id)
        : this.usuariosService.buscarPorCorreo(busqueda.correo);
    this.buscando.set(true);
    this.encontrado.set(null);
    this.errorBusqueda.set(null);
    peticion.subscribe({
      next: (usuario) => {
        this.encontrado.set(usuario);
        this.buscando.set(false);
      },
      error: (error: unknown) => {
        this.errorBusqueda.set(mensajeDeError(error));
        this.buscando.set(false);
      },
    });
  }

  protected limpiarBusqueda(): void {
    this.busqueda.set('');
    this.encontrado.set(null);
    this.errorBusqueda.set(null);
  }

  protected registrar(): void {
    if (this.formRegistro.invalid) {
      this.formRegistro.markAllAsTouched();
      return;
    }
    const { id, nombre, correo, contrasena } = this.formRegistro.getRawValue();
    const datos: DatosRegistro = { nombre: nombre.trim(), correo: correo.trim(), contrasena };
    const textoId = id.trim();
    if (textoId !== '') {
      if (!/^\d+$/.test(textoId)) {
        this.errorRegistro.set('El id debe ser un número entero positivo, o lo dejamos vacío para asignarlo solo.');
        return;
      }
      datos.id = Number(textoId);
    }
    this.registrando.set(true);
    this.errorRegistro.set(null);
    this.usuariosService.registrar(datos).subscribe({
      next: (usuario) => {
        this.registrando.set(false);
        this.formRegistro.reset();
        this.notificaciones.exito(`Registramos a ${usuario.nombre} con el id ${usuario.id}`);
        this.cargar();
      },
      error: (error: unknown) => {
        this.errorRegistro.set(mensajeDeError(error));
        this.registrando.set(false);
      },
    });
  }

  protected async eliminar(usuario: Usuario): Promise<void> {
    const obras = usuario.totalObras ?? 0;
    const confirmado = await this.notificaciones.confirmar({
      titulo: 'Eliminar usuario',
      mensaje:
        `¿Eliminamos a ${usuario.nombre} (ID ${usuario.id}) del BST?\n` +
        `También se borra su cartera con ${obras} obra(s) y se cierran sus sesiones. No se puede deshacer.`,
      aceptar: 'Eliminar',
      peligro: true,
    });
    if (!confirmado) return;
    this.ocupado.set(usuario.id);
    this.usuariosService.eliminar(usuario.id).subscribe({
      next: (resultado) => {
        this.usuarios.update((lista) => (lista ?? []).filter((u) => u.id !== usuario.id));
        if (this.encontrado()?.id === usuario.id) this.encontrado.set(null);
        this.notificaciones.exito(
          `${resultado.mensaje}: liberamos ${resultado.obrasLiberadas} obra(s) y cerramos ${resultado.sesionesCerradas} sesión(es)`,
        );
        this.ocupado.set(null);
      },
      error: (error: unknown) => {
        this.notificaciones.error(mensajeDeError(error));
        this.ocupado.set(null);
      },
    });
  }

  // ---- Carga masiva ----

  protected elegirArchivo(evento: Event): void {
    const entrada = evento.target as HTMLInputElement;
    const archivo = entrada.files?.[0];
    if (archivo) void this.leerArchivo(archivo);
    entrada.value = '';
  }

  protected soltar(evento: DragEvent): void {
    evento.preventDefault();
    this.arrastrando.set(false);
    const archivo = evento.dataTransfer?.files?.[0];
    if (archivo) void this.leerArchivo(archivo);
  }

  protected sobre(evento: DragEvent): void {
    evento.preventDefault();
    this.arrastrando.set(true);
  }

  protected usarEjemplo(): void {
    this.nombreArchivo.set('ejemplo (usuarios_carga_masiva.json)');
    this.lectura.set(leerCargaMasiva(EJEMPLO_CARGA_MASIVA));
    this.resultadoCarga.set(null);
  }

  protected descartarArchivo(): void {
    this.nombreArchivo.set(null);
    this.lectura.set(null);
  }

  protected enviarCarga(): void {
    const lectura = this.lectura();
    if (!lectura?.valido) return;
    this.cargando.set(true);
    this.usuariosService.cargaMasiva(lectura.contenido).subscribe({
      next: (resultado) => {
        this.resultadoCarga.set(resultado);
        this.cargando.set(false);
        this.nombreArchivo.set(null);
        this.lectura.set(null);
        if (resultado.insertados > 0) {
          this.notificaciones.exito(`Cargamos ${resultado.insertados} de ${resultado.total} usuario(s)`);
          this.cargar();
        } else {
          this.notificaciones.info('No entró ningún usuario; revisa los motivos en el resumen.');
        }
      },
      error: (error: unknown) => {
        this.notificaciones.error(mensajeDeError(error));
        this.cargando.set(false);
      },
    });
  }

  private async leerArchivo(archivo: File): Promise<void> {
    this.nombreArchivo.set(archivo.name);
    this.resultadoCarga.set(null);
    this.lectura.set(leerCargaMasiva(await archivo.text()));
  }
}

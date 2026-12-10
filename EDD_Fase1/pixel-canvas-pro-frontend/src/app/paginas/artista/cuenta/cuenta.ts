import { Component, computed, inject, signal } from '@angular/core';
import { NonNullableFormBuilder, ReactiveFormsModule, Validators } from '@angular/forms';

import { InsigniaSemaforo } from '../../../compartido/insignias/insignia-semaforo';
import { NotificacionesService } from '../../../compartido/notificaciones/notificaciones.service';
import { progresoSemaforo } from '../../../compartido/utilidades/semaforo';
import { DatosCuenta, mensajeDeError } from '../../../core/modelos';
import { AuthService } from '../../../core/servicios/auth.service';
import { UsuariosService } from '../../../core/servicios/usuarios.service';

// Gestión de cuenta del artista (BST): ver su ficha y cambiar nombre, correo o contraseña con
// PUT /api/cuenta. El backend valida que el correo nuevo no lo use otro usuario.
@Component({
  selector: 'app-cuenta',
  imports: [ReactiveFormsModule, InsigniaSemaforo],
  templateUrl: './cuenta.html',
  styleUrl: './cuenta.css',
})
export class Cuenta {
  protected readonly auth = inject(AuthService);
  private readonly usuarios = inject(UsuariosService);
  private readonly notificaciones = inject(NotificacionesService);
  private readonly fb = inject(NonNullableFormBuilder);

  protected readonly guardandoDatos = signal(false);
  protected readonly guardandoClave = signal(false);
  protected readonly errorDatos = signal<string | null>(null);
  protected readonly errorClave = signal<string | null>(null);

  protected readonly formDatos = this.fb.group({
    nombre: [this.auth.usuario()?.nombre ?? '', Validators.required],
    correo: [this.auth.usuario()?.correo ?? '', [Validators.required, Validators.email]],
  });

  protected readonly formClave = this.fb.group({
    contrasena: ['', [Validators.required, Validators.minLength(4)]],
    confirmacion: ['', Validators.required],
  });

  protected readonly progreso = computed(() => progresoSemaforo(this.auth.usuario()?.obrasAprobadas ?? 0));
  // Iniciales para el avatar de píxeles.
  protected readonly iniciales = computed(() =>
    (this.auth.usuario()?.nombre ?? '?')
      .split(/\s+/)
      .filter(Boolean)
      .slice(0, 2)
      .map((parte) => parte[0].toUpperCase())
      .join(''),
  );

  constructor() {
    // Traemos los datos frescos (el semáforo puede haber cambiado) sin pisar lo que se esté escribiendo.
    this.auth.refrescarUsuario().subscribe({
      next: (usuario) => {
        if (this.formDatos.pristine) this.formDatos.reset({ nombre: usuario.nombre, correo: usuario.correo });
      },
      error: () => undefined,
    });
  }

  protected guardarDatos(): void {
    if (this.formDatos.invalid) {
      this.formDatos.markAllAsTouched();
      return;
    }
    const usuario = this.auth.usuario();
    const { nombre, correo } = this.formDatos.getRawValue();
    // Solo mandamos lo que cambió.
    const cambios: DatosCuenta = {};
    if (nombre.trim() !== usuario?.nombre) cambios.nombre = nombre.trim();
    if (correo.trim().toLowerCase() !== usuario?.correo.toLowerCase()) cambios.correo = correo.trim();
    if (Object.keys(cambios).length === 0) {
      this.notificaciones.info('No hay cambios que guardar.');
      return;
    }
    this.guardandoDatos.set(true);
    this.errorDatos.set(null);
    this.usuarios.actualizarCuenta(cambios).subscribe({
      next: (actualizado) => {
        this.auth.actualizarUsuario(actualizado);
        this.formDatos.reset({ nombre: actualizado.nombre, correo: actualizado.correo });
        this.guardandoDatos.set(false);
        this.notificaciones.exito('Actualizamos tus datos');
      },
      error: (error: unknown) => {
        this.errorDatos.set(mensajeDeError(error));
        this.guardandoDatos.set(false);
      },
    });
  }

  protected cambiarClave(): void {
    if (this.formClave.invalid) {
      this.formClave.markAllAsTouched();
      return;
    }
    const { contrasena, confirmacion } = this.formClave.getRawValue();
    if (contrasena !== confirmacion) {
      this.errorClave.set('Las contraseñas no coinciden.');
      return;
    }
    this.guardandoClave.set(true);
    this.errorClave.set(null);
    this.usuarios.actualizarCuenta({ contrasena }).subscribe({
      next: (actualizado) => {
        this.auth.actualizarUsuario(actualizado);
        this.formClave.reset();
        this.guardandoClave.set(false);
        this.notificaciones.exito('Cambiamos tu contraseña');
      },
      error: (error: unknown) => {
        this.errorClave.set(mensajeDeError(error));
        this.guardandoClave.set(false);
      },
    });
  }

  protected descartar(): void {
    const usuario = this.auth.usuario();
    this.formDatos.reset({ nombre: usuario?.nombre ?? '', correo: usuario?.correo ?? '' });
    this.errorDatos.set(null);
  }
}

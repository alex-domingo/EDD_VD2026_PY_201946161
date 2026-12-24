import { Component, inject, signal } from '@angular/core';
import { NonNullableFormBuilder, ReactiveFormsModule, Validators } from '@angular/forms';
import { ActivatedRoute, Router } from '@angular/router';
import { Observable } from 'rxjs';

import { Usuario, mensajeDeError } from '../../core/modelos';
import { AuthService } from '../../core/servicios/auth.service';

type Modo = 'login' | 'registro';

// Pantalla de entrada (4.5.1): alterna entre iniciar sesión y registrar un artista nuevo.
// Los mensajes de error vienen tal cual del backend (credenciales inválidas, correo repetido...).
@Component({
  selector: 'app-login',
  imports: [ReactiveFormsModule],
  templateUrl: './login.html',
  styleUrl: './login.css',
})
export class Login {
  private readonly auth = inject(AuthService);
  private readonly router = inject(Router);
  private readonly ruta = inject(ActivatedRoute);
  private readonly fb = inject(NonNullableFormBuilder);

  protected readonly modo = signal<Modo>('login');
  protected readonly enviando = signal(false);
  protected readonly error = signal<string | null>(null);
  protected readonly aviso = signal<string | null>(
    this.ruta.snapshot.queryParamMap.get('motivo') === 'sesion'
      ? 'Tu sesión terminó. Vuelve a iniciar sesión.'
      : null,
  );

  protected readonly formLogin = this.fb.group({
    correo: ['', [Validators.required, Validators.email]],
    contrasena: ['', Validators.required],
  });

  protected readonly formRegistro = this.fb.group({
    nombre: ['', Validators.required],
    correo: ['', [Validators.required, Validators.email]],
    contrasena: ['', [Validators.required, Validators.minLength(4)]],
    confirmacion: ['', Validators.required],
  });

  protected cambiarModo(modo: Modo): void {
    this.modo.set(modo);
    this.error.set(null);
  }

  protected iniciarSesion(): void {
    if (this.formLogin.invalid) {
      this.formLogin.markAllAsTouched();
      return;
    }
    this.enviar(this.auth.iniciarSesion(this.formLogin.getRawValue()));
  }

  protected registrarse(): void {
    if (this.formRegistro.invalid) {
      this.formRegistro.markAllAsTouched();
      return;
    }
    const { nombre, correo, contrasena, confirmacion } = this.formRegistro.getRawValue();
    if (contrasena !== confirmacion) {
      this.error.set('Las contraseñas no coinciden.');
      return;
    }
    this.enviar(this.auth.registrarse({ nombre, correo, contrasena }));
  }

  // Si el usuario venía de una ruta protegida (?volver=...), lo regresamos ahí cuando le corresponde.
  private enviar(peticion: Observable<Usuario>): void {
    this.enviando.set(true);
    this.error.set(null);
    this.aviso.set(null);
    peticion.subscribe({
      next: (usuario) => {
        this.enviando.set(false);
        const volver = this.ruta.snapshot.queryParamMap.get('volver');
        const prefijo = usuario.rol === 'ADMIN' ? '/admin' : '/artista';
        void this.router.navigateByUrl(volver?.startsWith(prefijo) ? volver : this.auth.rutaInicio());
      },
      error: (error: unknown) => {
        this.enviando.set(false);
        this.error.set(mensajeDeError(error));
      },
    });
  }
}

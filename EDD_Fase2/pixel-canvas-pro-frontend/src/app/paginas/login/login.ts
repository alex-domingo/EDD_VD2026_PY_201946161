import { Component, inject, signal } from '@angular/core';
import { NonNullableFormBuilder, ReactiveFormsModule, Validators } from '@angular/forms';
import { ActivatedRoute, Router } from '@angular/router';
import { Observable } from 'rxjs';

import { CuentaSesion, mensajeDeError } from '../../core/modelos';
import { AuthService } from '../../core/servicios/auth.service';

type Modo = 'login' | 'cliente' | 'registro';

// 13 dígitos; dejamos escribirlos con espacios, como en el documento: 1234 56789 0101.
const PATRON_DPI = /^\s*(\d\s*){13}$/;

// Pantalla de entrada (4.5.1): alterna entre iniciar sesión con correo, entrar como cliente con el DPI
// y registrar un artista nuevo. Los mensajes de error vienen tal cual del backend (credenciales
// inválidas, cuenta bloqueada, correo repetido...).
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

  protected readonly formCliente = this.fb.group({
    dpi: ['', [Validators.required, Validators.pattern(PATRON_DPI)]],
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

  protected iniciarSesionCliente(): void {
    if (this.formCliente.invalid) {
      this.formCliente.markAllAsTouched();
      return;
    }
    this.enviar(this.auth.iniciarSesionCliente(this.formCliente.getRawValue()));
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

  // Si la cuenta venía de una ruta protegida (?volver=...), lo regresamos ahí cuando le corresponde.
  private enviar(peticion: Observable<CuentaSesion>): void {
    this.enviando.set(true);
    this.error.set(null);
    this.aviso.set(null);
    peticion.subscribe({
      next: () => {
        this.enviando.set(false);
        const volver = this.ruta.snapshot.queryParamMap.get('volver');
        const inicio = this.auth.rutaInicio();
        void this.router.navigateByUrl(volver?.startsWith(inicio) ? volver : inicio);
      },
      error: (error: unknown) => {
        this.enviando.set(false);
        this.error.set(mensajeDeError(error));
      },
    });
  }
}

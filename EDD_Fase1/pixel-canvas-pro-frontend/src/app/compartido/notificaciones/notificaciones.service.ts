import { Injectable, signal } from '@angular/core';

export type TipoAviso = 'exito' | 'error' | 'info';

export interface Aviso {
  id: number;
  tipo: TipoAviso;
  texto: string;
}

export interface OpcionesConfirmacion {
  titulo: string;
  mensaje: string;
  aceptar?: string;
  cancelar?: string;
  // Pintamos el botón de aceptar en rojo (eliminar, descartar cambios...).
  peligro?: boolean;
}

interface ConfirmacionPendiente extends OpcionesConfirmacion {
  responder: (respuesta: boolean) => void;
}

// Avisos flotantes (toasts) y ventanas de confirmación con el estilo retro, en lugar de alert() y
// confirm() del navegador. LayoutPanel dibuja ambos con el componente Notificaciones.
@Injectable({ providedIn: 'root' })
export class NotificacionesService {
  private siguienteId = 1;
  private readonly listaAvisos = signal<Aviso[]>([]);
  private readonly confirmacionActual = signal<ConfirmacionPendiente | null>(null);

  readonly avisos = this.listaAvisos.asReadonly();
  readonly confirmacion = this.confirmacionActual.asReadonly();

  exito(texto: string): void {
    this.avisar('exito', texto);
  }

  error(texto: string): void {
    this.avisar('error', texto, 7000);
  }

  info(texto: string): void {
    this.avisar('info', texto);
  }

  cerrarAviso(id: number): void {
    this.listaAvisos.update((avisos) => avisos.filter((aviso) => aviso.id !== id));
  }

  // Devolvemos una promesa que se resuelve con true (aceptar) o false (cancelar o Escape).
  confirmar(opciones: OpcionesConfirmacion): Promise<boolean> {
    // Si había otra pregunta abierta la damos por cancelada.
    this.confirmacionActual()?.responder(false);
    return new Promise<boolean>((resolver) => {
      this.confirmacionActual.set({
        ...opciones,
        responder: (respuesta) => {
          this.confirmacionActual.set(null);
          resolver(respuesta);
        },
      });
    });
  }

  responder(respuesta: boolean): void {
    this.confirmacionActual()?.responder(respuesta);
  }

  private avisar(tipo: TipoAviso, texto: string, duracion = 4000): void {
    const aviso: Aviso = { id: this.siguienteId++, tipo, texto };
    // Mostramos como máximo cuatro avisos a la vez.
    this.listaAvisos.update((avisos) => [...avisos.slice(-3), aviso]);
    setTimeout(() => this.cerrarAviso(aviso.id), duracion);
  }
}

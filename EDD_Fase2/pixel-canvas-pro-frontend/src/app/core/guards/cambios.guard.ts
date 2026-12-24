import { inject } from '@angular/core';
import { CanDeactivateFn } from '@angular/router';

import { NotificacionesService } from '../../compartido/notificaciones/notificaciones.service';

// Lo implementan las pantallas que pueden tener cambios sin guardar (el editor de lienzo).
export interface ConCambiosPendientes {
  tieneCambiosPendientes(): boolean;
}

// Antes de salir de una pantalla con cambios sin guardar preguntamos si los descartamos.
export const cambiosGuard: CanDeactivateFn<ConCambiosPendientes> = (pantalla) => {
  if (!pantalla.tieneCambiosPendientes()) return true;
  return inject(NotificacionesService).confirmar({
    titulo: 'Cambios sin guardar',
    mensaje: 'El lienzo tiene cambios que no guardaste. Si sales ahora, se pierden.',
    aceptar: 'Salir sin guardar',
    cancelar: 'Seguir editando',
    peligro: true,
  });
};

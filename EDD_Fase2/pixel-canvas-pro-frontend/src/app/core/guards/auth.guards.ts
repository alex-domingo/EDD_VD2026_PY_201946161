import { inject } from '@angular/core';
import { CanActivateFn, Router } from '@angular/router';

import { Rol } from '../modelos';
import { AuthService } from '../servicios/auth.service';

// Fábrica de guards por rol: sin sesión vamos al login (recordando a dónde quería ir);
// con el rol equivocado vamos al inicio que le toca a ese usuario.
function guardPorRol(rol: Rol): CanActivateFn {
  return (_ruta, estado) => {
    const auth = inject(AuthService);
    const router = inject(Router);
    const usuario = auth.usuario();

    if (!auth.autenticado() || usuario === null) {
      return router.createUrlTree(['/login'], { queryParams: { volver: estado.url } });
    }
    if (usuario.rol !== rol) {
      return router.parseUrl(auth.rutaInicio());
    }
    return true;
  };
}

export const artistaGuard: CanActivateFn = guardPorRol('ARTISTA');
export const adminGuard: CanActivateFn = guardPorRol('ADMIN');

// El login y el registro solo tienen sentido sin sesión: si ya entró, lo mandamos a su panel.
export const invitadoGuard: CanActivateFn = () => {
  const auth = inject(AuthService);
  return auth.autenticado() ? inject(Router).parseUrl(auth.rutaInicio()) : true;
};


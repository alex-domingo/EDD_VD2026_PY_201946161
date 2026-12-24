import { HttpInterceptorFn } from '@angular/common/http';
import { inject } from '@angular/core';

import { URL_API } from '../configuracion';
import { AuthService } from '../servicios/auth.service';

// Agregamos Authorization: Bearer <token> a cada petición hacia nuestra API cuando hay sesión.
export const tokenInterceptor: HttpInterceptorFn = (peticion, siguiente) => {
  const token = inject(AuthService).token();
  if (token === null || !peticion.url.startsWith(URL_API)) {
    return siguiente(peticion);
  }
  return siguiente(peticion.clone({ setHeaders: { Authorization: `Bearer ${token}` } }));
};

import { HttpErrorResponse, HttpInterceptorFn } from '@angular/common/http';
import { inject } from '@angular/core';
import { catchError, from, switchMap, throwError } from 'rxjs';

import { URL_API } from '../configuracion';
import { CuerpoErrorApi, ErrorApi } from '../modelos';
import { AuthService } from '../servicios/auth.service';

// Convertimos cualquier error HTTP en un ErrorApi con { estado, tipo, mensaje }, así las pantallas
// muestran siempre el mensaje del backend. Si el backend dice que la sesión ya no sirve, la cerramos.
export const erroresInterceptor: HttpInterceptorFn = (peticion, siguiente) => {
  const auth = inject(AuthService);

  return siguiente(peticion).pipe(
    catchError((error: unknown) => {
      if (!(error instanceof HttpErrorResponse)) return throwError(() => error);

      return from(leerCuerpo(error.error)).pipe(
        switchMap((cuerpo) => {
          const errorApi = crearErrorApi(error, cuerpo);
          // /auth/sesion lo maneja restaurarSesion; el login responde 401 por credenciales, no por sesión.
          const esRutaDeSesion = peticion.url.startsWith(`${URL_API}/auth/`);
          if (errorApi.estado === 401 && !esRutaDeSesion) {
            auth.sesionExpirada();
          }
          return throwError(() => errorApi);
        }),
      );
    }),
  );
};

// El cuerpo del error llega como objeto (JSON), texto (reportes SVG) o Blob (exportar).
async function leerCuerpo(cuerpo: unknown): Promise<Partial<CuerpoErrorApi> | null> {
  try {
    if (cuerpo instanceof Blob) cuerpo = await cuerpo.text();
    if (typeof cuerpo === 'string') cuerpo = JSON.parse(cuerpo);
  } catch {
    return null;
  }
  return cuerpo !== null && typeof cuerpo === 'object' ? (cuerpo as Partial<CuerpoErrorApi>) : null;
}

export function crearErrorApi(error: HttpErrorResponse, cuerpo: Partial<CuerpoErrorApi> | null): ErrorApi {
  // Estado 0: el navegador no recibió respuesta (backend apagado, proxy sin destino, etc.).
  if (error.status === 0) {
    return new ErrorApi(
      0,
      'SIN_CONEXION',
      'No pudimos conectar con el servidor. Revisa que el backend esté corriendo en el puerto 8080.',
    );
  }
  if (cuerpo && typeof cuerpo.error === 'string') {
    return new ErrorApi(error.status, cuerpo.tipo ?? 'DESCONOCIDO', cuerpo.error);
  }
  // El proxy de ng serve responde 500/504 sin JSON cuando el backend no está levantado.
  if (error.status === 502 || error.status === 503 || error.status === 504) {
    return new ErrorApi(error.status, 'SIN_CONEXION', 'El servidor no responde. ¿Está levantado el backend?');
  }
  return new ErrorApi(error.status, 'DESCONOCIDO', `Error ${error.status}: ${error.statusText || 'sin detalle'}`);
}

import {
  ApplicationConfig,
  inject,
  provideAppInitializer,
  provideBrowserGlobalErrorListeners,
} from '@angular/core';
import { provideHttpClient, withFetch, withInterceptors } from '@angular/common/http';
import { provideRouter, withComponentInputBinding } from '@angular/router';

import { routes } from './app.routes';
import { erroresInterceptor } from './core/interceptores/errores.interceptor';
import { tokenInterceptor } from './core/interceptores/token.interceptor';
import { AuthService } from './core/servicios/auth.service';

export const appConfig: ApplicationConfig = {
  providers: [
    provideBrowserGlobalErrorListeners(),
    provideRouter(routes, withComponentInputBinding()),
    // Primero agregamos el token y luego traducimos los errores al formato de la API.
    provideHttpClient(withFetch(), withInterceptors([tokenInterceptor, erroresInterceptor])),
    // Antes de la primera navegación comprobamos si el token guardado sigue siendo válido.
    provideAppInitializer(() => inject(AuthService).restaurarSesion()),
  ],
};

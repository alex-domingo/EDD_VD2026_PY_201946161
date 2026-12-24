import { Component } from '@angular/core';
import { RouterLink } from '@angular/router';

@Component({
  selector: 'app-no-encontrada',
  imports: [RouterLink],
  template: `
    <section class="tarjeta tarjeta-color fondo-rosa no-encontrada">
      <h1 class="pixel">404</h1>
      <p>Game over: no encontramos esta página.</p>
      <a class="boton boton-primario" routerLink="/">Volver al inicio</a>
    </section>
  `,
  styles: `
    .no-encontrada { max-width: 24rem; margin: 15vh auto; text-align: center; }
    h1 { font-size: 4rem; margin: 0; }
    p { font-weight: 700; }
  `,
})
export class NoEncontrada {}

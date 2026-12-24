import { Component, input, output, signal } from '@angular/core';

// Recuadro para elegir un archivo con un clic o arrastrándolo. Solo entregamos el archivo; cada
// pantalla decide cómo leerlo.
@Component({
  selector: 'app-zona-archivo',
  template: `
    <label class="zona" [class.arrastrando]="arrastrando()" (dragover)="sobre($event)"
           (dragleave)="arrastrando.set(false)" (drop)="soltar($event)">
      <input type="file" [accept]="acepta()" (change)="elegir($event)" />
      <span class="pixel">⇪ Arrastra el archivo o haz clic</span>
    </label>
  `,
  styles: `
    .zona {
      display: grid; place-items: center; min-height: 5.5rem; padding: var(--espacio-3);
      border: 3px dashed var(--negro); background: var(--crema);
      font-size: 0.8rem; text-align: center; text-transform: uppercase; cursor: pointer;
    }
    .zona:hover, .zona.arrastrando { background: #fff8d6; }
    .zona:focus-within { outline: 3px solid var(--negro); outline-offset: 3px; }
    input { position: absolute; width: 1px; height: 1px; overflow: hidden; clip-path: inset(50%); }
  `,
})
export class ZonaArchivo {
  // Extensiones que ofrece el explorador de archivos, por ejemplo ".txt,text/plain".
  readonly acepta = input('');
  readonly archivo = output<File>();

  protected readonly arrastrando = signal(false);

  protected elegir(evento: Event): void {
    const entrada = evento.target as HTMLInputElement;
    const archivo = entrada.files?.[0];
    if (archivo) this.archivo.emit(archivo);
    // Limpiamos la entrada para poder elegir otra vez el mismo archivo.
    entrada.value = '';
  }

  protected soltar(evento: DragEvent): void {
    evento.preventDefault();
    this.arrastrando.set(false);
    const archivo = evento.dataTransfer?.files?.[0];
    if (archivo) this.archivo.emit(archivo);
  }

  protected sobre(evento: DragEvent): void {
    evento.preventDefault();
    this.arrastrando.set(true);
  }
}

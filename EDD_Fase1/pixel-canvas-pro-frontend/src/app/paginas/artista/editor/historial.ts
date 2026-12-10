import { MapaPixeles } from '../../../compartido/lienzo/lienzo';

// Un cambio de una celda: el color que tenía y el que quedó (undefined = celda vacía).
interface CambioCelda {
  antes: string | undefined;
  despues: string | undefined;
}

// Un paso del historial agrupa todas las celdas de un trazo, un relleno o una importación,
// así "Deshacer" revierte la acción completa y no celda por celda.
type Paso = Map<string, CambioCelda>;

const PASOS_MAXIMOS = 200;

// Historial de deshacer y rehacer del editor. Trabaja sobre el mismo Map de píxeles del editor.
export class HistorialLienzo {
  private deshacerPasos: Paso[] = [];
  private rehacerPasos: Paso[] = [];
  private actual: Paso | null = null;

  constructor(private readonly mapa: MapaPixeles) {}

  get puedeDeshacer(): boolean {
    return this.deshacerPasos.length > 0;
  }

  get puedeRehacer(): boolean {
    return this.rehacerPasos.length > 0;
  }

  // Abrimos un paso; todos los cambios hasta cerrarPaso() se deshacen juntos.
  abrirPaso(): void {
    this.cerrarPaso();
    this.actual = new Map();
  }

  // Pintamos (color) o borramos (undefined) una celda. Devolvemos true si algo cambió.
  cambiar(clave: string, color: string | undefined): boolean {
    const antes = this.mapa.get(clave);
    if (antes === color) return false;
    if (color === undefined) this.mapa.delete(clave);
    else this.mapa.set(clave, color);

    const paso = this.actual ?? new Map<string, CambioCelda>();
    const previo = paso.get(clave);
    // Si la celda ya cambió en este paso, conservamos su color original.
    paso.set(clave, { antes: previo ? previo.antes : antes, despues: color });
    if (this.actual === null) this.guardar(paso);
    return true;
  }

  cerrarPaso(): void {
    if (this.actual !== null && this.actual.size > 0) this.guardar(this.actual);
    this.actual = null;
  }

  deshacer(): boolean {
    this.cerrarPaso();
    const paso = this.deshacerPasos.pop();
    if (!paso) return false;
    this.aplicar(paso, 'antes');
    this.rehacerPasos.push(paso);
    return true;
  }

  rehacer(): boolean {
    this.cerrarPaso();
    const paso = this.rehacerPasos.pop();
    if (!paso) return false;
    this.aplicar(paso, 'despues');
    this.deshacerPasos.push(paso);
    return true;
  }

  limpiar(): void {
    this.deshacerPasos = [];
    this.rehacerPasos = [];
    this.actual = null;
  }

  private guardar(paso: Paso): void {
    this.deshacerPasos.push(paso);
    if (this.deshacerPasos.length > PASOS_MAXIMOS) this.deshacerPasos.shift();
    // Una acción nueva invalida lo que se podía rehacer.
    this.rehacerPasos = [];
  }

  private aplicar(paso: Paso, lado: keyof CambioCelda): void {
    for (const [clave, cambio] of paso) {
      const color = cambio[lado];
      if (color === undefined) this.mapa.delete(clave);
      else this.mapa.set(clave, color);
    }
  }
}

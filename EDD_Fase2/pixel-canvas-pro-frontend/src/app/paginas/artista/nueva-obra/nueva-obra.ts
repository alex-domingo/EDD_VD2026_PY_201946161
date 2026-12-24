import { Component, computed, inject, signal } from '@angular/core';
import { FormsModule } from '@angular/forms';
import { ActivatedRoute, Router, RouterLink } from '@angular/router';

import {
  LecturaLienzo,
  MapaPixeles,
  PESO_MAXIMO_ARCHIVO_MB,
  TAMANO_MAXIMO,
  TAMANO_PREDETERMINADO,
  leerLienzoJson,
  lienzoDeEjemplo,
} from '../../../compartido/lienzo/lienzo';
import { MiniaturaLienzo } from '../../../compartido/lienzo/miniatura-lienzo';
import { NotificacionesService } from '../../../compartido/notificaciones/notificaciones.service';
import { DatosNuevaObra, mensajeDeError } from '../../../core/modelos';
import { AuthService } from '../../../core/servicios/auth.service';
import { ObrasService } from '../../../core/servicios/obras.service';

type Origen = 'blanco' | 'json';
// 'ajustado' usa el tamaño que ocupa el JSON importado; 'personalizado' deja escribir filas y columnas.
type Tamano = '8' | '16' | '32' | '64' | 'ajustado' | 'personalizado';

const LIENZO_VACIO: MapaPixeles = new Map();

// Nueva obra: un lienzo en blanco del tamaño elegido o uno importado desde un JSON de capas.
// Validamos el JSON en el navegador para mostrar la vista previa y explicar los errores antes de
// enviarlo; el backend lo vuelve a validar al cargarlo en la Matriz Dispersa.
@Component({
  selector: 'app-nueva-obra',
  imports: [FormsModule, RouterLink, MiniaturaLienzo],
  templateUrl: './nueva-obra.html',
  styleUrl: './nueva-obra.css',
})
export class NuevaObra {
  private readonly obras = inject(ObrasService);
  private readonly auth = inject(AuthService);
  private readonly router = inject(Router);
  private readonly notificaciones = inject(NotificacionesService);

  protected readonly maximo = TAMANO_MAXIMO;
  protected readonly lienzoVacio = LIENZO_VACIO;

  protected readonly nombre = signal('');
  protected readonly origen = signal<Origen>(
    inject(ActivatedRoute).snapshot.queryParamMap.get('origen') === 'json' ? 'json' : 'blanco',
  );
  protected readonly tamano = signal<Tamano>('16');
  protected readonly filas = signal(TAMANO_PREDETERMINADO);
  protected readonly columnas = signal(TAMANO_PREDETERMINADO);

  // Importación: el texto del archivo, de dónde vino y el resultado de leerlo.
  protected readonly textoJson = signal('');
  protected readonly nombreArchivo = signal<string | null>(null);
  protected readonly pegarTexto = signal(false);
  protected readonly arrastrando = signal(false);
  protected readonly lectura = computed<LecturaLienzo | string | null>(() => {
    const texto = this.textoJson().trim();
    if (texto === '') return null;
    try {
      return leerLienzoJson(texto);
    } catch (error) {
      return (error as Error).message;
    }
  });
  protected readonly lecturaValida = computed(() => {
    const lectura = this.lectura();
    return typeof lectura === 'object' ? lectura : null;
  });
  protected readonly errorJson = computed(() => {
    const lectura = this.lectura();
    return typeof lectura === 'string' ? lectura : null;
  });

  protected readonly enviando = signal(false);
  protected readonly error = signal<string | null>(null);

  // Tamaño mínimo que pedimos al backend según la opción elegida.
  private readonly tamanoPedido = computed(() => {
    const opcion = this.tamano();
    if (opcion === 'personalizado') return { alto: this.filas(), ancho: this.columnas() };
    if (opcion === 'ajustado') {
      const lectura = this.lecturaValida();
      return { alto: Math.max(lectura?.alto ?? 1, 1), ancho: Math.max(lectura?.ancho ?? 1, 1) };
    }
    return { alto: Number(opcion), ancho: Number(opcion) };
  });

  // Tamaño real del lienzo: si el JSON pinta más lejos, la matriz crece (igual que en el backend).
  protected readonly tamanoFinal = computed(() => {
    const pedido = this.tamanoPedido();
    const lectura = this.origen() === 'json' ? this.lecturaValida() : null;
    return {
      alto: Math.max(pedido.alto, lectura?.alto ?? 0),
      ancho: Math.max(pedido.ancho, lectura?.ancho ?? 0),
    };
  });

  protected readonly tamanoInvalido = computed(() => {
    const { alto, ancho } = this.tamanoPedido();
    const valido = (n: number) => Number.isInteger(n) && n >= 1 && n <= TAMANO_MAXIMO;
    return !valido(alto) || !valido(ancho);
  });

  protected readonly puedeCrear = computed(
    () =>
      this.nombre().trim() !== '' &&
      !this.tamanoInvalido() &&
      !this.enviando() &&
      (this.origen() === 'blanco' || this.lecturaValida() !== null),
  );

  protected elegirOrigen(origen: Origen): void {
    this.origen.set(origen);
    this.error.set(null);
    if (origen === 'json' && this.tamano() !== 'personalizado') this.tamano.set('ajustado');
    if (origen === 'blanco' && this.tamano() === 'ajustado') this.tamano.set('16');
  }

  protected alElegirArchivo(evento: Event): void {
    const entrada = evento.target as HTMLInputElement;
    const archivo = entrada.files?.[0];
    if (archivo) void this.leerArchivo(archivo);
    // Limpiamos la entrada para poder volver a elegir el mismo archivo.
    entrada.value = '';
  }

  protected alSoltar(evento: DragEvent): void {
    evento.preventDefault();
    this.arrastrando.set(false);
    const archivo = evento.dataTransfer?.files?.[0];
    if (archivo) void this.leerArchivo(archivo);
  }

  protected alArrastrar(evento: DragEvent, encima: boolean): void {
    evento.preventDefault();
    this.arrastrando.set(encima);
  }

  protected usarEjemplo(): void {
    this.textoJson.set(JSON.stringify(lienzoDeEjemplo(), null, 2));
    this.nombreArchivo.set('ejemplo_corazon.json');
    if (this.nombre().trim() === '') this.nombre.set('Corazón pixelado');
  }

  protected quitarArchivo(): void {
    this.textoJson.set('');
    this.nombreArchivo.set(null);
  }

  protected crear(): void {
    if (!this.puedeCrear()) return;
    const usuario = this.auth.usuario();
    if (usuario === null) return;

    const { alto, ancho } = this.tamanoPedido();
    const datos: DatosNuevaObra = { nombre: this.nombre().trim(), filas: alto, columnas: ancho };
    const lectura = this.lecturaValida();
    if (this.origen() === 'json' && lectura) datos.lienzo = lectura.lienzo;

    this.enviando.set(true);
    this.error.set(null);
    this.obras.crear(usuario.id, datos).subscribe({
      next: (obra) => {
        this.notificaciones.exito(`Creamos ${obra.codigo}: "${obra.nombre}"`);
        void this.router.navigate(['/artista/obras', obra.id]);
      },
      error: (error: unknown) => {
        this.error.set(mensajeDeError(error));
        this.enviando.set(false);
      },
    });
  }

  private async leerArchivo(archivo: File): Promise<void> {
    if (archivo.size > PESO_MAXIMO_ARCHIVO_MB * 1024 * 1024) {
      this.notificaciones.error(`El archivo pesa más de ${PESO_MAXIMO_ARCHIVO_MB} MB; revisa que sea un lienzo.`);
      return;
    }
    this.textoJson.set(await archivo.text());
    this.nombreArchivo.set(archivo.name);
    this.pegarTexto.set(false);
    // Si no hay nombre todavía, proponemos el del archivo sin la extensión.
    if (this.nombre().trim() === '') this.nombre.set(archivo.name.replace(/\.json$/i, '').replace(/[_-]+/g, ' '));
  }
}

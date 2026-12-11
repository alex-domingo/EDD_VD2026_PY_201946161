import { Capa, Lienzo, Pixel } from '../../core/modelos';

// Utilidades del lienzo en el navegador. El backend guarda la Matriz Dispersa; aquí trabajamos con
// un Map "fila,columna" -> color, que también guarda solo las celdas pintadas (igual de disperso).

export type MapaPixeles = Map<string, string>;

export interface Celda {
  fila: number;
  columna: number;
}

// Resultado de leer un JSON de lienzo: lo validamos antes de mandarlo al backend.
export interface LecturaLienzo {
  lienzo: Lienzo;
  capas: number;
  // Píxeles del archivo, contando repetidos entre capas.
  pixelesArchivo: number;
  // Píxeles que quedan después de aplicar las capas (los repetidos se pisan).
  mapa: MapaPixeles;
  alto: number;
  ancho: number;
}

export const TAMANO_PREDETERMINADO = 16;
// Un JSON de ~30 MB llega a unos 700 x 700 píxeles; dejamos margen (igual que el backend).
export const TAMANO_MAXIMO = 1024;
// Peso máximo del archivo JSON que dejamos importar (el backend acepta peticiones de hasta 64 MB).
export const PESO_MAXIMO_ARCHIVO_MB = 64;

export function clave(fila: number, columna: number): string {
  return `${fila},${columna}`;
}

export function separarClave(texto: string): Celda {
  const [fila, columna] = texto.split(',').map(Number);
  return { fila, columna };
}

// Aceptamos #RRGGBB o #RGB, igual que MatrizDispersa::normalizarColor, y devolvemos #RRGGBB en mayúsculas.
export function normalizarColor(color: string): string | null {
  const texto = color.trim();
  if (/^#[0-9a-f]{6}$/i.test(texto)) return texto.toUpperCase();
  if (/^#[0-9a-f]{3}$/i.test(texto)) {
    return ('#' + [...texto.slice(1)].map((c) => c + c).join('')).toUpperCase();
  }
  return null;
}

// Aplicamos las capas en orden de id_capa (estable si se repite el id); si dos capas pintan la
// misma celda, gana la última. Es la misma regla que sigue el backend al cargar el JSON.
export function aplanarLienzo(lienzo: Lienzo): MapaPixeles {
  const mapa: MapaPixeles = new Map();
  const ordenadas = lienzo
    .map((capa, posicion) => ({ capa, posicion }))
    .sort((a, b) => a.capa.id_capa - b.capa.id_capa || a.posicion - b.posicion);
  for (const { capa } of ordenadas) {
    for (const pixel of capa.pixeles) {
      mapa.set(clave(pixel.fila, pixel.columna), normalizarColor(pixel.color) ?? pixel.color);
    }
  }
  return mapa;
}

// Convertimos el mapa a una sola capa recorrida por filas, como exporta el backend.
export function mapaALienzo(mapa: MapaPixeles): Lienzo {
  const pixeles: Pixel[] = [...mapa.entries()]
    .map(([texto, color]) => ({ ...separarClave(texto), color }))
    .sort((a, b) => a.fila - b.fila || a.columna - b.columna);
  return [{ id_capa: 1, pixeles }];
}

// Tamaño que ocupan los píxeles: fila máxima + 1 y columna máxima + 1.
export function tamanoOcupado(mapa: MapaPixeles): { alto: number; ancho: number } {
  let alto = 0;
  let ancho = 0;
  for (const texto of mapa.keys()) {
    const { fila, columna } = separarClave(texto);
    alto = Math.max(alto, fila + 1);
    ancho = Math.max(ancho, columna + 1);
  }
  return { alto, ancho };
}

// Leemos el texto de un archivo JSON y explicamos con precisión dónde está el error, con los mismos
// mensajes que daría el backend. Lanzamos Error con el mensaje listo para mostrar.
export function leerLienzoJson(texto: string): LecturaLienzo {
  let raiz: unknown;
  try {
    raiz = JSON.parse(texto);
  } catch (error) {
    throw new Error(`El archivo no es un JSON válido: ${(error as Error).message}`);
  }
  if (!Array.isArray(raiz)) {
    throw new Error('El lienzo debe ser un arreglo de capas: [ { "id_capa": 1, "pixeles": [...] } ]');
  }

  const capas: Capa[] = [];
  let pixelesArchivo = 0;
  raiz.forEach((capa: unknown, i) => {
    const contexto = `Capa en la posición ${i}`;
    if (typeof capa !== 'object' || capa === null || Array.isArray(capa)) {
      throw new Error(`${contexto}: cada capa debe ser un objeto`);
    }
    const datos = capa as Record<string, unknown>;
    if (!Number.isInteger(datos['id_capa'])) {
      throw new Error(`${contexto}: el campo "id_capa" debe ser un número entero`);
    }
    if (!Array.isArray(datos['pixeles'])) {
      throw new Error(`${contexto}: falta el arreglo "pixeles"`);
    }
    const idCapa = datos['id_capa'] as number;
    const pixeles = (datos['pixeles'] as unknown[]).map((pixel, p) =>
      leerPixel(pixel, `Capa ${idCapa}, píxel en la posición ${p}`),
    );
    pixelesArchivo += pixeles.length;
    capas.push({ id_capa: idCapa, pixeles });
  });

  const mapa = aplanarLienzo(capas);
  const { alto, ancho } = tamanoOcupado(mapa);
  if (alto > TAMANO_MAXIMO || ancho > TAMANO_MAXIMO) {
    throw new Error(`El lienzo mide ${alto} x ${ancho}; el máximo es ${TAMANO_MAXIMO} x ${TAMANO_MAXIMO}`);
  }
  return { lienzo: capas, capas: capas.length, pixelesArchivo, mapa, alto, ancho };
}

function leerPixel(pixel: unknown, contexto: string): Pixel {
  if (typeof pixel !== 'object' || pixel === null || Array.isArray(pixel)) {
    throw new Error(`${contexto}: cada píxel debe ser un objeto`);
  }
  const datos = pixel as Record<string, unknown>;
  for (const campo of ['fila', 'columna']) {
    if (!Number.isInteger(datos[campo])) {
      throw new Error(`${contexto}: el campo "${campo}" debe ser un número entero`);
    }
    if ((datos[campo] as number) < 0) {
      throw new Error(`${contexto}: el campo "${campo}" no puede ser negativo`);
    }
  }
  if (typeof datos['color'] !== 'string') {
    throw new Error(`${contexto}: falta el campo "color" (texto "#RRGGBB")`);
  }
  const color = normalizarColor(datos['color']);
  if (color === null) {
    throw new Error(`${contexto}: el color "${datos['color']}" no tiene el formato #RRGGBB`);
  }
  return { fila: datos['fila'] as number, columna: datos['columna'] as number, color };
}

// Relleno (cubeta de pintura): todas las celdas conectadas en cruz que tienen el mismo color que la
// inicial (o que están vacías, si la inicial está vacía). Devolvemos las claves que cambian.
export function celdasDeRelleno(
  mapa: MapaPixeles,
  inicio: Celda,
  alto: number,
  ancho: number,
): string[] {
  const objetivo = mapa.get(clave(inicio.fila, inicio.columna)) ?? null;
  const visitadas = new Set<string>();
  const pendientes: Celda[] = [inicio];
  while (pendientes.length > 0) {
    const { fila, columna } = pendientes.pop()!;
    if (fila < 0 || columna < 0 || fila >= alto || columna >= ancho) continue;
    const k = clave(fila, columna);
    if (visitadas.has(k) || (mapa.get(k) ?? null) !== objetivo) continue;
    visitadas.add(k);
    pendientes.push(
      { fila: fila - 1, columna },
      { fila: fila + 1, columna },
      { fila, columna: columna - 1 },
      { fila, columna: columna + 1 },
    );
  }
  return [...visitadas];
}

// Celdas entre dos puntos (Bresenham): así un trazo rápido con el mouse no deja huecos.
export function celdasDeLinea(desde: Celda, hasta: Celda): Celda[] {
  const celdas: Celda[] = [];
  let { fila: y, columna: x } = desde;
  const dx = Math.abs(hasta.columna - x);
  const dy = -Math.abs(hasta.fila - y);
  const sx = x < hasta.columna ? 1 : -1;
  const sy = y < hasta.fila ? 1 : -1;
  let error = dx + dy;
  for (;;) {
    celdas.push({ fila: y, columna: x });
    if (x === hasta.columna && y === hasta.fila) break;
    const doble = 2 * error;
    if (doble >= dy) {
      error += dy;
      x += sx;
    }
    if (doble <= dx) {
      error += dx;
      y += sy;
    }
  }
  return celdas;
}

// Colores distintos del lienzo, del más usado al menos usado.
export function coloresUsados(mapa: MapaPixeles): string[] {
  const conteo = new Map<string, number>();
  for (const color of mapa.values()) conteo.set(color, (conteo.get(color) ?? 0) + 1);
  return [...conteo.entries()].sort((a, b) => b[1] - a[1]).map(([color]) => color);
}

// Dibujamos el lienzo en un canvas: cada celda pintada es un cuadrado de "tamano" píxeles.
export function dibujarPixeles(
  contexto: CanvasRenderingContext2D,
  mapa: MapaPixeles,
  tamano: number,
): void {
  for (const [texto, color] of mapa) {
    const { fila, columna } = separarClave(texto);
    contexto.fillStyle = color;
    contexto.fillRect(columna * tamano, fila * tamano, tamano, tamano);
  }
}

// Lienzo de ejemplo (un corazón de 8 x 8 en dos capas) para probar la importación sin archivos.
export function lienzoDeEjemplo(): Lienzo {
  const forma = [
    '.RR..RR.',
    'RRRRRRRR',
    'RRRRRRRR',
    'RRRRRRRR',
    '.RRRRRR.',
    '..RRRR..',
    '...RR...',
  ];
  const base: Pixel[] = [];
  forma.forEach((linea, fila) =>
    [...linea].forEach((letra, columna) => {
      if (letra === 'R') base.push({ fila: fila + 1, columna, color: '#E63946' });
    }),
  );
  // La segunda capa agrega el brillo y pisa dos celdas de la primera.
  const brillo: Pixel[] = [
    { fila: 2, columna: 1, color: '#FFFFFF' },
    { fila: 2, columna: 2, color: '#FFB3C1' },
    { fila: 3, columna: 1, color: '#FFB3C1' },
  ];
  return [
    { id_capa: 1, pixeles: base },
    { id_capa: 2, pixeles: brillo },
  ];
}

// Formato del lienzo en capas, el mismo que importamos y exportamos en JSON.
// Las capas se aplican en orden de id_capa; si dos capas pintan la misma celda, gana la última.

export interface Pixel {
  fila: number;
  columna: number;
  color: string;
}

export interface Capa {
  id_capa: number;
  pixeles: Pixel[];
}

export type Lienzo = Capa[];

// Respuestas de POST y DELETE /api/obras/{id}/pixel.
export interface ResultadoPixel {
  fila: number;
  columna: number;
  color?: string;
  // Cantidad de píxeles pintados que quedaron en la matriz.
  pixeles: number;
}

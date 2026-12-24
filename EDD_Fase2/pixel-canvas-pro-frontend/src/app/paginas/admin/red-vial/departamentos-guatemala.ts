import { normalizar } from '../admin-utilidades';

// Los 22 departamentos de Guatemala y la distancia aproximada por carretera, en km, entre sus
// cabeceras (Petén se mide desde Flores e Izabal, desde Puerto Barrios). Las calculamos con la red de
// carreteras de OpenStreetMap, publicada por Overture Maps, siguiendo la ruta más rápida.
//
// Cada fila guarda la distancia a los departamentos anteriores de la lista: la tabla es simétrica y
// así no repetimos valores.
const TABLA: readonly (readonly [nombre: string, ...distancias: number[]])[] = [
  ['Alta Verapaz'],
  ['Baja Verapaz', 99],
  ['Chimaltenango', 263, 199],
  ['Chiquimula', 214, 150, 220],
  ['El Progreso', 141, 77, 125, 98],
  ['Escuintla', 272, 208, 53, 229, 134],
  ['Guatemala', 214, 150, 50, 170, 75, 59],
  ['Huehuetenango', 177, 244, 211, 359, 287, 260, 262],
  ['Izabal', 340, 276, 346, 194, 224, 355, 296, 485],
  ['Jalapa', 206, 142, 148, 124, 68, 158, 99, 360, 289],
  ['Jutiapa', 259, 195, 151, 92, 121, 154, 119, 362, 284, 53],
  ['Petén', 264, 361, 530, 378, 409, 540, 481, 439, 287, 474, 468],
  ['Quetzaltenango', 233, 347, 147, 368, 272, 167, 198, 93, 494, 296, 299, 495],
  ['Quiché', 166, 233, 109, 329, 234, 163, 159, 102, 455, 258, 260, 428, 68],
  ['Retalhuleu', 285, 337, 182, 358, 263, 130, 187, 145, 484, 286, 283, 668, 52, 119],
  ['Sacatepéquez', 250, 186, 18, 207, 112, 36, 36, 229, 333, 136, 132, 518, 165, 127, 164],
  ['San Marcos', 281, 394, 195, 415, 320, 217, 245, 140, 541, 344, 346, 543, 50, 115, 102, 213],
  ['Santa Rosa', 275, 212, 97, 146, 137, 100, 65, 308, 338, 107, 56, 523, 245, 206, 229, 77, 292],
  ['Sololá', 214, 285, 85, 305, 210, 139, 136, 144, 431, 234, 236, 475, 80, 48, 132, 103, 128, 182],
  ['Suchitepéquez', 295, 309, 154, 330, 235, 102, 160, 155, 456, 259, 255, 640, 62, 129, 26, 137, 112, 201, 142],
  ['Totonicapán', 205, 326, 126, 346, 251, 180, 177, 89, 472, 275, 277, 466, 29, 39, 81, 144, 76, 223, 59, 91],
  ['Zacapa', 193, 129, 198, 25, 77, 208, 149, 338, 172, 142, 115, 357, 346, 307, 336, 186, 394, 169, 284, 308, 325],
];

export const DEPARTAMENTOS: readonly string[] = TABLA.map(([nombre]) => nombre);

// Comparamos como el backend: "Petén" y "peten" son el mismo departamento.
function posicion(departamento: string): number {
  const buscado = normalizar(departamento);
  return DEPARTAMENTOS.findIndex((nombre) => normalizar(nombre) === buscado);
}

export function esDepartamento(nombre: string): boolean {
  return posicion(nombre) >= 0;
}

// null si alguno no es un departamento de Guatemala o si son el mismo.
export function distanciaReal(origen: string, destino: string): number | null {
  const a = posicion(origen);
  const b = posicion(destino);
  if (a < 0 || b < 0 || a === b) return null;
  // La posición 0 de cada fila es el nombre.
  return TABLA[Math.max(a, b)][Math.min(a, b) + 1] as number;
}

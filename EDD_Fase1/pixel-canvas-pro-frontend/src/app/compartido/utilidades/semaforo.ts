import { Semaforo } from '../../core/modelos';

// Los mismos rangos que usa el backend: 0-2 amarillo, 3-5 azul, 6 o más verde (solo obras aprobadas).
const NIVELES: { semaforo: Semaforo; desde: number; texto: string }[] = [
  { semaforo: 'AMARILLO', desde: 0, texto: 'Amarillo' },
  { semaforo: 'AZUL', desde: 3, texto: 'Azul' },
  { semaforo: 'VERDE', desde: 6, texto: 'Verde' },
];

export interface ProgresoSemaforo {
  actual: Semaforo;
  // null cuando ya está en verde, el nivel más alto.
  siguiente: string | null;
  faltan: number;
  // Bloques llenos de la barra (uno por obra aprobada, hasta 6).
  bloques: boolean[];
}

export function progresoSemaforo(aprobadas: number): ProgresoSemaforo {
  let indice = 0;
  NIVELES.forEach((nivel, i) => {
    if (aprobadas >= nivel.desde) indice = i;
  });
  const siguiente = NIVELES[indice + 1] ?? null;
  return {
    actual: NIVELES[indice].semaforo,
    siguiente: siguiente?.texto ?? null,
    faltan: siguiente ? siguiente.desde - aprobadas : 0,
    bloques: Array.from({ length: 6 }, (_, i) => i < aprobadas),
  };
}

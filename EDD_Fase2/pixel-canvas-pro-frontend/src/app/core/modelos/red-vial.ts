// Red vial: el Grafo Dirigido con los departamentos y sus distancias.

// POST /api/rutas. Mandamos la distancia en km como texto para no perder decimales.
export interface DatosRuta {
  origen: string;
  destino: string;
  distancia: string;
}

export interface ResultadoRuta {
  // false si la ruta ya existía y solo cambió su distancia.
  nueva: boolean;
  origen: string;
  destino: string;
  distanciaMetros: number;
  distanciaTexto: string;
}

// Resultado de POST /api/rutas/carga-masiva.
export interface RutaRechazada {
  linea: number;
  texto: string;
  motivo: string;
}

export interface ResultadoCargaRutas {
  total: number;
  insertados: number;
  actualizados: number;
  cantidadRechazados: number;
  rechazados: RutaRechazada[];
}

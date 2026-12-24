// Clientes de la Tabla Hash, iguales al JSON que devuelve la API (SistemaPixelCanvas::clienteJson).

export interface Cliente {
  dpi: string;
  nombre: string;
  rol: 'CLIENTE';
  rolTexto: string;
  bloqueado: boolean;
}

// GET /api/clientes agrega la casilla de la tabla donde quedó cada cliente.
export interface ClienteEnTabla extends Cliente {
  casilla: number;
}

// GET /api/clientes/metricas.
export interface MetricasTablaHash {
  // N (clientes), M (casillas) y su cociente, el factor de carga.
  cantidad: number;
  capacidad: number;
  factorCarga: number;
  // Al pasar de este valor la tabla crece (rehash).
  factorCargaMaximo: number;
  colisiones: number;
  casillasOcupadas: number;
  cadenaMasLarga: number;
  bloqueados: number;
  // Cuántos clientes hay en cada casilla, también en las vacías.
  distribucion: number[];
}

// Resultado de POST /api/clientes/carga-masiva. Si el registro traía un dato con otro tipo (un DPI
// numérico, por ejemplo), el backend lo devuelve tal cual.
export interface ClienteRechazado {
  posicion: number;
  dpi: unknown;
  nombre: unknown;
  motivo: string;
}

export interface ResultadoCargaClientes {
  total: number;
  insertados: number;
  cantidadRechazados: number;
  rechazados: ClienteRechazado[];
}

export interface ResultadoBloqueo {
  cliente: Cliente;
  sesionesCerradas: number;
}

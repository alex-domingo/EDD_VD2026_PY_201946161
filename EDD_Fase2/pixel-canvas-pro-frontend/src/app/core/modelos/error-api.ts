// Todos los errores de la API llegan como { error, tipo } con 400, 401, 403, 404 o 409.
// El interceptor de errores los convierte en ErrorApi para que las pantallas solo lean .mensaje.

export type TipoErrorApi =
  | 'DATOS_INVALIDOS'
  | 'CREDENCIALES_INVALIDAS'
  | 'CUENTA_BLOQUEADA'
  | 'SIN_SESION'
  | 'SESION_INVALIDA'
  | 'SIN_PERMISO'
  | 'NO_ENCONTRADO'
  | 'CONFLICTO'
  | 'FUERA_DE_COBERTURA'
  | 'ERROR_INTERNO'
  // Errores que generamos nosotros cuando no hay respuesta del backend.
  | 'SIN_CONEXION'
  | 'DESCONOCIDO';

export interface CuerpoErrorApi {
  error: string;
  tipo: string;
}

export class ErrorApi extends Error {
  constructor(
    readonly estado: number,
    readonly tipo: TipoErrorApi | string,
    mensaje: string,
  ) {
    super(mensaje);
    this.name = 'ErrorApi';
  }

  get mensaje(): string {
    return this.message;
  }
}

// Sacamos un texto legible de cualquier error, sea ErrorApi o no.
export function mensajeDeError(error: unknown): string {
  if (error instanceof ErrorApi) return error.mensaje;
  if (error instanceof Error) return error.message;
  return 'Ocurrió un error inesperado';
}

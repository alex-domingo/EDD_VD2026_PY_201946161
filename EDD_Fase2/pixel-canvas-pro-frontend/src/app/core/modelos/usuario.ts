import { Cliente } from './cliente';

// Interfaces del usuario, iguales al JSON que devuelve la API (SistemaPixelCanvas::usuarioJson).

export type Rol = 'ADMIN' | 'ARTISTA';

// El semáforo cuenta solo obras aprobadas: 0-2 amarillo, 3-5 azul, 6+ verde. El administrador no tiene.
export type Semaforo = 'AMARILLO' | 'AZUL' | 'VERDE' | 'NO_APLICA';

export interface Usuario {
  id: number;
  nombre: string;
  correo: string;
  rol: Rol;
  rolTexto: string;
  // El administrador no tiene cartera: la API manda null y la interfaz muestra N/A.
  obrasAprobadas: number | null;
  totalObras: number | null;
  semaforo: Semaforo;
  semaforoTexto: string;
}

// Quien tiene la sesión: un usuario del BST (administrador o artista) o un cliente de la Tabla Hash.
// El campo "rol" nos dice cuál de los dos es.
export type CuentaSesion = Usuario | Cliente;

// Respuesta de /api/auth/login, /api/auth/login-cliente y /api/auth/registro.
export interface RespuestaSesion<T extends CuentaSesion = CuentaSesion> {
  token: string;
  usuario: T;
}

export interface Credenciales {
  correo: string;
  contrasena: string;
}

// POST /api/auth/login-cliente. El DPI puede llevar espacios; el backend los quita.
export interface CredencialesCliente {
  dpi: string;
  contrasena: string;
}

// Registro autónomo (POST /api/auth/registro) y manual del administrador (POST /api/usuarios).
// En el registro manual el id es opcional: sin él, el sistema asigna el mayor + 1.
export interface DatosRegistro {
  id?: number;
  nombre: string;
  correo: string;
  contrasena: string;
}

// PUT /api/cuenta: solo cambiamos los campos que enviamos.
export interface DatosCuenta {
  nombre?: string;
  correo?: string;
  contrasena?: string;
}

// Resultado de POST /api/usuarios/carga-masiva.
export interface UsuarioRechazado {
  posicion: number;
  id: number | null;
  correo: string | null;
  motivo: string;
}

export interface ResultadoCargaMasiva {
  total: number;
  insertados: number;
  cantidadRechazados: number;
  rechazados: UsuarioRechazado[];
}

// Respuesta de DELETE /api/usuarios/{id}.
export interface ResultadoEliminarUsuario {
  mensaje: string;
  id: number;
  obrasLiberadas: number;
  sesionesCerradas: number;
}

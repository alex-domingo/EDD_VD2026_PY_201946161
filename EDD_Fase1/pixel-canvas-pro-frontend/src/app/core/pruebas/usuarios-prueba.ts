import { Usuario } from '../modelos';

// Usuarios de ejemplo que comparten las pruebas unitarias, con la misma forma que manda la API.
export const ARTISTA: Usuario = {
  id: 7,
  nombre: 'Ana Pixel',
  correo: 'ana@pixel.com',
  rol: 'ARTISTA',
  rolTexto: 'Artista',
  obrasAprobadas: 0,
  totalObras: 0,
  semaforo: 'AMARILLO',
  semaforoTexto: 'Amarillo',
};

export const ADMIN: Usuario = {
  id: 0,
  nombre: 'Administrador',
  correo: 'pixeladmin@pixelart.org',
  rol: 'ADMIN',
  rolTexto: 'Administrador',
  obrasAprobadas: null,
  totalObras: null,
  semaforo: 'NO_APLICA',
  semaforoTexto: 'N/A',
};

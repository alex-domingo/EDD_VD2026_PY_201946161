import { Cliente, ResumenObra, Usuario } from '../modelos';

// Cuentas y obras de ejemplo que comparten las pruebas unitarias, con la misma forma que manda la API.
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

export const CLIENTE: Cliente = {
  dpi: '1234567890101',
  nombre: 'Alejandra Ruiz',
  rol: 'CLIENTE',
  rolTexto: 'Cliente',
  bloqueado: false,
};

export const OBRA_ACEPTADA: ResumenObra = {
  id: 4,
  codigo: 'ART-004',
  nombre: 'Corazón',
  estado: 'ACEPTADO',
  estadoTexto: 'Aceptado',
  idArtista: 7,
  nombreArtista: 'Ana Pixel',
  pixeles: 2,
  alto: 8,
  ancho: 8,
  situacion: 'SIN_PUBLICAR',
  situacionTexto: 'Sin publicar',
  precioCentavos: null,
  precioTexto: null,
  departamentoOrigen: null,
};

export const OBRA_EN_VENTA: ResumenObra = {
  ...OBRA_ACEPTADA,
  situacion: 'EN_VENTA',
  situacionTexto: 'En venta',
  precioCentavos: 12550,
  precioTexto: 'Q125.50',
  departamentoOrigen: 'Guatemala',
};

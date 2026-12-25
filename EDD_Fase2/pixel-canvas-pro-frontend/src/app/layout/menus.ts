// Opciones del menú lateral para cada rol. Las rutas son relativas al panel de ese rol.

export interface OpcionMenu {
  ruta: string;
  texto: string;
  // Un carácter que sirve de icono sin depender de librerías externas.
  icono: string;
  // Color de la pestaña cuando está activa (uno de la paleta retro de styles.css).
  color: 'morado' | 'rojo' | 'azul' | 'verde' | 'rosa' | 'amarillo';
}

export const MENU_ARTISTA: OpcionMenu[] = [
  { ruta: '/artista/galeria', texto: 'Mi galería', icono: '▦', color: 'morado' },
  { ruta: '/artista/nueva-obra', texto: 'Nueva obra', icono: '+', color: 'verde' },
  { ruta: '/artista/marketplace', texto: 'Marketplace', icono: '◆', color: 'amarillo' },
  { ruta: '/artista/cuenta', texto: 'Mi cuenta', icono: '◉', color: 'azul' },
];

export const MENU_CLIENTE: OpcionMenu[] = [
  { ruta: '/cliente/catalogo', texto: 'Catálogo', icono: '◆', color: 'amarillo' },
  { ruta: '/cliente/compras', texto: 'Mis compras', icono: '▣', color: 'verde' },
];

// Los módulos del administrador en las dos fases, más un resumen general.
export const MENU_ADMIN: OpcionMenu[] = [
  { ruta: '/admin/resumen', texto: 'Resumen', icono: '◈', color: 'morado' },
  { ruta: '/admin/obras', texto: 'Obras', icono: '▦', color: 'rojo' },
  { ruta: '/admin/marketplace', texto: 'Marketplace', icono: '◆', color: 'amarillo' },
  { ruta: '/admin/usuarios', texto: 'Usuarios', icono: '◉', color: 'azul' },
  { ruta: '/admin/clientes', texto: 'Clientes', icono: '#', color: 'morado' },
  { ruta: '/admin/red-vial', texto: 'Red vial', icono: '⇄', color: 'rojo' },
  { ruta: '/admin/reportes', texto: 'Reportes', icono: '◇', color: 'verde' },
  { ruta: '/admin/recorridos', texto: 'Recorridos', icono: '↻', color: 'rosa' },
];

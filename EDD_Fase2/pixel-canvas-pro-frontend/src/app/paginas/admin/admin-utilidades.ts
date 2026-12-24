import { ClienteEnTabla, EstadoObra, ResumenObra, Usuario } from '../../core/modelos';

// Funciones puras que comparten las pantallas del administrador. Las separamos de los componentes
// para probarlas sin levantar Angular.

export type FiltroObras = EstadoObra | 'TODAS';

export type ConteoEstados = Record<FiltroObras, number>;

// Cuántas obras hay en cada estado, más el total.
export function contarPorEstado(obras: readonly ResumenObra[]): ConteoEstados {
  const conteo: ConteoEstados = { TODAS: 0, BORRADOR: 0, EN_REVISION: 0, ACEPTADO: 0, RECHAZADO: 0 };
  for (const obra of obras) {
    conteo.TODAS++;
    conteo[obra.estado]++;
  }
  return conteo;
}

// Filtramos por estado y por texto (nombre, código ART-001 o nombre del artista). Las obras en
// revisión salen primero en orden de llegada (id menor = enviada antes); las demás, por id.
export function filtrarObras(obras: readonly ResumenObra[], filtro: FiltroObras, texto: string): ResumenObra[] {
  const buscado = normalizar(texto);
  return obras
    .filter((obra) => filtro === 'TODAS' || obra.estado === filtro)
    .filter(
      (obra) =>
        buscado === '' ||
        normalizar(obra.nombre).includes(buscado) ||
        normalizar(obra.codigo).includes(buscado) ||
        normalizar(obra.nombreArtista).includes(buscado) ||
        String(obra.idArtista) === buscado,
    )
    .sort((a, b) => prioridad(a) - prioridad(b) || a.id - b.id);
}

function prioridad(obra: ResumenObra): number {
  return obra.estado === 'EN_REVISION' ? 0 : 1;
}

// Filtro local de la tabla de usuarios: por id exacto, o por parte del nombre o del correo.
export function filtrarUsuarios(usuarios: readonly Usuario[], texto: string): Usuario[] {
  const buscado = normalizar(texto);
  if (buscado === '') return [...usuarios];
  return usuarios.filter(
    (usuario) =>
      String(usuario.id) === buscado ||
      normalizar(usuario.nombre).includes(buscado) ||
      normalizar(usuario.correo).includes(buscado),
  );
}

// Filtro local de la tabla de clientes: por parte del nombre o del DPI, que puede venir con espacios
// o guiones (1234 56789 0101).
export function filtrarClientes(clientes: readonly ClienteEnTabla[], texto: string): ClienteEnTabla[] {
  const buscado = normalizar(texto);
  if (buscado === '') return [...clientes];
  const digitos = buscado.replace(/[\s-]/g, '');
  return clientes.filter(
    (cliente) =>
      normalizar(cliente.nombre).includes(buscado) || (/^\d+$/.test(digitos) && cliente.dpi.includes(digitos)),
  );
}

// Qué búsqueda mandamos al BST: un número es un id (O(altura)); un texto con @ es un correo.
export type BusquedaUsuario = { por: 'id'; id: number } | { por: 'correo'; correo: string } | null;

export function interpretarBusqueda(texto: string): BusquedaUsuario {
  const limpio = texto.trim();
  if (/^\d+$/.test(limpio)) return { por: 'id', id: Number(limpio) };
  if (limpio.includes('@')) return { por: 'correo', correo: limpio };
  return null;
}

// Antes de mandar la carga masiva revisamos lo mínimo en el navegador: que sea JSON y un arreglo.
// La validación de cada registro (id repetido, correo inválido...) la hace el backend y la explica.
export type LecturaCargaMasiva = { valido: true; registros: number; contenido: string } | { valido: false; error: string };

// "esperado" describe el contenido del arreglo para el mensaje de error.
export function leerCargaMasiva(
  texto: string,
  esperado = 'usuarios: [ { id, nombre, correo, contrasena } ]',
): LecturaCargaMasiva {
  const contenido = texto.replace(/^﻿/, '').trim();
  if (contenido === '') return { valido: false, error: 'El archivo está vacío.' };
  let datos: unknown;
  try {
    datos = JSON.parse(contenido);
  } catch {
    return { valido: false, error: 'El archivo no es un JSON válido.' };
  }
  if (!Array.isArray(datos)) {
    return { valido: false, error: `El archivo debe contener un arreglo de ${esperado}.` };
  }
  if (datos.length === 0) return { valido: false, error: 'El arreglo no trae ningún registro.' };
  return { valido: true, registros: datos.length, contenido };
}

// Ejemplo del formato del enunciado para el botón "Usar ejemplo" (14 válidos y dos rechazos a propósito).
export const EJEMPLO_CARGA_MASIVA = JSON.stringify(
  [
    { id: 180, nombre: 'Jens Pablo', correo: 'jens@example.com', contrasena: '12345' },
    { id: 90, nombre: 'Lucía Morales', correo: 'lucia@example.com', contrasena: 'lucia123' },
    { id: 250, nombre: 'Diego Ramírez', correo: 'diego@example.com', contrasena: 'diego123' },
    { id: 40, nombre: 'Sofía Castillo', correo: 'sofia@example.com', contrasena: 'sofia123' },
    { id: 120, nombre: 'Mateo López', correo: 'mateo@example.com', contrasena: 'mateo123' },
    { id: 210, nombre: 'Valentina Cruz', correo: 'valentina@example.com', contrasena: 'valentina123' },
    { id: 20, nombre: 'Camila Pérez', correo: 'camila@example.com', contrasena: 'camila123' },
    { id: 60, nombre: 'Joaquín Méndez', correo: 'joaquin@example.com', contrasena: 'joaquin123' },
    { id: 100, nombre: 'Isabella Rojas', correo: 'isabella@example.com', contrasena: 'isabella123' },
    { id: 150, nombre: 'Sebastián Ortiz', correo: 'sebastian@example.com', contrasena: 'sebastian123' },
    { id: 230, nombre: 'Mariana Flores', correo: 'mariana@example.com', contrasena: 'mariana123' },
    { id: 270, nombre: 'Tomás Aguilar', correo: 'tomas@example.com', contrasena: 'tomas123' },
    { id: 320, nombre: 'Andrés Herrera', correo: 'andres@example.com', contrasena: 'andres123' },
    { id: 350, nombre: 'Renata Vásquez', correo: 'renata@example.com', contrasena: 'renata123' },
    { id: 90, nombre: 'Id repetido (se rechaza)', correo: 'repetido@example.com', contrasena: 'x' },
    { id: 300, nombre: 'Correo inválido (se rechaza)', correo: 'sin-arroba.com', contrasena: 'x' },
  ],
  null,
  2,
);

// Clientes con el formato del enunciado para "Usar ejemplo": 9 válidos, con colisiones en la tabla
// inicial de 11 casillas, y dos rechazos a propósito.
export const EJEMPLO_CLIENTES = JSON.stringify(
  [
    { dpi: '1234567890101', nombre: 'Jens Pablo', password: 'sisaleedd2026' },
    { dpi: '2345678901202', nombre: 'Alejandra Ruiz', password: 'alejandra123' },
    { dpi: '3456789010003', nombre: 'Carlos Méndez', password: 'carlos123' },
    { dpi: '1987654320904', nombre: 'Gabriela Soto', password: 'gabriela123' },
    { dpi: '2876543210505', nombre: 'Rodrigo Paz', password: 'rodrigo123' },
    { dpi: '3765432100606', nombre: 'Mónica Estrada', password: 'monica123' },
    { dpi: '1654321980707', nombre: 'Esteban Coj', password: 'esteban123' },
    { dpi: '2543219870808', nombre: 'Daniela Xicará', password: 'daniela123' },
    { dpi: '3432198761009', nombre: 'Fernando Lima', password: 'fernando123' },
    { dpi: '1234567890101', nombre: 'DPI repetido (se rechaza)', password: 'x' },
    { dpi: '12345', nombre: 'DPI corto (se rechaza)', password: 'x' },
  ],
  null,
  2,
);

// Antes de mandar el .txt solo contamos sus líneas con texto; cada una la valida el backend.
// Guardamos los bytes originales porque el backend reconoce si el archivo está en UTF-8 o en ANSI.
export type LecturaRutas = { valido: true; lineas: number; contenido: ArrayBuffer } | { valido: false; error: string };

export function leerArchivoRutas(contenido: ArrayBuffer): LecturaRutas {
  const lineas = new TextDecoder()
    .decode(contenido)
    .split('\n')
    .filter((linea) => linea.trim() !== '').length;
  return lineas === 0 ? { valido: false, error: 'El archivo está vacío.' } : { valido: true, lineas, contenido };
}

// Rutas con el formato del enunciado y distancias reales: 9 válidas y una distancia negativa que se rechaza a propósito.
// De Izabal solo sale una ruta, así que queda como destino sin cobertura.
export const EJEMPLO_RUTAS = `Guatemala, Petén, 481
Petén, Sololá, 475
Guatemala, Sacatepéquez, 36
Sacatepéquez, Chimaltenango, 18
Chimaltenango, Sololá, 85
Guatemala, Escuintla, 59
Escuintla, Sacatepéquez, 36
Sololá, Quetzaltenango, 80
Izabal, Guatemala, 296
Petén, Izabal, -287
`;

// Texto del factor de equilibrio con signo, como en los apuntes: +1, 0, -1.
export function textoFactor(factor: number): string {
  return factor > 0 ? `+${factor}` : String(factor);
}

// Para comparar textos sin distinguir mayúsculas, tildes ni espacios en los extremos.
export function normalizar(texto: string): string {
  return texto
    .trim()
    .toLowerCase()
    .normalize('NFD')
    .replace(/[̀-ͯ]/g, '');
}

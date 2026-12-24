import { EstadoObra, ResumenObra, Usuario } from '../../core/modelos';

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

export function leerCargaMasiva(texto: string): LecturaCargaMasiva {
  const contenido = texto.replace(/^﻿/, '').trim();
  if (contenido === '') return { valido: false, error: 'El archivo está vacío.' };
  let datos: unknown;
  try {
    datos = JSON.parse(contenido);
  } catch {
    return { valido: false, error: 'El archivo no es un JSON válido.' };
  }
  if (!Array.isArray(datos)) {
    return { valido: false, error: 'El archivo debe contener un arreglo de usuarios: [ { id, nombre, correo, contrasena } ].' };
  }
  if (datos.length === 0) return { valido: false, error: 'El arreglo no trae ningún usuario.' };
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

// Texto del factor de equilibrio con signo, como en los apuntes: +1, 0, -1.
export function textoFactor(factor: number): string {
  return factor > 0 ? `+${factor}` : String(factor);
}

function normalizar(texto: string): string {
  return texto
    .trim()
    .toLowerCase()
    .normalize('NFD')
    .replace(/[̀-ͯ]/g, '');
}

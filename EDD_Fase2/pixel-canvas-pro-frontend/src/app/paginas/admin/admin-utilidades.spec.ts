import { ClienteEnTabla, ResumenObra } from '../../core/modelos';
import { ADMIN, ARTISTA } from '../../core/pruebas/usuarios-prueba';
import {
  EJEMPLO_CARGA_MASIVA,
  EJEMPLO_CLIENTES,
  EJEMPLO_RUTAS,
  contarPorEstado,
  filtrarClientes,
  filtrarObras,
  filtrarUsuarios,
  interpretarBusqueda,
  leerArchivoRutas,
  leerCargaMasiva,
  textoFactor,
} from './admin-utilidades';

function obra(id: number, estado: ResumenObra['estado'], nombre = `Obra ${id}`): ResumenObra {
  return {
    id,
    codigo: `ART-${String(id).padStart(3, '0')}`,
    nombre,
    estado,
    estadoTexto: estado,
    idArtista: 7,
    nombreArtista: 'Ana Pixel',
    pixeles: 4,
    alto: 8,
    ancho: 8,
    situacion: 'SIN_PUBLICAR',
    situacionTexto: 'Sin publicar',
    precioCentavos: null,
    precioTexto: null,
    departamentoOrigen: null,
  };
}

describe('utilidades del administrador', () => {
  const obras = [obra(3, 'ACEPTADO'), obra(5, 'EN_REVISION', 'Corazón'), obra(1, 'BORRADOR'), obra(2, 'EN_REVISION')];

  it('cuenta las obras por estado', () => {
    expect(contarPorEstado(obras)).toEqual({ TODAS: 4, BORRADOR: 1, EN_REVISION: 2, ACEPTADO: 1, RECHAZADO: 0 });
  });

  it('pone primero las obras en revisión, en orden de llegada', () => {
    expect(filtrarObras(obras, 'TODAS', '').map((o) => o.id)).toEqual([2, 5, 1, 3]);
    expect(filtrarObras(obras, 'EN_REVISION', '').map((o) => o.id)).toEqual([2, 5]);
  });

  it('busca obras por nombre sin tildes, por código y por artista', () => {
    expect(filtrarObras(obras, 'TODAS', 'corazon').map((o) => o.id)).toEqual([5]);
    expect(filtrarObras(obras, 'TODAS', 'art-003').map((o) => o.id)).toEqual([3]);
    expect(filtrarObras(obras, 'TODAS', 'ana').length).toBe(4);
    expect(filtrarObras(obras, 'TODAS', '7').length).toBe(4);
  });

  it('filtra usuarios por id exacto, nombre o correo', () => {
    const usuarios = [ADMIN, ARTISTA];
    expect(filtrarUsuarios(usuarios, '7')).toEqual([ARTISTA]);
    expect(filtrarUsuarios(usuarios, 'pixeladmin')).toEqual([ADMIN]);
    expect(filtrarUsuarios(usuarios, '  ')).toEqual(usuarios);
  });

  it('decide si la búsqueda en el BST va por id o por correo', () => {
    expect(interpretarBusqueda(' 180 ')).toEqual({ por: 'id', id: 180 });
    expect(interpretarBusqueda('ana@pixel.com')).toEqual({ por: 'correo', correo: 'ana@pixel.com' });
    expect(interpretarBusqueda('Ana')).toBeNull();
  });

  it('revisa el archivo de carga masiva antes de mandarlo', () => {
    expect(leerCargaMasiva('')).toEqual({ valido: false, error: 'El archivo está vacío.' });
    expect(leerCargaMasiva('{ no es json').valido).toBe(false);
    expect(leerCargaMasiva('{"id": 1}').valido).toBe(false);
    expect(leerCargaMasiva('[]').valido).toBe(false);
    const lectura = leerCargaMasiva('﻿' + EJEMPLO_CARGA_MASIVA);
    expect(lectura.valido && lectura.registros).toBe(16);
  });

  it('explica el formato que espera cada carga masiva', () => {
    const lectura = leerCargaMasiva('{"dpi": "1"}', 'clientes: [ { dpi, nombre, password } ]');
    expect(!lectura.valido && lectura.error).toContain('arreglo de clientes');
    expect(leerCargaMasiva(EJEMPLO_CLIENTES).valido).toBe(true);
  });

  it('filtra clientes por nombre sin tildes o por DPI con espacios y guiones', () => {
    const cliente = (dpi: string, nombre: string): ClienteEnTabla => ({
      dpi, nombre, rol: 'CLIENTE', rolTexto: 'Cliente', bloqueado: false, casilla: 0,
    });
    const clientes = [cliente('1234567890101', 'Jens Pablo'), cliente('2876543210505', 'Mónica Estrada')];
    expect(filtrarClientes(clientes, '').length).toBe(2);
    expect(filtrarClientes(clientes, 'monica')).toEqual([clientes[1]]);
    expect(filtrarClientes(clientes, '1234 56789-0101')).toEqual([clientes[0]]);
    // Un espacio o un guion sueltos no deben coincidir con todos los DPI.
    expect(filtrarClientes(clientes, '-')).toEqual([]);
  });

  it('cuenta las líneas del archivo de rutas y conserva sus bytes', () => {
    // "Petén" en ANSI: la é es un solo byte (0xE9), que no es UTF-8 válido.
    const ansi = Uint8Array.from([...'Guatemala, Pet\u00e9n, 200\r\n\r\n'].map((c) => c.charCodeAt(0))).buffer;
    expect(leerArchivoRutas(ansi)).toEqual({ valido: true, lineas: 1, contenido: ansi });
    expect(leerArchivoRutas(new TextEncoder().encode(' \r\n').buffer).valido).toBe(false);
    const ejemplo = leerArchivoRutas(new TextEncoder().encode(EJEMPLO_RUTAS).buffer);
    expect(ejemplo.valido && ejemplo.lineas).toBe(10);
  });

  it('muestra el factor de equilibrio con signo', () => {
    expect(textoFactor(1)).toBe('+1');
    expect(textoFactor(0)).toBe('0');
    expect(textoFactor(-1)).toBe('-1');
  });
});

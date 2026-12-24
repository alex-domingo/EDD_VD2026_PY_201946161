import { ResumenObra } from '../../core/modelos';
import { ADMIN, ARTISTA } from '../../core/pruebas/usuarios-prueba';
import {
  EJEMPLO_CARGA_MASIVA,
  contarPorEstado,
  filtrarObras,
  filtrarUsuarios,
  interpretarBusqueda,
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

  it('muestra el factor de equilibrio con signo', () => {
    expect(textoFactor(1)).toBe('+1');
    expect(textoFactor(0)).toBe('0');
    expect(textoFactor(-1)).toBe('-1');
  });
});

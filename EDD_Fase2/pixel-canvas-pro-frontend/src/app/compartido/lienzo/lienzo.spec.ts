import {
  aplanarLienzo,
  celdasDeLinea,
  celdasDeRelleno,
  clave,
  leerLienzoJson,
  lienzoDeEjemplo,
  mapaALienzo,
  normalizarColor,
  PESO_MAXIMO_ARCHIVO_MB,
  TAMANO_MAXIMO,
} from './lienzo';

describe('utilidades del lienzo', () => {
  it('normaliza colores #RGB y #RRGGBB y rechaza los demás', () => {
    expect(normalizarColor('#ff0000')).toBe('#FF0000');
    expect(normalizarColor('#0f8')).toBe('#00FF88');
    expect(normalizarColor('rojo')).toBeNull();
    expect(normalizarColor('#12345')).toBeNull();
  });

  it('aplica las capas por id_capa y la última gana', () => {
    const mapa = aplanarLienzo([
      { id_capa: 2, pixeles: [{ fila: 0, columna: 0, color: '#00FF00' }] },
      { id_capa: 1, pixeles: [{ fila: 0, columna: 0, color: '#FF0000' }, { fila: 1, columna: 3, color: '#00f' }] },
    ]);
    expect(mapa.get(clave(0, 0))).toBe('#00FF00');
    expect(mapa.get(clave(1, 3))).toBe('#0000FF');
    expect(mapa.size).toBe(2);
  });

  it('exporta el mapa en una sola capa ordenada por filas', () => {
    const mapa = new Map([
      [clave(2, 1), '#000000'],
      [clave(0, 5), '#FFFFFF'],
      [clave(0, 1), '#FF0000'],
    ]);
    expect(mapaALienzo(mapa)).toEqual([
      {
        id_capa: 1,
        pixeles: [
          { fila: 0, columna: 1, color: '#FF0000' },
          { fila: 0, columna: 5, color: '#FFFFFF' },
          { fila: 2, columna: 1, color: '#000000' },
        ],
      },
    ]);
  });

  it('lee el JSON del enunciado y calcula su tamaño', () => {
    const lectura = leerLienzoJson('[{"id_capa":1,"pixeles":[{"fila":0,"columna":2,"color":"#FF0000"}]}]');
    expect(lectura.capas).toBe(1);
    expect(lectura.pixelesArchivo).toBe(1);
    expect(lectura.alto).toBe(1);
    expect(lectura.ancho).toBe(3);
  });

  it('cuenta los píxeles repetidos entre capas una sola vez', () => {
    const lectura = leerLienzoJson(JSON.stringify(lienzoDeEjemplo()));
    expect(lectura.capas).toBe(2);
    expect(lectura.pixelesArchivo).toBe(43);
    expect(lectura.mapa.size).toBe(40);
  });

  it('explica dónde está el error del JSON', () => {
    expect(() => leerLienzoJson('{')).toThrow(/no es un JSON válido/);
    expect(() => leerLienzoJson('{"id_capa":1}')).toThrow(/arreglo de capas/);
    expect(() => leerLienzoJson('[{"pixeles":[]}]')).toThrow(/posición 0.*id_capa/);
    expect(() => leerLienzoJson('[{"id_capa":3,"pixeles":[{"fila":-1,"columna":0,"color":"#000"}]}]')).toThrow(
      /Capa 3, píxel en la posición 0: el campo "fila" no puede ser negativo/,
    );
    expect(() => leerLienzoJson('[{"id_capa":1,"pixeles":[{"fila":0,"columna":0,"color":"azul"}]}]')).toThrow(
      /#RRGGBB/,
    );
    expect(() => leerLienzoJson('[{"id_capa":1,"pixeles":[{"fila":1100,"columna":0,"color":"#000"}]}]')).toThrow(
      /máximo es 1024/,
    );
  });

  it('acepta lienzos pesados (~30 MB, 700 x 700) dentro de los límites', () => {
    expect(PESO_MAXIMO_ARCHIVO_MB).toBe(64);
    expect(TAMANO_MAXIMO).toBe(1024);
    const lado = 700;
    const pixeles = [];
    for (let fila = 0; fila < lado; fila++) {
      for (let columna = 0; columna < lado; columna++) {
        pixeles.push({ fila, columna, color: (fila + columna) % 2 === 0 ? '#1F77B4' : '#FF7F0E' });
      }
    }
    const texto = JSON.stringify([{ id_capa: 1, pixeles }], null, 4);
    expect(texto.length).toBeGreaterThan(30_000_000);
    const lectura = leerLienzoJson(texto);
    expect(lectura.mapa.size).toBe(lado * lado);
    expect([lectura.alto, lectura.ancho]).toEqual([lado, lado]);
  });

  it('rellena solo la región conectada del mismo color', () => {
    // Una pared vertical en la columna 1 separa la columna 0 del resto.
    const mapa = new Map([
      [clave(0, 1), '#000000'],
      [clave(1, 1), '#000000'],
      [clave(2, 1), '#000000'],
    ]);
    const izquierda = celdasDeRelleno(mapa, { fila: 0, columna: 0 }, 3, 3);
    expect(izquierda.sort()).toEqual([clave(0, 0), clave(1, 0), clave(2, 0)].sort());
    expect(celdasDeRelleno(mapa, { fila: 1, columna: 1 }, 3, 3)).toHaveLength(3);
  });

  it('une dos puntos con una línea sin huecos', () => {
    expect(celdasDeLinea({ fila: 0, columna: 0 }, { fila: 0, columna: 3 })).toHaveLength(4);
    const diagonal = celdasDeLinea({ fila: 0, columna: 0 }, { fila: 3, columna: 3 });
    expect(diagonal.at(-1)).toEqual({ fila: 3, columna: 3 });
    expect(diagonal).toHaveLength(4);
  });
});

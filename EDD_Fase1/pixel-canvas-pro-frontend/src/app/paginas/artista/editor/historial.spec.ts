import { MapaPixeles, clave } from '../../../compartido/lienzo/lienzo';
import { HistorialLienzo } from './historial';

describe('HistorialLienzo', () => {
  let mapa: MapaPixeles;
  let historial: HistorialLienzo;

  beforeEach(() => {
    mapa = new Map([[clave(0, 0), '#FF0000']]);
    historial = new HistorialLienzo(mapa);
  });

  it('deshace y rehace un trazo completo como un solo paso', () => {
    historial.abrirPaso();
    historial.cambiar(clave(0, 1), '#000000');
    historial.cambiar(clave(0, 2), '#000000');
    historial.cambiar(clave(0, 0), undefined);
    historial.cerrarPaso();
    expect(mapa.size).toBe(2);

    expect(historial.deshacer()).toBe(true);
    expect([...mapa.entries()]).toEqual([[clave(0, 0), '#FF0000']]);
    expect(historial.puedeRehacer).toBe(true);

    expect(historial.rehacer()).toBe(true);
    expect(mapa.has(clave(0, 0))).toBe(false);
    expect(mapa.get(clave(0, 2))).toBe('#000000');
  });

  it('conserva el color original si una celda cambia varias veces en el mismo paso', () => {
    historial.abrirPaso();
    historial.cambiar(clave(0, 0), '#00FF00');
    historial.cambiar(clave(0, 0), '#0000FF');
    historial.cerrarPaso();
    historial.deshacer();
    expect(mapa.get(clave(0, 0))).toBe('#FF0000');
  });

  it('no registra cambios que no cambian nada y una acción nueva borra el rehacer', () => {
    expect(historial.cambiar(clave(0, 0), '#FF0000')).toBe(false);
    expect(historial.puedeDeshacer).toBe(false);

    historial.cambiar(clave(1, 1), '#FFFFFF');
    historial.deshacer();
    expect(historial.puedeRehacer).toBe(true);
    historial.cambiar(clave(2, 2), '#FFFFFF');
    expect(historial.puedeRehacer).toBe(false);
  });
});

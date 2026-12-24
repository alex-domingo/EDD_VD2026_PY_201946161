import { DEPARTAMENTOS, distanciaReal, esDepartamento } from './departamentos-guatemala';

describe('departamentos de Guatemala', () => {
  it('tiene los 22 departamentos y una distancia positiva entre cada par', () => {
    expect(new Set(DEPARTAMENTOS).size).toBe(22);
    for (const origen of DEPARTAMENTOS) {
      for (const destino of DEPARTAMENTOS) {
        if (origen === destino) continue;
        expect(distanciaReal(origen, destino)).toBeGreaterThan(0);
        expect(distanciaReal(origen, destino)).toBe(distanciaReal(destino, origen));
      }
    }
  });

  it('compara los nombres como el backend y no inventa distancias', () => {
    expect(distanciaReal(' GUATEMALA ', 'peten')).toBe(481);
    expect(esDepartamento('456')).toBe(false);
    expect(distanciaReal('Guatemala', '456')).toBeNull();
    expect(distanciaReal('Petén', 'Petén')).toBeNull();
  });
});

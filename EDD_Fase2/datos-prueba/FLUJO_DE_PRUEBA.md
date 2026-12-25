# Flujo de prueba de punta a punta (Fases 1 y 2)

Recorremos un día de uso real para comprobar que todo funciona junto: backend, estructuras, Graphviz y frontend. Los pasos 1 a 9 son de la Fase 1 y los pasos 10 a 15 son de la Fase 2. Se pueden hacer solo los de la Fase 2 con el backend recién iniciado; donde cambia un número lo decimos.

## Antes de empezar

1. En CLion ejecutamos `pixel_canvas_pro_backend` con el argumento `--datos-prueba` (ver README de esta carpeta).
2. En la carpeta del frontend ejecutamos `ng serve` y abrimos http://localhost:4200.
3. Si reiniciamos el backend, todo vuelve al estado inicial del escenario.

## 1. El administrador abre el día

Entramos con `pixeladmin@pixelart.org` / `VD2026`.

- [ ] Gestión de usuarios muestra 13 usuarios en inorden: Valeria (id 50) en **verde** con 6/6, Marco (25) en **azul** con 3/4 y Lucía (75) en **amarillo** con 0/3.
- [ ] Salimos con **Salir**.

## 2. Llega una artista nueva

En la pestaña **Registrarme** creamos a `Sofía Prueba`, `sofia@pixelcanvas.com`, contraseña `sofia123`.

- [ ] Entramos directo a Mi galería, vacía y con semáforo **amarillo**.

## 3. Sofía importa un lienzo, lo retoca y lo envía

1. Nueva obra → nombre `Hongo de Sofía` → **Importar JSON** → elegimos `datos-prueba/lienzo_hongo.json`.
   - [ ] La vista previa muestra el hongo con sus tres capas juntas.
2. **Crear y abrir el editor**.
   - [ ] El editor dice 92 píxeles.
3. Pintamos 3 celdas vacías de la esquina inferior izquierda y pulsamos **Guardar**.
   - [ ] El contador sube a 95.
4. **Exportar JSON**.
   - [ ] Se descarga `ART-014.json`.
5. **Enviar a revisión** y confirmamos.
   - [ ] La obra queda En Revisión y en solo lectura.

## 4. Sofía empieza un boceto y se arrepiente

1. Nueva obra → `Boceto descartado` → En blanco → pintamos un píxel → Guardar.
2. Botón **✕** (eliminar borrador) y confirmamos.
   - [ ] Volvemos a la galería y solo queda `Hongo de Sofía`.

## 5. El administrador evalúa

Entramos como administrador → **Obras**.

- [ ] En Revisión muestra 2 obras: ART-012 `Hongo saltarín` (Lucía) y ART-014 `Hongo de Sofía`.
- [ ] **Revisar** en la de Sofía abre el lienzo y su Matriz Dispersa en Graphviz. La **aceptamos**.
- [ ] **Rechazamos** ART-012.
- [ ] Evaluaciones recientes muestra el nodo que entró al AVL con su orden, altura y FE.

## 6. Reportes y recorridos

- [ ] **Reportes**: Inventario de Arte, Árbol de Artistas, Bitácora de Arte y Lienzo de una obra muestran su SVG. La bitácora ya tiene 13 obras (10 aceptadas y 3 rechazadas).
- [ ] **Recorridos** → Bitácora de Arte → Inorden: la secuencia va de ART-001 a ART-014 en orden.

## 7. Baja de un artista

- [ ] **Usuarios** → botón ✕ de `Hugo Castro` → confirmamos. Hugo sale de la tabla y Sofía (id 96) aparece en ella.

## 8. Sofía vuelve

Entramos como Sofía.

- [ ] La galería dice 1 aprobada y la tarjeta está en Aceptada. Le faltan 2 para el azul.
- [ ] Al abrir ART-014 no hay botón Guardar: es de solo lectura.

## 9. Marco actualiza su cuenta

Entramos con `marco@pixelcanvas.com` / `marco123` → **Mi cuenta**.

- [ ] Cambiamos el nombre a `Marco A. Díaz` y guardamos. El encabezado muestra el nombre nuevo.

## 10. El administrador revisa la tienda

Entramos con `pixeladmin@pixelart.org` / `VD2026`.

- [ ] **Clientes**: 9 clientes, 11 casillas, factor de carga 0.82 y 4 colisiones.
- [ ] **Red vial**: 22 departamentos. Izabal solo tiene flechas de salida.
- [ ] En la carga masiva elegimos `datos-prueba/rutas.txt`: 64 leídas, 63 actualizadas y 1 rechazada por distancia negativa.
- [ ] **Marketplace**: 7 obras en venta, de Q45.00 a Q210.00, y el Árbol B con 3 nodos y 1 división.

## 11. Valeria publica una obra

Entramos con `valeria@pixelcanvas.com` / `valeria123`.

1. En la tarjeta de ART-006 `Cohete nocturno` pulsamos **Publicar**, escribimos `180` y elegimos `Guatemala`.
   - [ ] La tarjeta dice En venta y ya no tiene el botón Publicar.
2. Abrimos **Marketplace**.
   - [ ] Hay 8 obras en venta. El reporte del Árbol B (como administrador) dice 2 divisiones.

## 12. Jens compra

En **Soy cliente** entramos con el DPI `1234567890101` y la contraseña `sisaleedd2026`.

1. Filtramos de `150.50` a `180`.
   - [ ] Quedan 3 obras: ART-003 y ART-004, las dos a Q150.50, y ART-006 a Q180.00.
2. En ART-006 pulsamos **Ver y comprar** y elegimos `Izabal`.
   - [ ] Sale Fuera de cobertura y no se puede comprar.
3. Cambiamos el destino a `San Marcos`.
   - [ ] La ruta mide 269 km y pasa por Sacatepéquez, Chimaltenango, Sololá y Quetzaltenango.
4. **Comprar** y confirmamos.
   - [ ] Se abre Mis compras con la ruta resaltada en el grafo.
   - [ ] En el Catálogo ya no está ART-006.

## 13. El administrador retira una obra

Entramos como administrador.

- [ ] **Marketplace**: hay 7 obras y el Árbol B dice 1 fusión.
- [ ] **Retirar** en ART-002 y confirmamos. Quedan 6 obras y el Árbol B dice 1 préstamo.
- [ ] **Reportes** → Bitácora de Arte: ART-006 tiene su venta a Jens Pablo y ART-002 su retiro.
- [ ] **Recorridos** → Bitácora de Arte: siguen las 13 obras (11 si no hicimos los pasos de la Fase 1).

## 14. El administrador bloquea a Jens

- [ ] **Clientes** → **Bloquear** en Jens Pablo. Su nodo se pone rojo en la Tabla Hash.
- [ ] Salimos y tratamos de entrar como Jens: el aviso dice que la cuenta está bloqueada.
- [ ] De nuevo como administrador, lo desbloqueamos. Jens entra y conserva su compra.

## 15. La Tabla Hash crece

- [ ] En **Clientes** cargamos `datos-prueba/clientes_rehash.json`: 3 insertados. La tabla pasa a 12 clientes en 23 casillas, factor de carga 0.52 y 2 colisiones.

## Si algo falla

- Revisamos la consola del backend en CLion y la consola del navegador (F12).
- Volvemos a correr `pruebas_backend`: debe terminar con 1043 correctas y 0 fallidas.

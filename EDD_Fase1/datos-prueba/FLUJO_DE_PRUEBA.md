# Flujo de prueba de punta a punta (Fase 11)

Recorremos un día de uso real para comprobar que todo funciona junto: backend, estructuras, Graphviz y frontend. Toma unos 10 minutos. Lo corrimos completo el 9 de diciembre: 20 de 20 pasos correctos y ningún error en la consola del navegador.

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

## Si algo falla

- Revisamos la consola del backend en CLion y la consola del navegador (F12).
- Volvemos a correr `pruebas_backend`: debe terminar con 641 correctas y 0 fallidas.

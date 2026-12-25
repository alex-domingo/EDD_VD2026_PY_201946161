# Datos de prueba (Fases 1 y 2)

En esta carpeta dejamos los datos de ejemplo para la calificación. Con ellos el sistema muestra los tres colores del semáforo, la validación de la carga masiva, lienzos de varias capas, las cuatro rotaciones del AVL, las colisiones de la Tabla Hash, un destino sin cobertura en la red vial y las divisiones del Árbol B.

| Archivo | Qué contiene |
| --- | --- |
| `usuarios.json` | 14 registros para la carga masiva: 12 válidos, un id repetido (37) y un correo repetido (`VALERIA@pixelcanvas.com`, en mayúsculas a propósito). |
| `lienzo_paisaje.json` | Paisaje de 16 × 16 en 4 capas: cielo, sol, montañas y pasto. Las capas vienen en desorden (3, 1, 4, 2) para mostrar que se aplican por `id_capa`. |
| `lienzo_hongo.json` | Hongo de 12 × 12 en 3 capas: sombrero, manchas y tallo con ojos. Deja celdas vacías (92 píxeles). |
| `lienzo_cohete.json` | Cohete de 16 × 16 en 4 capas: fondo, estrellas, cohete y fuego. |
| `clientes.json` | 11 registros para la carga masiva de clientes: 9 válidos, un DPI repetido y un DPI corto. Los 9 válidos dejan 4 colisiones en la tabla de 11 casillas. |
| `clientes_rehash.json` | 3 clientes más. Al cargarlos la tabla pasa de 11 a 23 casillas. |
| `rutas.txt` | La red vial de los 22 departamentos con distancias reales: 63 rutas válidas y la última línea con una distancia negativa, que se rechaza. Ninguna ruta llega a Izabal. |
| `escenario.json` | Qué obras crea cada artista, en qué orden las evalúa el administrador, qué archivos de clientes y rutas cargamos y qué obras se publican. |

En `escenario.json`, `clientes`, `rutas` y `publicaciones` son opcionales: sin ellos cargamos solo lo de la Fase 1.

## Arrancar el backend con los datos cargados

En CLion editamos la configuración `pixel_canvas_pro_backend` y en **Program arguments** escribimos `--datos-prueba`. Desde una terminal:

```
pixel_canvas_pro_backend.exe --datos-prueba
pixel_canvas_pro_backend.exe --datos-prueba C:\otra\carpeta
```

Sin carpeta usamos esta (`EDD_Fase2/datos-prueba`). La consola muestra los usuarios insertados y rechazados, la rotación que provocó cada evaluación, los clientes, las rutas y las obras en venta. Sin el argumento el backend arranca vacío, como siempre.

## Usuarios para iniciar sesión

| Rol | Correo | Contraseña | Qué muestra |
| --- | --- | --- | --- |
| Administrador | `pixeladmin@pixelart.org` | `VD2026` | Una obra pendiente en Gestión de obras (ART-012). |
| Artista (id 50) | `valeria@pixelcanvas.com` | `valeria123` | Semáforo **verde**: 6 obras aprobadas. |
| Artista (id 25) | `marco@pixelcanvas.com` | `marco123` | Semáforo **azul**: 3 aprobadas y 1 rechazada. |
| Artista (id 75) | `lucia.paz@pixelcanvas.com` | `lucia123` | Semáforo **amarillo**: 0 aprobadas, una obra en cada estado restante. |

Los otros 9 artistas (`andrea@`, `diego@`, `paula@`, `hugo@`, `elena@`, `tomas@`, `sara@`, `ivan@` y `clara@pixelcanvas.com`) no tienen obras; su contraseña es su nombre sin tilde seguido de `123`.

Los clientes entran por **Soy cliente** con su DPI:

| Cliente | DPI | Contraseña |
| --- | --- | --- |
| Jens Pablo | `1234567890101` | `sisaleedd2026` |
| Alejandra Ruiz | `2345678901202` | `alejandra123` |

Los otros 7 (Carlos, Gabriela, Rodrigo, Mónica, Esteban, Daniela y Fernando) usan su nombre sin tilde seguido de `123`; su DPI está en `clientes.json`.

## Evaluaciones y rotaciones del AVL

El AVL se ordena por id de obra. El administrador evalúa en este orden:

| # | Obra | Decisión | Rotación |
| --- | --- | --- | --- |
| 1 | ART-006 | Aceptado | ninguna |
| 2 | ART-005 | Aceptado | ninguna |
| 3 | ART-003 | Aceptado | simple a la derecha (izquierda-izquierda) |
| 4 | ART-007 | Aceptado | ninguna |
| 5 | ART-011 | Rechazado | simple a la izquierda (derecha-derecha) |
| 6 | ART-004 | Aceptado | ninguna |
| 7 | ART-002 | Aceptado | ninguna |
| 8 | ART-001 | Aceptado | ninguna |
| 9 | ART-009 | Aceptado | ninguna |
| 10 | ART-010 | Rechazado | doble izquierda-derecha |
| 11 | ART-008 | Aceptado | doble derecha-izquierda |

Al final la bitácora tiene 11 obras, altura 4 y preorden `5 3 2 1 4 9 7 6 8 10 11`.

## Publicaciones y Árbol B

Publicamos 7 obras en este orden. El Árbol B es de orden 5 y ordena por precio; si dos obras cuestan lo mismo, va primero la de menor id.

| # | Obra | Precio | Sale de |
| --- | --- | --- | --- |
| 1 | ART-001 | Q120.00 | Quetzaltenango |
| 2 | ART-007 | Q75.00 | Sololá |
| 3 | ART-002 | Q45.00 | Alta Verapaz |
| 4 | ART-003 | Q150.50 | Guatemala |
| 5 | ART-005 | Q60.00 | Petén |
| 6 | ART-004 | Q150.50 | Huehuetenango |
| 7 | ART-008 | Q210.00 | Izabal |

El árbol arranca con una división y 3 nodos. Dejamos ART-006 (Valeria) y ART-009 (Marco) aceptadas y sin publicar para hacer lo demás en vivo:

| Paso | Qué le pasa al árbol |
| --- | --- |
| Valeria publica ART-006 a Q180 | Segunda división |
| Jens compra ART-006 | Fusión |
| El administrador retira ART-002 | Préstamo |

## Envíos para probar

| De | A | Resultado |
| --- | --- | --- |
| Guatemala | San Marcos | 269 km con 4 escalas (Sacatepéquez, Chimaltenango, Sololá y Quetzaltenango) |
| Petén | Retalhuleu | 550 km con escalas, más corto que la ruta directa de 668 km |
| Izabal | Guatemala | 324 km: de Izabal sí se puede salir |
| Cualquier otro | Izabal | Fuera de cobertura |

## Probarlo a mano desde la interfaz

1. Con el backend vacío, entramos como administrador y en Gestión de usuarios hacemos la carga masiva con `usuarios.json`: el resumen dice 12 insertados y 2 rechazados con su motivo.
2. Entramos como cualquier artista y en Nueva obra importamos uno de los lienzos: la vista previa muestra todas las capas juntas.
3. Como administrador cargamos `clientes.json` en Clientes (9 insertados y 2 rechazados) y `rutas.txt` en Red vial (63 nuevas y 1 rechazada).

El recorrido completo de las dos fases está en [FLUJO_DE_PRUEBA.md](FLUJO_DE_PRUEBA.md).

## Pruebas automáticas

`pruebas_backend` usa estos archivos en las pruebas integrales de las dos fases: revisa los semáforos, las cuatro rotaciones, el flujo completo por la API (publicar, filtrar, comprar, retirar y bloquear) y que no queden nodos sin liberar al terminar. Si cambiamos un archivo de esta carpeta, esas pruebas avisan.

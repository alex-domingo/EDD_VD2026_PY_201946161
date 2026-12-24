# Datos de prueba (Fase 11)

En esta carpeta dejamos los datos de ejemplo para la calificación. Con ellos el sistema muestra los tres colores del semáforo, la validación de la carga masiva, lienzos de varias capas y las cuatro rotaciones del AVL.

| Archivo | Qué contiene |
| --- | --- |
| `usuarios.json` | 14 registros para la carga masiva: 12 válidos, un id repetido (37) y un correo repetido (`VALERIA@pixelcanvas.com`, en mayúsculas a propósito). |
| `lienzo_paisaje.json` | Paisaje de 16 × 16 en 4 capas: cielo, sol, montañas y pasto. Las capas vienen en desorden (3, 1, 4, 2) para mostrar que se aplican por `id_capa`. |
| `lienzo_hongo.json` | Hongo de 12 × 12 en 3 capas: sombrero, manchas y tallo con ojos. Deja celdas vacías (92 píxeles). |
| `lienzo_cohete.json` | Cohete de 16 × 16 en 4 capas: fondo, estrellas, cohete y fuego. |
| `escenario.json` | Qué obras crea cada artista y en qué orden las evalúa el administrador. |

## Arrancar el backend con los datos cargados

En CLion editamos la configuración `pixel_canvas_pro_backend` y en **Program arguments** escribimos `--datos-prueba`. Desde una terminal:

```
pixel_canvas_pro_backend.exe --datos-prueba
pixel_canvas_pro_backend.exe --datos-prueba C:\otra\carpeta
```

Sin carpeta usamos esta (`EDD_Fase2/datos-prueba`). La consola muestra los usuarios insertados y rechazados, y la rotación que provocó cada evaluación. Sin el argumento el backend arranca vacío, como siempre.

## Usuarios para iniciar sesión

| Rol | Correo | Contraseña | Qué muestra |
| --- | --- | --- | --- |
| Administrador | `pixeladmin@pixelart.org` | `VD2026` | Una obra pendiente en Gestión de obras (ART-012). |
| Artista (id 50) | `valeria@pixelcanvas.com` | `valeria123` | Semáforo **verde**: 6 obras aprobadas. |
| Artista (id 25) | `marco@pixelcanvas.com` | `marco123` | Semáforo **azul**: 3 aprobadas y 1 rechazada. |
| Artista (id 75) | `lucia.paz@pixelcanvas.com` | `lucia123` | Semáforo **amarillo**: 0 aprobadas, una obra en cada estado restante. |

Los otros 9 artistas (`andrea@`, `diego@`, `paula@`, `hugo@`, `elena@`, `tomas@`, `sara@`, `ivan@` y `clara@pixelcanvas.com`) no tienen obras; su contraseña es su nombre sin tilde seguido de `123`.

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

## Probarlo a mano desde la interfaz

1. Con el backend vacío, entramos como administrador y en Gestión de usuarios hacemos la carga masiva con `usuarios.json`: el resumen dice 12 insertados y 2 rechazados con su motivo.
2. Entramos como cualquier artista y en Nueva obra importamos uno de los lienzos: la vista previa muestra todas las capas juntas.

## Pruebas automáticas

`pruebas_backend` usa estos archivos en las pruebas integrales (Fase 11): revisa los semáforos, las cuatro rotaciones, el flujo completo por la API y que no queden nodos sin liberar al eliminar usuarios y obras. Si cambiamos un archivo de esta carpeta, esas pruebas avisan.

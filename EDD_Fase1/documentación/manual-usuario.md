# Manual de usuario: PixelCanvas Pro

PixelCanvas Pro es una aplicación web para crear arte en píxeles. Los **artistas** pintan lienzos y los envían a revisión; el **administrador** los acepta o rechaza, gestiona a los usuarios y genera los reportes Graphviz de las estructuras.

## Contenido

1. [Cómo iniciar la aplicación](#1-cómo-iniciar-la-aplicación)
2. [Inicio de sesión y registro](#2-inicio-de-sesión-y-registro)
3. [Panel del artista](#3-panel-del-artista)
4. [Panel del administrador](#4-panel-del-administrador)
5. [Formatos de archivo JSON](#5-formatos-de-archivo-json)
6. [Mensajes de error frecuentes](#6-mensajes-de-error-frecuentes)

## 1. Cómo iniciar la aplicación

Se necesitan dos programas abiertos al mismo tiempo: el backend (C++) y el frontend (Angular). Los requisitos de instalación están en el [manual técnico](manual-tecnico.md#2-requisitos-e-instalación).

1. **Backend**: en CLion ejecutar el objetivo `pixel_canvas_pro_backend`. La consola muestra `backend escuchando en http://127.0.0.1:8080`.
    - Para arrancar con datos de ejemplo (usuarios, obras y bitácora ya cargados), agregar `--datos-prueba` en *Program arguments*.
2. **Frontend**: en una terminal dentro de `EDD_Fase1/pixel-canvas-pro-frontend` ejecutar `npm install` (solo la primera vez) y luego `npm start`.
3. Abrir `http://localhost:4200` en el navegador.

| Usuario | Correo | Contraseña |
| --- | --- | --- |
| Administrador (siempre existe) | `pixeladmin@pixelart.org` | `VD2026` |
| Artista de ejemplo, semáforo verde | `valeria@pixelcanvas.com` | `valeria123` |
| Artista de ejemplo, semáforo azul | `marco@pixelcanvas.com` | `marco123` |
| Artista de ejemplo, semáforo amarillo | `lucia.paz@pixelcanvas.com` | `lucia123` |

Los artistas de ejemplo solo existen si el backend arrancó con `--datos-prueba`. Los datos viven en memoria: al cerrar el backend se pierden.

## 2. Inicio de sesión y registro

![Pantalla de inicio de sesión](capturas/01-login.png)

- **Iniciar sesión**: escribir correo y contraseña y presionar *Iniciar sesión*. El sistema lleva al artista a su galería y al administrador a su resumen.
- **Registrarme**: la pestaña de la derecha crea una cuenta nueva de artista con nombre, correo y contraseña. El id se asigna solo y la sesión queda abierta.

![Registro de un artista nuevo](capturas/02-registro.png)

Si el correo o la contraseña no coinciden, aparece un aviso en rojo:

![Error de credenciales](capturas/03-login-error.png)

Para salir, usar el botón **Salir** de la barra superior.

## 3. Panel del artista

### 3.1 Mi galería

![Galería del artista](capturas/04-galeria.png)

Muestra todas las obras del artista en tarjetas con su miniatura, código (ART-001), estado y tamaño.

- **Fichas de estado** (Todas, Borradores, En revisión, Aceptadas, Rechazadas): filtran las tarjetas y muestran cuántas hay de cada una.
- **Semáforo**: indica el nivel de actividad según las obras aprobadas: 0 a 2 amarillo, 3 a 5 azul, 6 o más verde. La barra muestra cuántas faltan para el siguiente color.
- **Buscar** y **Ordenar**: por nombre o código; de la más reciente a la más antigua, al revés o por nombre.

Botones de cada tarjeta:

| Botón | Qué hace | Cuándo aparece |
| --- | --- | --- |
| Editar / Ver | Abre el lienzo en el editor (en solo lectura si ya no es borrador) | Siempre |
| Generar Gráfico | Muestra la Matriz Dispersa de la obra dibujada con Graphviz | Siempre |
| JSON | Descarga el lienzo como `ART-xxx.json` (exportar) | Siempre |
| Enviar | Manda la obra a revisión del administrador | Solo en borradores |
| ✕ | Elimina la obra | Solo en borradores |

![Generar Gráfico: Matriz Dispersa de una obra](capturas/05-generar-grafico.png)

### 3.2 Nueva obra

![Crear una obra nueva](capturas/06-nueva-obra.png)

1. Escribir el **nombre** de la obra.
2. Elegir el **lienzo**:
    - *En blanco*: se pinta desde cero en el editor.
    - *Importar JSON*: arrastrar o elegir un archivo de capas, pegar el texto o usar un ejemplo. El sistema lo valida y muestra cuántas capas y píxeles trae.
3. Elegir el **tamaño** (8×8 a 64×64, o personalizado hasta 1024×1024). Si el JSON pinta más lejos, el lienzo crece.
4. Presionar **Crear y abrir el editor**. La obra queda como *Borrador*.

![Importar un lienzo JSON con vista previa](capturas/07-importar-json.png)

### 3.3 Editor de lienzo

![Editor de lienzo](capturas/08-editor.png)

| Herramienta | Uso |
| --- | --- |
| Lápiz | Pinta la celda con el color elegido (clic o arrastre) |
| Borrador / clic derecho | Deja la celda vacía |
| Relleno | Pinta toda el área contigua del mismo color |
| Gotero | Toma el color de una celda |
| Paleta y campo HEX | Eligen el color (`#RRGGBB`) |
| Zoom y Cuadrícula | Acercan el lienzo y muestran u ocultan las líneas |
| Limpiar | Borra todo el lienzo (se puede deshacer) |
| Importar JSON | Pinta un archivo encima del lienzo o lo reemplaza |

Atajos: `Ctrl+S` guardar, `Ctrl+Z` deshacer, `Ctrl+Y` rehacer.

Botones superiores: **Guardar** (envía el lienzo al servidor), **Exportar JSON** y **Enviar a revisión**. Exportar y enviar guardan antes si hay cambios. Si se intenta salir con cambios sin guardar, el sistema pregunta primero. No se puede enviar un lienzo vacío.

### 3.4 Mi cuenta

![Mi cuenta](capturas/09-cuenta.png)

Permite cambiar el nombre, el correo y la contraseña. El id no cambia nunca.

## 4. Panel del administrador

### 4.1 Resumen

![Resumen del administrador](capturas/10-admin-resumen.png)

Muestra cuántos usuarios hay, las sesiones abiertas, si Graphviz está disponible y la versión de la API. Debajo se puede generar al momento cualquiera de los tres reportes principales.

### 4.2 Gestión de obras

![Gestión de obras](capturas/11-admin-obras.png)

Lista las obras de todos los artistas. Empieza filtrada en **En revisión**, que son las que esperan decisión. Se puede buscar por nombre, código, artista o id del artista.

1. Presionar **Revisar** para ver el lienzo y su Matriz Dispersa.
2. Presionar **Aceptar** o **Rechazar** y confirmar.

![Revisión de una obra](capturas/12-admin-revision.png)

![Confirmación antes de evaluar](capturas/13-admin-confirmar.png)

La decisión es definitiva: la obra entra a la Bitácora de Arte (árbol AVL) y no se puede volver a evaluar. Si fue aceptada, suma al semáforo de su artista. La columna *Evaluaciones recientes* muestra el nodo que entró al AVL con su altura y factor de equilibrio.

### 4.3 Gestión de usuarios

![Gestión de usuarios](capturas/14-admin-usuarios.png)

La tabla muestra el Árbol de Artistas (BST) en inorden, es decir, ordenado por id, con las obras aprobadas sobre las totales y el semáforo.

- **Buscar en el BST**: por id, por correo o por parte del nombre.
- **Registrar usuario**: nombre, correo y contraseña. El id es opcional; vacío toma el mayor + 1.
- **Eliminar** (✕): borra al artista y toda su cartera de obras. Las obras que ya estaban en la bitácora se conservan. El administrador no se puede eliminar.
- **Carga masiva**: arrastrar o elegir un archivo JSON de usuarios (o *Usar ejemplo*) y presionar **Cargar usuarios**. El resumen dice cuántos se leyeron, insertaron y rechazaron, con el motivo de cada rechazo (id repetido, correo repetido, datos vacíos).

![Resultado de la carga masiva](capturas/15-carga-masiva.png)

Archivo de prueba: `EDD_Fase1/datos-prueba/usuarios.json` (12 válidos, un id repetido y un correo repetido).

### 4.4 Reportes

Cada reporte se genera con Graphviz al presionar **Generar Gráfico**, a partir del estado actual de las estructuras. Los botones −, Ajustar y + controlan el zoom; **Descargar SVG** guarda la imagen y **¿Dónde se guardó?** muestra la ruta de los archivos `.dot` y `.svg` en el servidor.

| Reporte | Estructura | Qué muestra |
| --- | --- | --- |
| Árbol de Artistas | BST | Cada usuario con su color de semáforo; el administrador en gris |
| Bitácora de Arte | AVL | Las obras evaluadas: verde aceptada, rojo rechazada, con su factor de equilibrio |
| Inventario de Arte | Lista de Listas | Cada artista y, debajo, la lista de sus obras con su estado |
| Lienzo de una obra | Matriz Dispersa | Las cabeceras de filas y columnas y todas las celdas, pintadas o vacías |

![Reporte del BST con semáforo](capturas/16-reporte-bst.png)

![Reporte del AVL de la bitácora](capturas/17-reporte-avl.png)

![Reporte de la Lista de Listas](capturas/18-reporte-lista.png)

![Reporte de la Matriz Dispersa de una obra](capturas/19-reporte-matriz.png)

### 4.5 Recorridos

![Recorridos de los árboles](capturas/20-recorridos.png)

1. Elegir el árbol: **Árbol de Artistas** (BST) o **Bitácora de Arte** (AVL).
2. Elegir el orden: **Preorden** (raíz, izquierdo, derecho), **Inorden** (izquierdo, raíz, derecho) o **Postorden** (izquierdo, derecho, raíz).

La pantalla muestra la secuencia con flechas y una tabla con cada nodo. **Ver el árbol (Graphviz)** dibuja el árbol para comparar.

## 5. Formatos de archivo JSON

**Lienzo (importar y exportar).** Las capas se aplican en orden de `id_capa`; si dos capas pintan la misma celda, gana la última.

```json
[
  { "id_capa": 1, "pixeles": [ { "fila": 0, "columna": 2, "color": "#FF0000" } ] },
  { "id_capa": 2, "pixeles": [ { "fila": 0, "columna": 2, "color": "#00FF00" } ] }
]
```

**Usuarios (carga masiva).** Todos entran como artistas.

```json
[
  { "id": 50, "nombre": "Valeria Ríos", "correo": "valeria@pixelcanvas.com", "contrasena": "valeria123" }
]
```

Ejemplos listos en `EDD_Fase1/datos-prueba/`: `usuarios.json`, `lienzo_paisaje.json`, `lienzo_hongo.json` y `lienzo_cohete.json`.

## 6. Mensajes de error frecuentes

| Mensaje | Causa | Solución |
| --- | --- | --- |
| "API sin conexión" en la barra inferior | El backend no está corriendo | Ejecutar `pixel_canvas_pro_backend` en CLion |
| "Correo o contraseña incorrectos" | Credenciales mal escritas | Revisar el correo y las mayúsculas de la contraseña |
| "Ya existe un usuario con id …" / "El correo … ya está registrado" | Id o correo repetido al registrar o en la carga masiva | Usar otro id o correo |
| "La obra ART-xxx no tiene píxeles…" | Se intentó enviar un lienzo vacío | Pintar al menos una celda |
| "La obra ART-xxx ya fue evaluada…" | Se intentó evaluar dos veces | Ninguna: la decisión es final |
| El reporte no se genera | Graphviz no está en el PATH | Instalar Graphviz, verificar con `dot -V` y reiniciar CLion |
| La sesión se cerró sola | Se reinició el backend | Volver a iniciar sesión |

# Manual de usuario: PixelCanvas Pro

PixelCanvas Pro es una aplicación web para crear, vender y comprar arte en píxeles. Los **artistas** pintan lienzos, los envían a revisión y publican en el Marketplace los que se aceptan. Los **clientes** compran obras y ven la ruta más corta del envío. El **administrador** evalúa las obras, supervisa el Marketplace, gestiona usuarios, clientes y rutas, y genera los reportes Graphviz de las estructuras.

## Contenido

1. [Cómo iniciar la aplicación](#1-cómo-iniciar-la-aplicación)
2. [Inicio de sesión y registro](#2-inicio-de-sesión-y-registro)
3. [Panel del artista](#3-panel-del-artista)
4. [Panel del cliente](#4-panel-del-cliente)
5. [Panel del administrador](#5-panel-del-administrador)
6. [Formatos de archivo](#6-formatos-de-archivo)
7. [Mensajes de error frecuentes](#7-mensajes-de-error-frecuentes)

## 1. Cómo iniciar la aplicación

Se necesitan dos programas abiertos al mismo tiempo: el backend (C++) y el frontend (Angular). Los requisitos de instalación están en el [manual técnico](manual-tecnico.md#2-requisitos-e-instalación).

1. **Backend**: en CLion ejecutar el objetivo `pixel_canvas_pro_backend`. La consola muestra `backend escuchando en http://127.0.0.1:8080`.
    - Para arrancar con datos de ejemplo (usuarios, obras, bitácora, clientes, rutas y obras en venta), agregar `--datos-prueba` en *Program arguments*.
2. **Frontend**: en una terminal dentro de `EDD_Fase2/pixel-canvas-pro-frontend` ejecutar `npm install` (solo la primera vez) y luego `npm start`.
3. Abrir `http://localhost:4200` en el navegador.

| Usuario | Entra con | Contraseña |
| --- | --- | --- |
| Administrador (siempre existe) | `pixeladmin@pixelart.org` | `VD2026` |
| Artista de ejemplo, semáforo verde | `valeria@pixelcanvas.com` | `valeria123` |
| Artista de ejemplo, semáforo azul | `marco@pixelcanvas.com` | `marco123` |
| Artista de ejemplo, semáforo amarillo | `lucia.paz@pixelcanvas.com` | `lucia123` |
| Cliente de ejemplo, Jens Pablo | DPI `1234567890101` | `sisaleedd2026` |
| Cliente de ejemplo, Alejandra Ruiz | DPI `2345678901202` | `alejandra123` |

Los artistas y clientes de ejemplo solo existen si el backend arrancó con `--datos-prueba`. Los datos viven en memoria: al cerrar el backend se pierden.

## 2. Inicio de sesión y registro

![Pantalla de inicio de sesión](capturas/01-login.png)

- **Iniciar sesión**: para artistas y para el administrador. Escribir correo y contraseña y presionar *Iniciar sesión*. El sistema lleva al artista a su galería y al administrador a su resumen.
- **Soy cliente**: para compradores. Escribir el DPI de 13 dígitos (con o sin espacios) y la contraseña, y presionar *Entrar a comprar*. Las cuentas de cliente las crea el administrador con la carga masiva.
- **Registrarme**: crea una cuenta nueva de artista con nombre, correo y contraseña. El id se asigna solo y la sesión queda abierta.

![Entrada de un cliente con su DPI](capturas/04-login-cliente.png)

![Registro de un artista nuevo](capturas/02-registro.png)

Si los datos no coinciden, aparece un aviso en rojo:

![Error de credenciales](capturas/03-login-error.png)

Si el administrador bloqueó la cuenta de un cliente, el aviso lo dice y no lo deja entrar:

![Cuenta bloqueada](capturas/05-cuenta-bloqueada.png)

Para salir, usar el botón **Salir** de la barra superior.

## 3. Panel del artista

### 3.1 Mi galería

![Galería del artista](capturas/06-galeria.png)

Muestra todas las obras del artista en tarjetas con su miniatura, código (ART-001), estado y tamaño. Las que ya se publicaron muestran también su situación (En venta, Vendida o Retirada), su precio y el departamento del que salen.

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
| Publicar | Pone la obra en venta en el Marketplace | Solo en obras aceptadas que nunca se publicaron |
| ✕ | Elimina la obra | Solo en borradores |

![Generar Gráfico: Matriz Dispersa de una obra](capturas/07-generar-grafico.png)

### 3.2 Nueva obra

![Crear una obra nueva](capturas/08-nueva-obra.png)

1. Escribir el **nombre** de la obra.
2. Elegir el **lienzo**:
    - *En blanco*: se pinta desde cero en el editor.
    - *Importar JSON*: arrastrar o elegir un archivo de capas, pegar el texto o usar un ejemplo. El sistema lo valida y muestra cuántas capas y píxeles trae.
3. Elegir el **tamaño** (8×8 a 64×64, o personalizado hasta 1024×1024). Si el JSON pinta más lejos, el lienzo crece.
4. Presionar **Crear y abrir el editor**. La obra queda como *Borrador*.

![Importar un lienzo JSON con vista previa](capturas/09-importar-json.png)

### 3.3 Editor de lienzo

![Editor de lienzo](capturas/10-editor.png)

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

### 3.4 Publicar una obra

Cuando el administrador acepta una obra, su tarjeta muestra el botón **Publicar**.

![Ventana para publicar una obra](capturas/11-publicar.png)

1. Presionar **Publicar** en la tarjeta de la obra.
2. Escribir el **precio** en quetzales, mayor que cero y con dos decimales como máximo.
3. Elegir el **departamento de origen**, que es de donde sale el envío. La lista muestra los departamentos de la red vial que cargó el administrador.
4. Presionar **Publicar**. La obra aparece de inmediato en el Marketplace.

Cada obra se publica una sola vez: después no se puede cambiar el precio ni el departamento. Si se vende o el administrador la retira, sigue en la galería y conserva su lugar en el semáforo, pero no se puede volver a publicar.

### 3.5 Marketplace

![Marketplace visto por un artista](capturas/12-marketplace-artista.png)

Muestra las obras en venta de todos los artistas, de menor a mayor precio. Se puede filtrar por precio mínimo y máximo. Desde aquí el artista solo mira; las compras se hacen con una cuenta de cliente.

### 3.6 Mi cuenta

![Mi cuenta](capturas/13-cuenta.png)

Permite cambiar el nombre, el correo y la contraseña. El id no cambia nunca.

## 4. Panel del cliente

### 4.1 Catálogo

![Catálogo de obras en venta](capturas/14-catalogo.png)

Muestra las obras en venta de menor a mayor precio, con su artista y el departamento del que salen.

Para filtrar, escribir un **precio mínimo**, un **precio máximo** o los dos y presionar **Filtrar**. Los dos límites se incluyen: de 150.50 a 180 aparecen también las obras de Q150.50 y de Q180.00. **Ver todo** quita el filtro.

![Catálogo filtrado por precio](capturas/15-catalogo-filtrado.png)

### 4.2 Ver el envío y comprar

1. Presionar **Ver y comprar** en una obra.
2. Elegir **a qué departamento la enviamos**. El sistema calcula la ruta más corta desde el departamento de origen y muestra los kilómetros en total y los acumulados en cada parada.
3. Presionar **Comprar por Q…** y confirmar. La obra sale del catálogo y se abre *Mis compras*.

![Ruta de envío antes de comprar](capturas/16-ruta-de-envio.png)

Si no hay ninguna ruta hasta el destino, aparece **Fuera de cobertura** y el botón de comprar queda desactivado. Se puede elegir otro departamento o buscar otra obra.

![Destino fuera de cobertura](capturas/17-fuera-de-cobertura.png)

### 4.3 Mis compras

![Mis compras con la ruta de entrega](capturas/18-mis-compras.png)

A la izquierda está la lista de compras; al elegir una se ven sus datos, las paradas del envío y el mapa de la red vial con la ruta resaltada (verde el origen, naranja el destino). La ruta queda guardada como estaba el día de la compra, aunque después cambien las distancias.

## 5. Panel del administrador

### 5.1 Resumen

![Resumen del administrador](capturas/19-admin-resumen.png)

Muestra cuántos usuarios hay, las sesiones abiertas, si Graphviz está disponible y la versión de la API. Debajo se puede generar al momento cualquiera de los seis reportes principales.

### 5.2 Gestión de obras

![Gestión de obras](capturas/20-admin-obras.png)

Lista las obras de todos los artistas. Empieza filtrada en **En revisión**, que son las que esperan decisión. Se puede buscar por nombre, código, artista o id del artista.

1. Presionar **Revisar** para ver el lienzo y su Matriz Dispersa.
2. Presionar **Aceptar** o **Rechazar** y confirmar.

![Revisión de una obra](capturas/21-admin-revision.png)

![Confirmación antes de evaluar](capturas/22-admin-confirmar.png)

La decisión es definitiva: la obra entra a la Bitácora de Arte (árbol AVL) y no se puede volver a evaluar. Si fue aceptada, suma al semáforo de su artista. La columna *Evaluaciones recientes* muestra el nodo que entró al AVL con su altura y factor de equilibrio.

### 5.3 Marketplace

![Supervisión del Marketplace](capturas/23-admin-marketplace.png)

Muestra las obras en venta con el mismo filtro de precios del catálogo y, abajo, el **Árbol B** que las ordena.

Para quitar una obra de la venta, presionar **Retirar** y confirmar. La obra sale del Marketplace y del Árbol B, la bitácora anota "El admin ha eliminado la obra" y el artista la conserva en su galería. No se puede volver a publicar.

![Confirmación antes de retirar](capturas/24-confirmar-retiro.png)

### 5.4 Gestión de usuarios

![Gestión de usuarios](capturas/25-admin-usuarios.png)

La tabla muestra el Árbol de Artistas (BST) en inorden, es decir, ordenado por id, con las obras aprobadas sobre las totales y el semáforo.

- **Buscar en el BST**: por id, por correo o por parte del nombre.
- **Registrar usuario**: nombre, correo y contraseña. El id es opcional; vacío toma el mayor + 1.
- **Eliminar** (✕): borra al artista y toda su cartera de obras. Las obras que ya estaban en la bitácora se conservan. El administrador no se puede eliminar.
- **Carga masiva**: arrastrar o elegir un archivo JSON de usuarios (o *Usar ejemplo*) y presionar **Cargar usuarios**. El resumen dice cuántos se leyeron, insertaron y rechazaron, con el motivo de cada rechazo (id repetido, correo repetido, datos vacíos).

![Resultado de la carga masiva](capturas/26-carga-usuarios.png)

Archivo de prueba: `EDD_Fase2/datos-prueba/usuarios.json` (12 válidos, un id repetido y un correo repetido).

### 5.5 Clientes

![Gestión de clientes](capturas/27-admin-clientes.png)

Los clientes viven en una **Tabla Hash**: el DPI decide en qué casilla cae cada uno. Arriba están las métricas (clientes, casillas, factor de carga, colisiones, cadena más larga y bloqueados) y la distribución de claves. Dos bloques o más en una casilla son una colisión. Abajo está el dibujo de la tabla.

- **Buscar**: por DPI o por parte del nombre.
- **Bloquear**: cierra las sesiones del cliente y no lo deja entrar. Sus compras se conservan. **Desbloquear** le devuelve el acceso.
- **Carga masiva**: arrastrar o elegir un archivo JSON de clientes (o *Usar ejemplo*) y presionar **Cargar clientes**. El resumen muestra los insertados y el motivo de cada rechazo (DPI repetido, DPI sin 13 dígitos, datos vacíos).

Cuando la tabla se llena demasiado, crece sola y reparte otra vez a los clientes. Con los datos de ejemplo se ve al cargar `clientes_rehash.json`: pasa de 11 a 23 casillas y las colisiones bajan de 4 a 2.

![La tabla después de crecer](capturas/28-clientes-rehash.png)

### 5.6 Red vial

![Red vial con los 22 departamentos](capturas/29-admin-red-vial.png)

Es el mapa de departamentos y rutas con el que se calculan los envíos. Conviene cargarlo primero: sin departamentos los artistas no pueden publicar.

- **Carga masiva**: arrastrar o elegir un archivo `.txt` (o *Usar ejemplo*) y presionar **Cargar rutas**. Si una ruta ya existía, cambia su distancia. Las líneas mal escritas se rechazan con su número y su motivo, y las demás sí entran.
- **Registrar ruta**: elegir origen y destino y escribir la distancia. El formulario sugiere la distancia real por carretera entre los dos departamentos.

Cada ruta va en **un solo sentido**. Para que se pueda ir y volver hay que registrar las dos.

### 5.7 Reportes

Cada reporte se genera con Graphviz al presionar **Generar Gráfico**, a partir del estado actual de las estructuras. Los botones −, Ajustar y + controlan el zoom; **Descargar SVG** guarda la imagen, **Abrir** la muestra en otra pestaña y **¿Dónde se guardó?** muestra la ruta de los archivos `.dot` y `.svg` en el servidor.

| Reporte | Estructura | Qué muestra |
| --- | --- | --- |
| Árbol de Artistas | BST | Cada usuario con su color de semáforo; el administrador en gris |
| Bitácora de Arte | AVL | Las obras evaluadas: verde aceptada, rojo rechazada, con su factor de equilibrio y, si las hubo, su venta o su retiro |
| Inventario de Arte | Lista de Listas | Cada artista y, debajo, la lista de sus obras con su estado |
| Lienzo de una obra | Matriz Dispersa | Las cabeceras de filas y columnas y todas las celdas, pintadas o vacías |
| Marketplace | Árbol B | Las obras en venta ordenadas por precio, con las divisiones, préstamos y fusiones del árbol |
| Clientes | Tabla Hash | Cada casilla con su cadena de clientes: verde activo, rojo bloqueado |
| Red vial | Grafo Dirigido | Los departamentos y las rutas entre ellos con sus kilómetros |

![Reporte del BST con semáforo](capturas/30-reporte-bst.png)

![Reporte del AVL de la bitácora](capturas/31-reporte-avl.png)

![Reporte de la Lista de Listas](capturas/32-reporte-lista.png)

![Reporte de la Matriz Dispersa de una obra](capturas/33-reporte-matriz.png)

![Reporte del Árbol B del Marketplace](capturas/34-reporte-arbol-b.png)

![Reporte de la Tabla Hash de clientes](capturas/35-reporte-tabla-hash.png)

El reporte de la red vial es el mismo mapa de la [sección 5.6](#56-red-vial).

### 5.8 Recorridos

![Recorridos de los árboles](capturas/36-recorridos.png)

1. Elegir el árbol: **Árbol de Artistas** (BST) o **Bitácora de Arte** (AVL).
2. Elegir el orden: **Preorden** (raíz, izquierdo, derecho), **Inorden** (izquierdo, raíz, derecho) o **Postorden** (izquierdo, derecho, raíz).

La pantalla muestra la secuencia con flechas y una tabla con cada nodo. **Ver el árbol (Graphviz)** dibuja el árbol para comparar.

## 6. Formatos de archivo

Hay ejemplos listos de todos en `EDD_Fase2/datos-prueba/`.

**Lienzo (importar y exportar), JSON.** Las capas se aplican en orden de `id_capa`; si dos capas pintan la misma celda, gana la última. Ejemplos: `lienzo_paisaje.json`, `lienzo_hongo.json` y `lienzo_cohete.json`.

```json
[
  { "id_capa": 1, "pixeles": [ { "fila": 0, "columna": 2, "color": "#FF0000" } ] },
  { "id_capa": 2, "pixeles": [ { "fila": 0, "columna": 2, "color": "#00FF00" } ] }
]
```

**Usuarios (carga masiva), JSON.** Todos entran como artistas. Ejemplo: `usuarios.json`.

```json
[
  { "id": 50, "nombre": "Valeria Ríos", "correo": "valeria@pixelcanvas.com", "contrasena": "valeria123" }
]
```

**Clientes (carga masiva), JSON.** El DPI va entre comillas y tiene 13 dígitos. Ejemplos: `clientes.json` y `clientes_rehash.json`.

```json
[
  { "dpi": "1234567890101", "nombre": "Jens Pablo", "password": "sisaleedd2026" }
]
```

**Rutas (carga masiva), texto.** Una ruta por línea: origen, destino y distancia en kilómetros. La primera línea de este ejemplo va de Guatemala a Escuintla y la segunda es la vuelta. Ejemplo: `rutas.txt`.

```
Guatemala, Escuintla, 59
Escuintla, Guatemala, 59
```

## 7. Mensajes de error frecuentes

| Mensaje | Causa | Solución |
| --- | --- | --- |
| "API sin conexión" en la barra inferior | El backend no está corriendo | Ejecutar `pixel_canvas_pro_backend` en CLion |
| "Correo o contraseña incorrectos" / "DPI o contraseña incorrectos" | Credenciales mal escritas | Revisar los datos y las mayúsculas de la contraseña |
| "La cuenta está bloqueada…" | El administrador bloqueó al cliente | Pedirle que la desbloquee en Clientes |
| "Ya existe un usuario con id …" / "El correo … ya está registrado" | Id o correo repetido al registrar o en la carga masiva | Usar otro id o correo |
| "Ya existe un cliente con DPI …" | DPI repetido en la carga masiva | Ninguna: se conserva el primero |
| "La obra ART-xxx no tiene píxeles…" | Se intentó enviar un lienzo vacío | Pintar al menos una celda |
| "La obra ART-xxx ya fue evaluada…" | Se intentó evaluar dos veces | Ninguna: la decisión es final |
| "El precio debe ser mayor que cero" / "El precio puede tener hasta 2 decimales" | Precio inválido al publicar | Escribirlo como `125.50` |
| La lista de departamentos sale vacía | La red vial no tiene rutas | El administrador las carga en Red vial |
| "… está fuera de cobertura: no hay ruta desde …" | Ninguna ruta llega a ese destino | Elegir otro departamento u otra obra |
| "La obra ART-xxx ya se vendió" / "… no está en venta" | Otro cliente la compró o el administrador la retiró | Volver al catálogo y elegir otra |
| El reporte no se genera | Graphviz no está en el PATH | Instalar Graphviz, verificar con `dot -V` y reiniciar CLion |
| La sesión se cerró sola | Se reinició el backend, o se bloqueó la cuenta | Volver a iniciar sesión |

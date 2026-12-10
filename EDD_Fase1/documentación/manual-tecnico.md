# Manual técnico: PixelCanvas Pro

PixelCanvas Pro es una aplicación web con un backend en C++20 que expone una API REST y un frontend en Angular 21 que la consume. El backend guarda todo en memoria con cuatro estructuras propias (BST, Lista de Listas, Matriz Dispersa y AVL) y dibuja cada una con Graphviz.

## Contenido

1. [Arquitectura](#1-arquitectura)
2. [Requisitos e instalación](#2-requisitos-e-instalación)
3. [Organización del código](#3-organización-del-código)
4. [Estructuras de datos](#4-estructuras-de-datos)
5. [Reglas del sistema](#5-reglas-del-sistema)
6. [API REST](#6-api-rest)
7. [Reportes Graphviz](#7-reportes-graphviz)
8. [Frontend](#8-frontend)
9. [Pruebas](#9-pruebas)
10. [Decisiones de diseño](#10-decisiones-de-diseño)

## 1. Arquitectura

```mermaid
flowchart LR
    A["Angular 21<br/>localhost:4200"] -- "HTTP + JSON<br/>Bearer token" --> B["ServidorApi<br/>cpp-httplib :8080"]
    B --> C["SistemaPixelCanvas<br/>reglas de negocio"]
    C --> D["ArbolBST<br/>usuarios"]
    C --> E["ListaDeListas<br/>carteras"]
    C --> F["ArbolAVL<br/>bitácora"]
    E --> G["MatrizDispersa<br/>un lienzo por obra"]
    D -. "Usuario::cartera" .-> E
    C --> H["GeneradorGraphviz<br/>.dot → dot -Tsvg"]
```

Cada capa tiene una sola responsabilidad:

| Capa | Clase | Responsabilidad |
| --- | --- | --- |
| HTTP | `ServidorApi`, `GestorSesiones` | Rutas, CORS, tokens y traducción de errores a códigos HTTP |
| Negocio | `SistemaPixelCanvas` | Permisos por rol, ciclo de vida de la obra y coordinación de las cuatro estructuras |
| Datos | `ArbolBST`, `ListaDeListas`, `MatrizDispersa`, `ArbolAVL` | Almacenamiento en memoria con punteros propios |
| Reportes | `GeneradorGraphviz` | Escribe el `.dot` y ejecuta `dot -Tsvg` |

## 2. Requisitos e instalación

| Herramienta | Versión usada | Para qué |
| --- | --- | --- |
| CLion con MinGW | GCC 15.2 | Compilar el backend (C++20) |
| CMake | 3.20 o mayor | Configurar el proyecto |
| Graphviz | `dot` en el PATH | Generar los reportes |
| Node.js | 20.19+ o 22.12+ | Ejecutar Angular 21 |

Bibliotecas externas, incluidas en `third_party/`: `httplib.h` (servidor HTTP) y `json.hpp` (nlohmann/json). Solo se usan para red y JSON; ninguna estructura de datos depende de ellas.

**Backend.** Abrir `EDD_Fase1/pixel-canvas-pro-backend` en CLion. El `CMakeLists.txt` genera tres objetivos:

| Objetivo | Tipo | Contenido |
| --- | --- | --- |
| `pixel_canvas_nucleo` | Biblioteca estática | Todo `src/` menos `main.cpp` |
| `pixel_canvas_pro_backend` | Ejecutable | El servidor en `127.0.0.1:8080`. Con `--datos-prueba [carpeta]` precarga el escenario de `EDD_Fase1/datos-prueba` |
| `pruebas_backend` | Ejecutable | Las pruebas de todas las fases |

En Windows se enlaza `ws2_32` y se define `_WIN32_WINNT=0x0A00`. Con MinGW se agrega `-Wa,-mbig-obj` porque `httplib.h` genera demasiadas secciones en Debug.

**Frontend.** En `EDD_Fase1/pixel-canvas-pro-frontend`: `npm install` y `npm start`. `proxy.conf.json` reenvía `/api` a `localhost:8080`.

## 3. Organización del código

```
EDD_Fase1/
├── datos-prueba/                 Usuarios, lienzos y escenario para la calificación
├── documentación/                Estos manuales y sus capturas
├── pixel-canvas-pro-backend/
│   ├── include/  y  src/
│   │   ├── modelos/              Pixel, Obra (EstadoObra), Usuario (Rol, Semaforo)
│   │   ├── estructuras/          MatrizDispersa, ListaDeListas, ArbolBST, ArbolAVL, Recorrido, ContadorInstancias
│   │   ├── servicios/            SistemaPixelCanvas, EscenarioPrueba
│   │   ├── graphviz/             GeneradorGraphviz
│   │   └── api/                  ServidorApi, GestorSesiones
│   ├── pruebas/                  Un archivo de pruebas por fase
│   ├── peticiones/               pixel-canvas-pro.http (cliente HTTP de CLion)
│   ├── ejemplos/                 JSON de ejemplo usados por las pruebas
│   └── reportes/                 Salida de Graphviz (ignorada por git)
└── pixel-canvas-pro-frontend/    Angular 21
```

## 4. Estructuras de datos

Ninguna estructura usa contenedores de la STL (`vector`, `map`, `list`): todas son nodos con punteros propios, memoria dinámica y destructores que liberan todo. Ninguna se puede copiar (constructor de copia eliminado) para evitar liberar la misma memoria dos veces.

Notación de complejidad: *n* usuarios, *h* altura del BST, *m* artistas, *N* obras en total, *k* obras de un artista, *f* y *c* filas y columnas con píxeles, *p* píxeles.

```mermaid
flowchart TB
    U["NodoUsuario (BST)<br/>Usuario{id, correo, rol, cartera*}"] -- "cartera" --> AR["NodoArtista<br/>(cabecera circular)"]
    AR <--> AR2["NodoArtista siguiente"]
    AR --> O1["NodoObra"] <--> O2["NodoObra"]
    O1 --> OB["Obra{id, nombre, estado}"] --> M["MatrizDispersa"]
    OB -. "copia al evaluar" .-> AV["NodoAVL<br/>{idObra, nombre, estado, altura}"]
```

### 4.1 Árbol Binario de Búsqueda de usuarios (`ArbolBST`)

Guarda a todos los usuarios ordenados por **id**: menores a la izquierda, mayores a la derecha. El administrador (id 0) se inserta al arrancar y no se puede eliminar. Cada artista guarda un puntero `cartera` a su nodo en la Lista de Listas.

| Operación | Cómo funciona | Complejidad |
| --- | --- | --- |
| `insertar` | Baja por id; antes valida id y correo únicos, correo con formato válido y campos no vacíos | O(n), por la revisión del correo |
| `buscar(id)` | Baja comparando ids | O(h) |
| `buscarPorCorreo` | Recorre todo el árbol (el árbol no está ordenado por correo). Lo usa el login | O(n) |
| `eliminar` | Tres casos: hoja, un hijo y dos hijos (sucesor inorden) | O(h) |
| `preorden`, `inorden`, `postorden` | Recursivos | O(n) |
| `cargarUsuariosJson` | Valida cada registro por separado e inserta los válidos; reporta los rechazados con posición y motivo | O(r · n) para *r* registros |

**Semáforo.** `Usuario::semaforo()` sigue el puntero `cartera` y cuenta las obras aceptadas en O(k): de 0 a 2 amarillo, de 3 a 5 azul, 6 o más verde. El administrador no aplica (gris, "Obras: N/A").

### 4.2 Lista de Listas de carteras (`ListaDeListas`)

- **Lista principal**: circular y doblemente enlazada de `NodoArtista`, ordenada por id. El último apunta al primero y el primero al último.
- **Listas internas**: una lista doble (no circular) de `NodoObra` por artista, en orden de creación. Cada obra es dueña de su `MatrizDispersa`.

| Operación | Complejidad |
| --- | --- |
| `agregarArtista` (posición ordenada) | O(m) |
| `buscarArtista` | O(m) |
| `eliminarArtista` (libera obras y lienzos) | O(m + k · p) |
| `agregarObra` (al final, con `ultimaObra`) | O(m), más la carga del JSON si se importa |
| `buscarObra`, `cambiarEstado`, `eliminarObra` | O(N) |
| `recorrerObras` (todas o por estado) | O(N) |
| `NodoArtista::contarObras(estado)` | O(k) |

El id de obra es un entero autoincremental (`ART-001`, `ART-002`, ...) y no se reutiliza aunque se eliminen obras. `cambiarEstado` solo permite Borrador → En Revisión → Aceptado o Rechazado.

### 4.3 Matriz Dispersa ortogonal (`MatrizDispersa`)

Representa el lienzo de una obra. Solo existen en memoria los píxeles pintados. Cada `NodoCelda` (fila, columna, color) se enlaza arriba, abajo, izquierda y derecha. Las filas y columnas con al menos un píxel tienen un `NodoCabecera`; ambas listas de cabeceras están ordenadas y son dobles.

| Operación | Cómo funciona | Complejidad |
| --- | --- | --- |
| `insertar(fila, columna, color)` | Busca o crea las cabeceras y enlaza el nodo en su fila y su columna; si la celda ya existe solo cambia el color | O(f + c) |
| `buscar`, `obtenerColor` | Busca la cabecera de fila y avanza por la fila | O(f + c) |
| `eliminar` | Desenlaza el nodo; si su fila o columna queda vacía, borra la cabecera | O(f + c) |
| `cargarDesdeJson` | Aplica las capas en orden de `id_capa`; la última gana. Carga primero en una matriz temporal: si el JSON falla, el lienzo queda igual | O(p · (f + c)) |
| `exportarJson` | Recorre fila por fila y escribe una sola capa | O(p + f) |
| `generarDot` | Dibuja la cuadrícula completa, incluidas las celdas vacías | O(alto × ancho) |

Los colores se validan como `#RRGGBB` o `#RGB` y se guardan en mayúsculas. Las celdas vacías solo existen en el DOT, nunca en memoria.

### 4.4 Árbol AVL de la bitácora (`ArbolAVL`)

Historial de **todas las obras evaluadas**, aceptadas y rechazadas, ordenado por id de obra. Cada nodo guarda una **copia** de los datos de la obra (id, nombre, estado, artista y orden de evaluación), su altura y sus hijos.

Factor de equilibrio: **FE = altura(derecho) − altura(izquierdo)**. Después de cada inserción, al regresar hacia la raíz, se recalcula la altura y se rota si |FE| > 1:

| Caso | FE del nodo | FE del hijo | Rotación |
| --- | --- | --- | --- |
| Izquierda-izquierda | −2 | ≤ 0 (izq.) | Simple a la derecha |
| Derecha-derecha | +2 | ≥ 0 (der.) | Simple a la izquierda |
| Izquierda-derecha | −2 | > 0 (izq.) | Izquierda al hijo, luego derecha al nodo |
| Derecha-izquierda | +2 | < 0 (der.) | Derecha al hijo, luego izquierda al nodo |

| Operación | Complejidad |
| --- | --- |
| `insertar` / `registrarEvaluacion` | O(log N) |
| `buscar` | O(log N) |
| `altura` (se lee de la raíz) | O(1) |
| Recorridos | O(N) |

La bitácora no tiene eliminación individual. El árbol cuenta cuántas veces se aplicó cada rotación (`ConteoRotaciones`) y lo muestra en el reporte.

### 4.5 Estructuras de apoyo

| Estructura | Uso |
| --- | --- |
| `GestorSesiones` | Lista simple de `NodoSesion {token, idUsuario}`. Token aleatorio de 32 hexadecimales (128 bits). Búsqueda O(s) para *s* sesiones |
| `ContadorInstancias<T>` | Plantilla de la que heredan todos los nodos para contarlos. Las pruebas comparan los nodos vivos antes y después de cada eliminación para detectar fugas |

## 5. Reglas del sistema

`SistemaPixelCanvas` es la única clase que conoce las cuatro estructuras. Cada operación recibe el id de quien la pide y valida su rol.

```mermaid
stateDiagram-v2
    [*] --> Borrador: crear o importar
    Borrador --> EnRevision: el artista envía (lienzo no vacío)
    EnRevision --> Aceptado: el administrador acepta
    EnRevision --> Rechazado: el administrador rechaza
    Aceptado --> [*]: copia al AVL, suma al semáforo
    Rechazado --> [*]: copia al AVL
```

- Solo el dueño edita, envía o elimina una obra, y solo mientras está en Borrador.
- Solo el administrador evalúa, y solo obras En Revisión. Una obra no se evalúa dos veces.
- Al eliminar un artista se borran su nodo del BST, su cartera completa y sus sesiones; la bitácora conserva sus obras evaluadas.
- Los correos se guardan en minúsculas y sin espacios; el login no distingue mayúsculas en el correo.
- Si una operación falla, lanza `ErrorSistema` con un tipo y las estructuras quedan como estaban.

## 6. API REST

Todas las respuestas son JSON. Las rutas protegidas exigen `Authorization: Bearer <token>`. Los errores tienen la forma `{ "error": "mensaje", "tipo": "CLAVE" }`:

| Tipo | Código HTTP |
| --- | --- |
| `DATOS_INVALIDOS` | 400 |
| `CREDENCIALES_INVALIDAS`, `SIN_SESION` | 401 |
| `SIN_PERMISO` | 403 |
| `NO_ENCONTRADO` | 404 |
| `CONFLICTO` | 409 |

| Método | Ruta | Rol | Cuerpo o parámetros | Estructura |
| --- | --- | --- | --- | --- |
| GET | `/api/salud` | Público | | |
| POST | `/api/auth/login` | Público | `{correo, contrasena}` → `{token, usuario}` | BST |
| POST | `/api/auth/registro` | Público | `{nombre, correo, contrasena}` → 201 | BST + Lista |
| GET | `/api/auth/sesion` | Cualquiera | | |
| POST | `/api/auth/logout` | Cualquiera | | Sesiones |
| PUT | `/api/cuenta` | Cualquiera | `{nombre?, correo?, contrasena?}` | BST |
| GET | `/api/usuarios` | Admin | Inorden con semáforo | BST |
| GET | `/api/usuarios/buscar` | Admin | `?id=` o `?correo=` | BST |
| GET | `/api/usuarios/:id` | Admin | | BST |
| POST | `/api/usuarios` | Admin | `{id?, nombre, correo, contrasena}` | BST + Lista |
| POST | `/api/usuarios/carga-masiva` | Admin | Arreglo JSON de usuarios | BST + Lista |
| DELETE | `/api/usuarios/:id` | Admin | | BST + Lista |
| GET | `/api/artistas/:id/obras` | Dueño o admin | | Lista |
| POST | `/api/artistas/:id/obras` | Dueño | `{nombre, lienzo?, filas?, columnas?}` → 201 | Lista + Matriz |
| GET | `/api/obras` | Admin | `?estado=EN_REVISION` (opcional) | Lista |
| GET | `/api/obras/:id` | Dueño o admin | Detalle con lienzo en capas | Lista + Matriz |
| DELETE | `/api/obras/:id` | Dueño (borrador) | | Lista |
| PUT | `/api/obras/:id/pixeles` | Dueño (borrador) | Arreglo de capas | Matriz |
| POST | `/api/obras/:id/pixel` | Dueño (borrador) | `{fila, columna, color}` | Matriz |
| DELETE | `/api/obras/:id/pixel` | Dueño (borrador) | `?fila=&columna=` | Matriz |
| POST | `/api/obras/:id/enviar` | Dueño (borrador) | | Lista |
| GET | `/api/obras/:id/exportar` | Dueño o admin | Descarga `ART-xxx.json` | Matriz |
| POST | `/api/obras/:id/evaluar` | Admin | `{decision: "ACEPTADO" \| "RECHAZADO"}` | Lista + AVL |
| GET | `/api/reportes/bst` | Admin | `?formato=json` (opcional) | BST |
| GET | `/api/reportes/avl` | Admin | | AVL |
| GET | `/api/reportes/lista` | Admin | | Lista |
| GET | `/api/reportes/matriz/:idObra` | Dueño o admin | | Matriz |
| GET | `/api/recorridos/:estructura/:tipo` | Admin | `bst` o `avl`; `pre`, `in` o `post` | BST / AVL |

Ejemplos listos para ejecutar: `pixel-canvas-pro-backend/peticiones/pixel-canvas-pro.http`.

## 7. Reportes Graphviz

1. La estructura genera su texto DOT con `generarDot()`, recorriendo sus nodos reales.
2. `GeneradorGraphviz` lo escribe en `pixel-canvas-pro-backend/reportes/<nombre>.dot` y ejecuta `dot -Tsvg`.
3. La API devuelve el SVG (o, con `?formato=json`, el SVG y las rutas de ambos archivos) y el frontend lo muestra.

| Reporte | Detalle del dibujo |
| --- | --- |
| BST | Cada nodo con id, nombre, correo y obras aprobadas; relleno con el color del semáforo |
| AVL | Código, nombre, estado y FE; verde si fue aceptada y rojo si fue rechazada |
| Lista de Listas | Artistas en horizontal con flechas en ambos sentidos y el cierre circular; las obras en vertical debajo |
| Matriz Dispersa | Raíz, cabeceras de filas y columnas, y todas las celdas: pintadas con su color y vacías en blanco |

## 8. Frontend

Angular 21 con componentes *standalone* y señales.

| Carpeta | Contenido |
| --- | --- |
| `core/servicios` | `AuthService`, `UsuariosService`, `ObrasService`, `ReportesService` (una función por ruta de la API) |
| `core/interceptores` | `token` agrega el Bearer; `errores` convierte `{error, tipo}` en `ErrorApi` |
| `core/guards` | `artistaGuard`, `adminGuard`, `invitadoGuard` y un guard de cambios sin guardar del editor |
| `paginas/login` | Inicio de sesión y registro |
| `paginas/artista` | Galería, nueva obra, editor (canvas, deshacer y rehacer por trazo) y cuenta |
| `paginas/admin` | Resumen, gestión de obras, gestión de usuarios, reportes y recorridos |
| `compartido` | Visor de SVG, insignias de estado y semáforo, miniaturas de lienzo, avisos y confirmaciones |

El token se guarda en `localStorage`; al recargar, `GET /api/auth/sesion` recupera al usuario.

## 9. Pruebas

| Conjunto | Cómo ejecutarlo | Resultado |
| --- | --- | --- |
| Backend (todas las fases) | Ejecutar `pruebas_backend` en CLion | 641 verificaciones, sin fugas con AddressSanitizer y LeakSanitizer |
| Frontend | `npm test -- --watch=false` | 40 pruebas con Vitest |

`PruebasIntegrales.cpp` recorre el flujo completo por HTTP con los datos de `datos-prueba/`: carga masiva con rechazos, los tres colores del semáforo, las cuatro rotaciones del AVL, la exportación, los cuatro reportes y la eliminación de un artista con dos hijos en el BST. Al terminar quedan 0 nodos vivos.

## 10. Decisiones de diseño

| Decisión | Motivo |
| --- | --- |
| Interfaz web (Angular) sobre una API REST en C++ | Separa la lógica de las estructuras de la interfaz; confirmado con el auxiliar |
| Punteros propios, sin STL en las estructuras | Lo pide el enunciado; la STL solo se usa para cadenas y funciones auxiliares |
| `Usuario::cartera` apunta al `NodoArtista` | El semáforo cuenta las obras sin buscar al artista en la lista |
| Al eliminar con dos hijos se mueve el nodo del sucesor, no sus datos | Los punteros a otros usuarios siguen siendo válidos |
| El AVL guarda una copia de la obra y también las rechazadas | La bitácora sobrevive aunque se elimine al artista; el reporte distingue aceptadas en verde y rechazadas en rojo |
| El id de obra nunca se reutiliza | Evita que un id ya registrado en el AVL se repita |
| Celdas vacías solo en el DOT | La matriz sigue siendo dispersa y el reporte muestra la cuadrícula completa |
| Carga de JSON en una matriz temporal | Un archivo con errores no deja el lienzo a medias |
| Errores con tipo (`ErrorSistema`) | La API traduce el tipo a un código HTTP sin interpretar el texto |
| Un solo mutex en el servidor | cpp-httplib atiende cada petición en un hilo y las estructuras no son seguras entre hilos |
| Las sesiones guardan el id del usuario, no un puntero | Una sesión olvidada nunca apunta a memoria liberada; se cierran al eliminar al usuario |
| Mismo mensaje para correo o contraseña incorrectos | No revela qué correos existen |
| `ContadorInstancias` en cada nodo | Permite probar automáticamente que no hay fugas de memoria |

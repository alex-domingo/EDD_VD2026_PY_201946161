# Manual técnico: PixelCanvas Pro (Fase 2)

PixelCanvas Pro es una aplicación web con un backend en C++20 que expone una API REST y un frontend en Angular 21 que la consume. El backend guarda todo en memoria con siete estructuras propias y dibuja cada una con Graphviz. La Fase 1 aportó el BST, la Lista de Listas, la Matriz Dispersa y el AVL; la Fase 2 agrega la Tabla Hash, el Árbol B y el Grafo Dirigido con Dijkstra.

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
    C --> D["ArbolBST<br/>artistas"]
    C --> E["ListaDeListas<br/>carteras"]
    C --> F["ArbolAVL<br/>bitácora"]
    C --> T["TablaHash<br/>clientes"]
    C --> M["ArbolB<br/>Marketplace"]
    C --> R["GrafoDirigido<br/>red vial y Dijkstra"]
    C --> K["ListaCompras<br/>compras y rutas"]
    E --> G["MatrizDispersa<br/>un lienzo por obra"]
    D -. "Usuario::cartera" .-> E
    M -. "apunta a la obra" .-> E
    C --> H["GeneradorGraphviz<br/>.dot → dot -Tsvg"]
```

Cada capa tiene una sola responsabilidad:

| Capa | Clase | Responsabilidad |
| --- | --- | --- |
| HTTP | `ServidorApi`, `GestorSesiones` | Rutas, CORS, tokens y traducción de errores a códigos HTTP |
| Negocio | `SistemaPixelCanvas` | Permisos por rol, ciclo de vida de la obra y coordinación de todas las estructuras |
| Datos | `ArbolBST`, `ListaDeListas`, `MatrizDispersa`, `ArbolAVL`, `TablaHash`, `ArbolB`, `GrafoDirigido`, `ListaCompras` | Almacenamiento en memoria con punteros propios |
| Reportes | `GeneradorGraphviz` | Escribe el `.dot` y ejecuta `dot -Tsvg` |

## 2. Requisitos e instalación

| Herramienta | Versión usada | Para qué |
| --- | --- | --- |
| CLion con MinGW | GCC 15.2 | Compilar el backend (C++20) |
| CMake | 3.20 o mayor | Configurar el proyecto |
| Graphviz | `dot` en el PATH | Generar los reportes |
| Node.js | 20.19+ o 22.12+ | Ejecutar Angular 21 |

Bibliotecas externas, incluidas en `third_party/`: `httplib.h` (servidor HTTP) y `json.hpp` (nlohmann/json). Solo se usan para red y JSON; ninguna estructura de datos depende de ellas.

**Backend.** Abrir `EDD_Fase2/pixel-canvas-pro-backend` en CLion. El `CMakeLists.txt` genera tres objetivos:

| Objetivo | Tipo | Contenido |
| --- | --- | --- |
| `pixel_canvas_nucleo` | Biblioteca estática | Todo `src/` menos `main.cpp` |
| `pixel_canvas_pro_backend` | Ejecutable | El servidor en `127.0.0.1:8080`. Con `--datos-prueba [carpeta]` precarga el escenario de `EDD_Fase2/datos-prueba` |
| `pruebas_backend` | Ejecutable | Las pruebas de todas las fases |

En Windows se enlaza `ws2_32` y se define `_WIN32_WINNT=0x0A00`. Con MinGW se agrega `-Wa,-mbig-obj` porque `httplib.h` genera demasiadas secciones en Debug.

**Frontend.** En `EDD_Fase2/pixel-canvas-pro-frontend`: `npm install` y `npm start`. `proxy.conf.json` reenvía `/api` a `localhost:8080`.

## 3. Organización del código

```
EDD_Fase2/
├── datos-prueba/                 Usuarios, clientes, rutas, lienzos y escenario para la calificación
├── documentación/                Estos manuales y sus capturas
├── pixel-canvas-pro-backend/
│   ├── include/  y  src/
│   │   ├── modelos/              Pixel, Obra (estado y situación comercial), Usuario, Cliente, Rol, Publicacion, Compra
│   │   ├── estructuras/          MatrizDispersa, ListaDeListas, ArbolBST, ArbolAVL, TablaHash, ArbolB,
│   │   │                         GrafoDirigido, RutaMinima, ListaCompras, Recorrido, ContadorInstancias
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

Notación de complejidad: *n* artistas y administrador, *h* altura del BST, *m* artistas, *N* obras en total, *k* obras de un artista, *f* y *c* filas y columnas con píxeles, *p* píxeles, *V* departamentos y *E* rutas.

```mermaid
flowchart TB
    U["NodoUsuario (BST)<br/>Usuario{id, correo, rol, cartera*}"] -- "cartera" --> AR["NodoArtista<br/>(cabecera circular)"]
    AR <--> AR2["NodoArtista siguiente"]
    AR --> O1["NodoObra"] <--> O2["NodoObra"]
    O1 --> OB["Obra{id, nombre, estado}"] --> M["MatrizDispersa"]
    OB -. "copia al evaluar" .-> AV["NodoAVL<br/>{idObra, nombre, estado, altura}"]
```

### 4.1 Árbol Binario de Búsqueda de usuarios (`ArbolBST`)

Guarda a los artistas y al administrador ordenados por **id**: menores a la izquierda, mayores a la derecha. El administrador (id 0) se inserta al arrancar y no se puede eliminar. Cada artista guarda un puntero `cartera` a su nodo en la Lista de Listas.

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
| `generarDot` | Hasta 64 × 64 dibuja la cuadrícula completa, incluidas las celdas vacías; en lienzos más grandes, solo los nodos que existen | O(alto × ancho), u O(p) en los grandes |

Los colores se validan como `#RRGGBB` o `#RGB` y se guardan en mayúsculas. Las celdas vacías solo existen en el DOT, nunca en memoria.

Los archivos de unos 30 MB no se insertan píxel por píxel: se ordenan por fila y columna y cada nodo se enlaza al final de su lista, con lo que se arma la misma estructura sin recorrerla en cada inserción.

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

**Eventos (Fase 2).** Cada nodo tiene una lista simple de `NodoEvento`. Empieza con la evaluación (aprobada o rechazada) y admite un evento más: `vendida de [artista] a [comprador]` o `El admin ha eliminado la obra`. Agregarlo es buscar el nodo, O(log N): no cambia la clave, así que el árbol no rota. El reporte muestra el último evento con su color.

La bitácora no tiene eliminación individual. El árbol cuenta cuántas veces se aplicó cada rotación (`ConteoRotaciones`) y lo muestra en el reporte.

### 4.5 Tabla Hash de clientes (`TablaHash`)

Guarda a los clientes por **DPI** con encadenamiento separado: un arreglo dinámico de casillas y, en cada una, una lista enlazada de `NodoCliente`.

```
casilla = DPI mod M

  0          1      2     ...    7          8     9     10
[Mónica]  [Daniela] [ ]        [Jens]    [Rodrigo] [ ]  [Alejandra]
[Esteban]                      [Fernando]               [Carlos]
                                                        [Gabriela]
```

El dibujo es el estado de `datos-prueba/clientes.json`: N = 9, M = 11, factor de carga 0.82 y 4 colisiones.

| Operación | Cómo funciona | Complejidad |
| --- | --- | --- |
| `insertar` | Valida el DPI (13 dígitos, sin repetir), calcula la casilla y enlaza al final de su lista | O(1) promedio |
| `buscar`, `bloquear`, `desbloquear` | Va directo a la casilla y recorre solo su lista. Es lo que usa el login | O(1) promedio, O(N) en el peor caso |
| Rehash | Cuando N / M pasa de 1, M crece al primer primo que sea al menos el doble (11 → 23 → 47) y los nodos se vuelven a repartir sin copiarse | O(N + M), poco frecuente |
| `metricas` | N, M, factor de carga, colisiones, casillas ocupadas y cadena más larga | O(N + M) |
| `cargarClientesJson` | Inserta los registros válidos y reporta los demás con su motivo | O(r) promedio |

Colisiones = N menos las casillas ocupadas, es decir, los clientes que cayeron donde ya había alguien.

### 4.6 Árbol B del Marketplace (`ArbolB`)

Árbol B de **orden 5** con las obras en venta. Cada nodo tiene como máximo 4 claves y 5 hijos, y como mínimo 2 claves (la raíz puede tener 1). Todas las hojas están en el mismo nivel.

La clave es compuesta: primero el **precio en centavos** y luego el **id de la obra**, porque dos obras pueden costar lo mismo. El árbol apunta a la obra de la Lista de Listas, no la copia.

| Operación | Cómo funciona | Complejidad |
| --- | --- | --- |
| `insertar` | Baja hasta la hoja; si un nodo llega a 5 claves se divide y la mediana sube al padre | O(log n) |
| `eliminar` | Si un nodo queda con 1 clave, pide una prestada a un hermano; si ninguno puede, se fusiona con él | O(log n) |
| `buscar(precio, id)` | Baja por una sola rama | O(log n) |
| `buscarPorRango(min, max)` | Recorre en orden solo las ramas que tocan el rango | O(log n + resultados) |
| `recorrer` | Todo el catálogo de menor a mayor precio | O(n) |

Aquí *n* son las obras en venta. El reporte cuenta divisiones, préstamos y fusiones. Con los datos de prueba se ven los tres:

| Paso | Efecto en el Árbol B |
| --- | --- |
| Escenario inicial: 7 obras | 1 división: raíz con 1 clave y dos hojas |
| Valeria publica ART-006 en Q180.00 | 2.ª división: raíz con 2 claves y tres hojas |
| Jens compra ART-006 | Fusión de dos hojas |
| El administrador retira ART-002 | Préstamo entre las dos hojas |

### 4.7 Grafo Dirigido y Dijkstra (`GrafoDirigido`, `RutaMinima`)

La red vial en **listas de adyacencia**: una lista de `NodoDepartamento` y, en cada uno, la lista de `NodoRuta` que salen de él, con su distancia en metros enteros. Las rutas van en un solo sentido.

| Operación | Cómo funciona | Complejidad |
| --- | --- | --- |
| `insertarRuta` | Crea los departamentos que falten. Si la ruta ya existe, actualiza su distancia | O(V + rutas del origen) |
| `cargarRutasTxt` | Lee `origen, destino, distancia` por línea, en UTF-8 o ANSI, y reporta las líneas inválidas | O(líneas · (V + rutas del origen)) |
| `calcularRutaMinima` | Dijkstra con una tabla de distancias, visitados y anterior, un renglón por departamento | O(V² + E) |

**Dijkstra paso a paso.** El origen empieza en 0 y los demás en infinito. En cada vuelta se toma el departamento sin visitar con la menor distancia, se marca y se revisan sus rutas: si pasar por él acorta el camino a un vecino, se guarda la distancia nueva y de dónde se llegó. Al terminar, se reconstruye el camino desde el destino siguiendo el anterior. Si el destino quedó en infinito, no hay ruta: está fuera de cobertura. Por eso las distancias deben ser positivas.

Ejemplo con `datos-prueba/rutas.txt`, de Petén a Retalhuleu:

| Camino | Distancia |
| --- | --- |
| Ruta directa | 668 km |
| Petén → Alta Verapaz → Quiché → Totonicapán → Quetzaltenango → Retalhuleu | **550 km** |

El resultado es una lista enlazada de paradas con los metros acumulados. Guarda los nombres como texto, así que una compra conserva su ruta aunque después cambie la red.

### 4.8 Estructuras de apoyo

| Estructura | Uso |
| --- | --- |
| `ListaCompras` | Lista simple de `NodoCompra`, en orden de llegada, con el comprador, la obra, el precio y la ruta |
| `GestorSesiones` | Lista simple de `NodoSesion {token, rol, clave}`. La clave es el id del artista o el DPI del cliente. Token aleatorio de 32 hexadecimales (128 bits). Búsqueda O(s) para *s* sesiones |
| `ContadorInstancias<T>` | Plantilla de la que heredan todos los nodos para contarlos. Las pruebas comparan los nodos vivos antes y después de cada eliminación para detectar fugas |

## 5. Reglas del sistema

`SistemaPixelCanvas` es la única clase que conoce todas las estructuras. Cada operación recibe el id de quien la pide y valida su rol.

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
- El artista publica sus obras aceptadas una sola vez, con precio mayor que cero y un departamento de la red vial.
- Un cliente bloqueado no inicia sesión, no cotiza y no compra. Al bloquearlo se cierran sus sesiones.
- Al eliminar un artista, sus publicaciones salen del Árbol B antes de liberar la cartera. Las compras se conservan.
- Si una operación falla, lanza `ErrorSistema` con un tipo y las estructuras quedan como estaban.

**Situación comercial.** Va aparte del estado de revisión: una obra vendida sigue Aceptada y su artista no pierde el color del semáforo.

```mermaid
stateDiagram-v2
    [*] --> SinPublicar: obra aceptada
    SinPublicar --> EnVenta: el artista publica (entra al Árbol B)
    EnVenta --> Vendida: un cliente la compra
    EnVenta --> Retirada: el administrador la retira
    Vendida --> [*]: evento en el AVL
    Retirada --> [*]: evento en el AVL, no se vuelve a publicar
```

**Una compra, paso a paso.** Todo se valida antes de cambiar algo, así que una compra sin cobertura no modifica ninguna estructura.

```mermaid
sequenceDiagram
    participant C as Cliente
    participant S as SistemaPixelCanvas
    C->>S: comprar(obra, destino)
    S->>S: TablaHash: el cliente existe y está activo
    S->>S: ListaDeListas: la obra está en venta
    S->>S: GrafoDirigido: Dijkstra de origen a destino
    alt no hay ruta
        S-->>C: 409 FUERA_DE_COBERTURA
    else hay ruta
        S->>S: ArbolB: elimina la publicación
        S->>S: ArbolAVL: "vendida de X a Y"
        S->>S: ListaCompras: guarda la compra y su ruta
        S-->>C: 201 con la compra
    end
```

## 6. API REST

Las respuestas son JSON, salvo los reportes, que son SVG. Las rutas protegidas exigen `Authorization: Bearer <token>`. Los errores tienen la forma `{ "error": "mensaje", "tipo": "CLAVE" }`:

| Tipo | Código HTTP |
| --- | --- |
| `DATOS_INVALIDOS` | 400 |
| `CREDENCIALES_INVALIDAS`, `SIN_SESION`, `SESION_INVALIDA` | 401 |
| `SIN_PERMISO`, `CUENTA_BLOQUEADA` | 403 |
| `NO_ENCONTRADO` | 404 |
| `CONFLICTO`, `FUERA_DE_COBERTURA` | 409 |

| Método | Ruta | Rol | Cuerpo o parámetros | Estructura |
| --- | --- | --- | --- | --- |
| GET | `/api/salud` | Público | | |
| POST | `/api/auth/login` | Público | `{correo, contrasena}` → `{token, usuario}` | BST |
| POST | `/api/auth/registro` | Público | `{nombre, correo, contrasena}` → 201 | BST + Lista |
| GET | `/api/auth/sesion` | Cualquiera | | |
| POST | `/api/auth/logout` | Cualquiera | | Sesiones |
| PUT | `/api/cuenta` | Artista o admin | `{nombre?, correo?, contrasena?}` | BST |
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

Rutas de la Fase 2:

| Método | Ruta | Rol | Cuerpo o parámetros | Estructura |
| --- | --- | --- | --- | --- |
| POST | `/api/auth/login-cliente` | Público | `{dpi, contrasena}` → `{token, usuario}` | Tabla Hash |
| GET | `/api/clientes` | Admin | Clientes con su casilla | Tabla Hash |
| GET | `/api/clientes/metricas` | Admin | Factor de carga, colisiones y distribución | Tabla Hash |
| POST | `/api/clientes/carga-masiva` | Admin | `[{dpi, nombre, password}]` | Tabla Hash |
| POST | `/api/clientes/:dpi/bloquear` | Admin | Cierra las sesiones del cliente | Tabla Hash |
| POST | `/api/clientes/:dpi/desbloquear` | Admin | | Tabla Hash |
| GET | `/api/departamentos` | Cualquiera | | Grafo |
| POST | `/api/rutas/carga-masiva` | Admin | El `.txt`, con `origen, destino, distancia` por línea | Grafo |
| POST | `/api/rutas` | Admin | `{origen, destino, distancia}` en km → 201, o 200 si ya existía | Grafo |
| POST | `/api/obras/:id/publicar` | Dueño | `{precio, departamento}` | Árbol B |
| GET | `/api/marketplace` | Cualquiera | `?minimo=&maximo=` en quetzales (opcionales) | Árbol B |
| GET | `/api/marketplace/:id` | Cualquiera | Detalle con lienzo | Lista + Matriz |
| DELETE | `/api/marketplace/:id` | Admin | Retira la publicación | Árbol B + AVL |
| GET | `/api/marketplace/:id/envio` | Cliente | `?destino=` | Dijkstra |
| POST | `/api/marketplace/:id/comprar` | Cliente | `{destino}` → 201 | Hash, B, Grafo, AVL |
| GET | `/api/compras` | Cliente | Solo las suyas | Lista de compras |
| GET | `/api/reportes/arbol-b` | Admin | | Árbol B |
| GET | `/api/reportes/tabla-hash` | Admin | | Tabla Hash |
| GET | `/api/reportes/red-vial` | Admin | | Grafo |
| GET | `/api/reportes/compra/:idCompra` | Quien compró | Red vial con la ruta resaltada | Grafo |

Ejemplos listos para ejecutar: `pixel-canvas-pro-backend/peticiones/pixel-canvas-pro.http`.

## 7. Reportes Graphviz

1. La estructura genera su texto DOT con `generarDot()`, recorriendo sus nodos reales.
2. `GeneradorGraphviz` lo escribe en `pixel-canvas-pro-backend/reportes/<nombre>.dot` y ejecuta `dot -Tsvg`.
3. La API devuelve el SVG (o, con `?formato=json`, el SVG y las rutas de ambos archivos) y el frontend lo muestra.

| Reporte | Detalle del dibujo |
| --- | --- |
| BST | Cada nodo con id, nombre, correo y obras aprobadas; relleno con el color del semáforo |
| AVL | Código, nombre, estado, FE y último evento; verde aceptada, rojo rechazada, azul vendida y gris retirada por el administrador |
| Lista de Listas | Artistas en horizontal con flechas en ambos sentidos y el cierre circular; las obras en vertical debajo |
| Matriz Dispersa | Raíz, cabeceras de filas y columnas, y todas las celdas: pintadas con su color y vacías en blanco |
| Tabla Hash | Casillas numeradas en fila y su cadena hacia abajo; N, M y factor de carga en el título; cuentas bloqueadas en rojo |
| Árbol B | Id, obra y precio en cada clave, con los punteros P0 a P4; divisiones, préstamos y fusiones en el título |
| Grafo Dirigido | Todos los departamentos con las distancias en km |
| Ruta de una compra | La misma red en gris con el camino de Dijkstra resaltado: verde el origen y naranja el destino |

## 8. Frontend

Angular 21 con componentes *standalone* y señales.

| Carpeta | Contenido |
| --- | --- |
| `core/servicios` | `AuthService`, `UsuariosService`, `ClientesService`, `ObrasService`, `MarketplaceService`, `RedVialService`, `ReportesService` (una función por ruta de la API) |
| `core/interceptores` | `token` agrega el Bearer; `errores` convierte `{error, tipo}` en `ErrorApi` |
| `core/guards` | `artistaGuard`, `clienteGuard`, `adminGuard`, `invitadoGuard` y un guard de cambios sin guardar del editor |
| `paginas/login` | Inicio de sesión de artistas y administrador, entrada de clientes con DPI y registro |
| `paginas/artista` | Galería con la ventana para publicar, nueva obra, editor (canvas, deshacer y rehacer por trazo) y cuenta |
| `paginas/marketplace` | Catálogo con filtro de precio, para clientes y artistas |
| `paginas/cliente` | Detalle con envío y compra, y Mis compras con la ruta |
| `paginas/admin` | Resumen, obras, Marketplace, usuarios, clientes, red vial, reportes y recorridos |
| `compartido` | Visor de SVG, insignias de estado y semáforo, miniaturas de lienzo, selector de departamento, avisos y confirmaciones |

El token se guarda en `localStorage`; al recargar, `GET /api/auth/sesion` recupera al usuario.

## 9. Pruebas

| Conjunto | Cómo ejecutarlo | Resultado |
| --- | --- | --- |
| Backend (todas las fases) | Ejecutar `pruebas_backend` en CLion | 1043 verificaciones, sin errores ni fugas con AddressSanitizer y UndefinedBehaviorSanitizer |
| Frontend | `npm test -- --watch=false` | 66 pruebas con Vitest |

`PruebasIntegrales.cpp` recorre el flujo de la Fase 1 por HTTP con los datos de `datos-prueba/`: carga masiva con rechazos, los tres colores del semáforo, las cuatro rotaciones del AVL, la exportación, los cuatro reportes y la eliminación de un artista con dos hijos en el BST. `PruebasIntegralesFase2.cpp` sigue con una venta completa: publicar, filtrar, cotizar, comprar, retirar y bloquear. Revisa qué cambia en cada estructura y que una compra sin cobertura no cambie nada. Al terminar todas las pruebas quedan 0 nodos vivos.

El mismo recorrido, para hacerlo a mano desde la interfaz, está en [FLUJO_DE_PRUEBA.md](../datos-prueba/FLUJO_DE_PRUEBA.md).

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
| Clientes en la Tabla Hash y artistas en el BST | Lo pide el enunciado: son dos roles distintos, y el cliente se identifica con su DPI |
| M inicial de 11 y rehash a primos | Es pequeña para que se vean las colisiones, y el rehash mantiene el O(1) promedio |
| Precios en centavos y distancias en metros, ambos enteros | Al sumar decimales aparecen errores de redondeo |
| Clave compuesta (precio, id) en el Árbol B | Permite dos obras con el mismo precio y encontrar cualquiera de las dos |
| Situación comercial aparte del estado de revisión | Vender una obra no le quita puntos al semáforo del artista |
| Un nodo del AVL por obra, con lista de eventos | El árbol se ordena por id de obra y no admite repetidos |
| Los departamentos se comparan sin tildes ni mayúsculas | "Petén" y "peten" deben ser el mismo nodo |
| Rutas en un solo sentido | El enunciado pide un grafo dirigido; la vuelta se registra aparte |
| Mismo origen y destino cuenta como cubierto, con 0 km | No hace falta recorrer ninguna ruta |
| Una obra retirada no se vuelve a publicar | El retiro del administrador es definitivo, igual que un rechazo |

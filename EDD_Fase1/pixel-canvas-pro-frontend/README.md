# PixelCanvas Pro: frontend

Interfaz web en Angular 21 que consume la API REST del backend en C++ (`../pixel-canvas-pro-backend`).

## Cómo levantarlo

1. Ejecutamos el backend desde CLion (objetivo `pixel_canvas_pro_backend`); queda escuchando en `http://localhost:8080`.
2. En esta carpeta: `npm install` (solo la primera vez) y luego `npm start` (`ng serve`).
3. Abrimos `http://localhost:4200`. El administrador entra con `pixeladmin@pixelart.org` / `VD2026`.

`ng serve` usa `proxy.conf.json` para mandar todo lo que empieza por `/api` al backend, así que los
servicios usan rutas relativas y no dependemos de CORS durante el desarrollo.

## Pruebas

`npm test -- --watch=false` corre las 40 pruebas unitarias con Vitest (sesión, interceptores, guards, utilidades y pantallas).

## Estructura

```
src/app/
  core/
    configuracion.ts      URL de la API y clave de la sesión en localStorage
    modelos/              Interfaces iguales al JSON de la API (Usuario, Obra, Lienzo, Bitácora, reportes, errores)
    servicios/            AuthService, UsuariosService, ObrasService, ReportesService
    interceptores/        token (Authorization: Bearer) y errores ({ error, tipo } -> ErrorApi)
    guards/               artistaGuard, adminGuard e invitadoGuard
  layout/                 Diseño común: barra superior, menú lateral por rol y estado de la API
  compartido/             Visor de SVG de Graphviz, insignias de semáforo y estado, utilidades
  paginas/                Login/registro, pantallas del artista, panel del administrador y 404
```

Las pantallas de cada rol y su uso están en `../documentación/manual-usuario.md`; la arquitectura
y la API, en `../documentación/manual-tecnico.md`.

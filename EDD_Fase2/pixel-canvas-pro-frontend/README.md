# PixelCanvas Pro: frontend

Interfaz web en Angular 21 que consume la API REST del backend en C++ (`../pixel-canvas-pro-backend`).

## Cómo levantarlo

1. Ejecutamos el backend desde CLion (objetivo `pixel_canvas_pro_backend`); queda escuchando en `http://localhost:8080`.
2. En esta carpeta: `npm install` (solo la primera vez) y luego `npm start` (`ng serve`).
3. Abrimos `http://localhost:4200`. El administrador entra con `pixeladmin@pixelart.org` / `VD2026`.
   Los clientes entran por "Soy cliente" con su DPI, después de que el administrador los carga.

`ng serve` usa `proxy.conf.json` para mandar todo lo que empieza por `/api` al backend, así que los
servicios usan rutas relativas y no dependemos de CORS durante el desarrollo.

## Pruebas

`npm test -- --watch=false` corre las 66 pruebas unitarias con Vitest (sesión, interceptores, guards, utilidades y pantallas).

## Estructura

```
src/app/
  core/
    configuracion.ts      URL de la API y clave de la sesión en localStorage
    modelos/              Interfaces iguales al JSON de la API (Usuario, Cliente, Obra, Lienzo, Bitácora, red vial, Marketplace, reportes, errores)
    servicios/            AuthService, UsuariosService, ClientesService, ObrasService, MarketplaceService, RedVialService, ReportesService
    interceptores/        token (Authorization: Bearer) y errores ({ error, tipo } -> ErrorApi)
    guards/               artistaGuard, clienteGuard, adminGuard e invitadoGuard
  layout/                 Diseño común: barra superior, menú lateral por rol y estado de la API
  compartido/             Visor de SVG de Graphviz, insignias de semáforo y estado, zona para subir archivos, selector de departamento, utilidades
  paginas/                Login/registro, pantallas del artista, del cliente y del administrador, catálogo del Marketplace y 404
```

Los manuales están en [`../documentación/`](../documentación/): el [de usuario](../documentación/manual-usuario.md), con
capturas de cada pantalla, y el [técnico](../documentación/manual-tecnico.md).

import { inject } from '@angular/core';
import { Routes } from '@angular/router';

import { adminGuard, artistaGuard, invitadoGuard } from './core/guards/auth.guards';
import { AuthService } from './core/servicios/auth.service';
import { LayoutPanel } from './layout/layout-panel/layout-panel';

// Cargamos cada pantalla bajo demanda (loadComponent) para que el login cargue rápido.
const pendiente = () =>
  import('./compartido/pagina-pendiente/pagina-pendiente').then((m) => m.PaginaPendiente);

export const routes: Routes = [
  // "/" lleva al panel del rol que tiene la sesión, o al login si no hay sesión.
  { path: '', pathMatch: 'full', redirectTo: () => inject(AuthService).rutaInicio() },

  {
    path: 'login',
    title: 'Iniciar sesión · PixelCanvas Pro',
    canActivate: [invitadoGuard],
    loadComponent: () => import('./paginas/login/login').then((m) => m.Login),
  },

  // Panel del artista (4.5.2). Las pantallas se completan en la Fase 9.
  {
    path: 'artista',
    component: LayoutPanel,
    canActivate: [artistaGuard],
    children: [
      { path: '', pathMatch: 'full', redirectTo: 'galeria' },
      {
        path: 'galeria',
        title: 'Mi galería · PixelCanvas Pro',
        loadComponent: pendiente,
        data: {
          titulo: 'Mi galería',
          fase: 9,
          descripcion: 'Tarjetas con cada obra, su estado y el botón "Generar Gráfico" de su lienzo.',
        },
      },
      {
        path: 'nueva-obra',
        title: 'Nueva obra · PixelCanvas Pro',
        loadComponent: pendiente,
        data: { titulo: 'Nueva obra', fase: 9, descripcion: 'Nombre de la obra e importación opcional del lienzo JSON.' },
      },
      {
        path: 'obras/:id',
        title: 'Editor de lienzo · PixelCanvas Pro',
        loadComponent: pendiente,
        data: {
          titulo: 'Editor de lienzo',
          fase: 9,
          descripcion: 'Cuadrícula para pintar y borrar píxeles, guardar, exportar y enviar a revisión.',
        },
      },
      {
        path: 'cuenta',
        title: 'Mi cuenta · PixelCanvas Pro',
        loadComponent: pendiente,
        data: { titulo: 'Mi cuenta', fase: 9, descripcion: 'Actualizar nombre, correo y contraseña.' },
      },
    ],
  },

  // Panel del administrador (4.5.3). Los cuatro módulos se completan en la Fase 10.
  {
    path: 'admin',
    component: LayoutPanel,
    canActivate: [adminGuard],
    children: [
      { path: '', pathMatch: 'full', redirectTo: 'resumen' },
      {
        path: 'resumen',
        title: 'Resumen · PixelCanvas Pro',
        loadComponent: () => import('./paginas/admin/resumen/resumen').then((m) => m.Resumen),
      },
      {
        path: 'obras',
        title: 'Gestión de obras · PixelCanvas Pro',
        loadComponent: pendiente,
        data: {
          titulo: 'Gestión de obras',
          fase: 10,
          descripcion: 'Obras en revisión con los botones Aceptar y Rechazar; cada evaluación entra al AVL.',
        },
      },
      {
        path: 'usuarios',
        title: 'Gestión de usuarios · PixelCanvas Pro',
        loadComponent: pendiente,
        data: {
          titulo: 'Gestión de usuarios',
          fase: 10,
          descripcion: 'Buscar, registrar manualmente, carga masiva desde JSON y eliminar usuarios del BST.',
        },
      },
      {
        path: 'reportes',
        title: 'Reportes · PixelCanvas Pro',
        loadComponent: pendiente,
        data: {
          titulo: 'Reportes',
          fase: 10,
          descripcion: 'Inventario de Arte, Árbol de Artistas y Bitácora de Arte generados con Graphviz.',
        },
      },
      {
        path: 'recorridos',
        title: 'Recorridos · PixelCanvas Pro',
        loadComponent: pendiente,
        data: {
          titulo: 'Recorridos',
          fase: 10,
          descripcion: 'Preorden, inorden y postorden del BST de usuarios y del AVL de la bitácora.',
        },
      },
    ],
  },

  {
    path: '**',
    title: 'Página no encontrada · PixelCanvas Pro',
    loadComponent: () => import('./paginas/no-encontrada/no-encontrada').then((m) => m.NoEncontrada),
  },
];

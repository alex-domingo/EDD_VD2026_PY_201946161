import { inject } from '@angular/core';
import { Routes } from '@angular/router';

import { adminGuard, artistaGuard, invitadoGuard } from './core/guards/auth.guards';
import { cambiosGuard } from './core/guards/cambios.guard';
import { AuthService } from './core/servicios/auth.service';
import { LayoutPanel } from './layout/layout-panel/layout-panel';

// Cargamos cada pantalla bajo demanda (loadComponent) para que el login cargue rápido.
export const routes: Routes = [
  // "/" lleva al panel del rol que tiene la sesión, o al login si no hay sesión.
  { path: '', pathMatch: 'full', redirectTo: () => inject(AuthService).rutaInicio() },

  {
    path: 'login',
    title: 'Iniciar sesión · PixelCanvas Pro',
    canActivate: [invitadoGuard],
    loadComponent: () => import('./paginas/login/login').then((m) => m.Login),
  },

  // Panel del artista (4.5.2): galería, nueva obra, editor de lienzo y cuenta.
  {
    path: 'artista',
    component: LayoutPanel,
    canActivate: [artistaGuard],
    children: [
      { path: '', pathMatch: 'full', redirectTo: 'galeria' },
      {
        path: 'galeria',
        title: 'Mi galería · PixelCanvas Pro',
        loadComponent: () => import('./paginas/artista/galeria/galeria').then((m) => m.Galeria),
      },
      {
        path: 'nueva-obra',
        title: 'Nueva obra · PixelCanvas Pro',
        loadComponent: () => import('./paginas/artista/nueva-obra/nueva-obra').then((m) => m.NuevaObra),
      },
      {
        path: 'obras/:id',
        title: 'Editor de lienzo · PixelCanvas Pro',
        loadComponent: () => import('./paginas/artista/editor/editor').then((m) => m.Editor),
        // Si el lienzo tiene cambios sin guardar, preguntamos antes de salir.
        canDeactivate: [cambiosGuard],
      },
      {
        path: 'cuenta',
        title: 'Mi cuenta · PixelCanvas Pro',
        loadComponent: () => import('./paginas/artista/cuenta/cuenta').then((m) => m.Cuenta),
      },
    ],
  },

  // Panel del administrador (4.5.3): resumen, gestión de obras y de usuarios, reportes y recorridos.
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
        loadComponent: () => import('./paginas/admin/obras/gestion-obras').then((m) => m.GestionObras),
      },
      {
        path: 'usuarios',
        title: 'Gestión de usuarios · PixelCanvas Pro',
        loadComponent: () => import('./paginas/admin/usuarios/gestion-usuarios').then((m) => m.GestionUsuarios),
      },
      {
        path: 'reportes',
        title: 'Reportes · PixelCanvas Pro',
        loadComponent: () => import('./paginas/admin/reportes/reportes').then((m) => m.Reportes),
      },
      {
        path: 'recorridos',
        title: 'Recorridos · PixelCanvas Pro',
        loadComponent: () => import('./paginas/admin/recorridos/recorridos').then((m) => m.Recorridos),
      },
    ],
  },

  {
    path: '**',
    title: 'Página no encontrada · PixelCanvas Pro',
    loadComponent: () => import('./paginas/no-encontrada/no-encontrada').then((m) => m.NoEncontrada),
  },
];

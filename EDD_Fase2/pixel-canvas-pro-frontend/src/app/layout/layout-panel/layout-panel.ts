import { Component, computed, inject, signal } from '@angular/core';
import { RouterLink, RouterLinkActive, RouterOutlet } from '@angular/router';

import { InsigniaSemaforo } from '../../compartido/insignias/insignia-semaforo';
import { Notificaciones } from '../../compartido/notificaciones/notificaciones';
import { AuthService } from '../../core/servicios/auth.service';
import { ReportesService } from '../../core/servicios/reportes.service';
import { MENU_ADMIN, MENU_ARTISTA } from '../menus';

// Diseño común de los paneles: barra superior con el usuario, menú lateral según el rol
// y el contenido de cada pantalla en el <router-outlet>.
@Component({
  selector: 'app-layout-panel',
  imports: [RouterOutlet, RouterLink, RouterLinkActive, InsigniaSemaforo, Notificaciones],
  templateUrl: './layout-panel.html',
  styleUrl: './layout-panel.css',
})
export class LayoutPanel {
  protected readonly auth = inject(AuthService);
  private readonly reportes = inject(ReportesService);

  protected readonly menu = computed(() => (this.auth.esAdmin() ? MENU_ADMIN : MENU_ARTISTA));
  protected readonly tituloPanel = computed(() =>
    this.auth.esAdmin() ? 'Panel de supervisión' : 'Galería del artista',
  );
  protected readonly menuAbierto = signal(false);
  // null mientras preguntamos; luego true o false según responda /api/salud.
  protected readonly apiConectada = signal<boolean | null>(null);
  protected readonly graphvizDisponible = signal(true);

  constructor() {
    this.reportes.salud().subscribe({
      next: (salud) => {
        this.apiConectada.set(true);
        this.graphvizDisponible.set(salud.graphviz);
      },
      error: () => this.apiConectada.set(false),
    });
  }

  protected alternarMenu(): void {
    this.menuAbierto.update((abierto) => !abierto);
  }

  protected cerrarSesion(): void {
    this.auth.cerrarSesion();
  }
}

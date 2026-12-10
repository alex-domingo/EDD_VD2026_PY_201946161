import { Component } from '@angular/core';
import { RouterOutlet } from '@angular/router';

// Componente raíz: solo aloja las rutas. El diseño de cada panel vive en LayoutPanel.
@Component({
  selector: 'app-root',
  imports: [RouterOutlet],
  templateUrl: './app.html',
  styleUrl: './app.css',
})
export class App {}

// Descargamos un Blob como archivo creando un enlace temporal; lo usan el visor de SVG y la exportación.
export function descargarArchivo(contenido: Blob, nombre: string): void {
  const url = URL.createObjectURL(contenido);
  const enlace = document.createElement('a');
  enlace.href = url;
  enlace.download = nombre;
  enlace.click();
  // Damos un momento al navegador para empezar la descarga antes de liberar la URL.
  setTimeout(() => URL.revokeObjectURL(url), 1000);
}

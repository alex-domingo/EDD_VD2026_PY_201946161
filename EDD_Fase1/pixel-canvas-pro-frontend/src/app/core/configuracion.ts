// Configuración compartida del frontend.
// Usamos rutas relativas: en desarrollo, proxy.conf.json redirige /api al backend en localhost:8080,
// así el navegador no necesita CORS y no repetimos la dirección del servidor en cada servicio.
export const URL_API = '/api';

// Clave con la que guardamos la sesión (token + usuario) en localStorage para sobrevivir a recargas.
export const CLAVE_SESION = 'pixelcanvas.sesion';

// Pruebas del rol Cliente y de las sesiones por rol y clave (subfase 2.1).

#include <iostream>
#include <string>

#include "Pruebas.h"
#include "api/GestorSesiones.h"
#include "modelos/Cliente.h"

namespace {
    const std::string DPI = "1234567890101";

    void probarRoles(Contador &c) {
        std::cout << "\n-- Roles --\n";
        c.verificar(rolAClave(Rol::Administrador) == "ADMIN" && rolAClave(Rol::Artista) == "ARTISTA" &&
                    rolAClave(Rol::Cliente) == "CLIENTE",
                    "cada rol tiene su propia clave para el JSON");
        c.verificar(rolATexto(Rol::Cliente) == "Cliente", "el rol Cliente tiene su texto para la interfaz");
    }

    void probarModeloCliente(Contador &c) {
        std::cout << "\n-- Modelo Cliente --\n";
        const Cliente cliente(" 1234 56789 0101 ", "Jens Pablo", "sisaleedd2026");
        c.verificar(cliente.dpi == DPI, "guardamos el DPI sin espacios");
        c.verificar(cliente.nombre == "Jens Pablo" && cliente.contrasena == "sisaleedd2026",
                    "guardamos el nombre y la contraseña sin cambios");
        c.verificar(!cliente.bloqueado, "un cliente nuevo no está bloqueado");
        c.verificar(Cliente::ROL == Rol::Cliente, "el modelo Cliente tiene el rol Cliente");

        c.verificar(dpiValido(DPI) && dpiValido("0000000000001"), "aceptamos un DPI de 13 dígitos, aunque empiece en cero");
        c.verificar(!dpiValido("") && !dpiValido("123456789010") && !dpiValido("12345678901012"),
                    "rechazamos un DPI vacío, corto o largo");
        c.verificar(!dpiValido("12345678901O1") && !dpiValido("-234567890101"), "rechazamos letras y signos en el DPI");
    }

    void probarSesiones(Contador &c) {
        std::cout << "\n-- Sesiones por rol y clave --\n";
        GestorSesiones sesiones;
        const std::string tokenArtista = sesiones.crearSesion(Rol::Artista, "7");
        const std::string tokenCliente = sesiones.crearSesion(Rol::Cliente, DPI);

        const NodoSesion *artista = sesiones.buscarSesion(tokenArtista);
        c.verificar(artista != nullptr && artista->rol == Rol::Artista && artista->clave == "7",
                    "la sesión de un artista guarda su rol y su id");
        const NodoSesion *cliente = sesiones.buscarSesion(tokenCliente);
        c.verificar(cliente != nullptr && cliente->rol == Rol::Cliente && cliente->clave == DPI,
                    "la sesión de un cliente guarda su DPI completo de 13 dígitos");
        c.verificar(sesiones.buscarSesion("no-existe") == nullptr && sesiones.buscarSesion("") == nullptr,
                    "un token inventado o vacío no tiene sesión");

        // La misma clave con otro rol es otra cuenta.
        const std::string tokenMismaClave = sesiones.crearSesion(Rol::Cliente, "7");
        sesiones.crearSesion(Rol::Artista, "7");
        c.verificar(sesiones.cerrarSesionesDe(Rol::Artista, "7") == 2,
                    "cerramos todas las sesiones de una cuenta");
        c.verificar(sesiones.buscarSesion(tokenArtista) == nullptr && sesiones.buscarSesion(tokenMismaClave) != nullptr,
                    "cerrar las del artista 7 no toca al cliente con clave 7");
        c.verificar(sesiones.cantidad() == 2, "quedan abiertas solo las dos sesiones de clientes");
    }
}

void probarClientesYSesiones(Contador &contador) {
    std::cout << "\n===== Rol Cliente y sesiones =====\n";
    probarRoles(contador);
    probarModeloCliente(contador);
    probarSesiones(contador);
}

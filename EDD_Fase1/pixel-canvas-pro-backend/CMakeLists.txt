# Pedimos 3.20 como mínimo para que el proyecto también configure con CMake más antiguos que el de CLion.
cmake_minimum_required(VERSION 3.20)
project(pixel_canvas_pro_backend LANGUAGES CXX)

# Usamos C++20 sin extensiones del compilador para mantener el código portable.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Recolectamos todos los .cpp de src/ (incluidas sus subcarpetas).
# CONFIGURE_DEPENDS hace que CMake detecte los archivos nuevos que agreguemos en las siguientes fases.
file(GLOB_RECURSE FUENTES_BACKEND CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_executable(pixel_canvas_pro_backend ${FUENTES_BACKEND})

# Nuestros encabezados viven en include/; las bibliotecas externas (httplib.h y json.hpp)
# en third_party/. Marcamos third_party como SYSTEM para no ver sus advertencias.
target_include_directories(pixel_canvas_pro_backend PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_include_directories(pixel_canvas_pro_backend SYSTEM PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/third_party")

# cpp-httplib levanta un hilo por conexión, así que enlazamos la biblioteca de hilos.
find_package(Threads REQUIRED)
target_link_libraries(pixel_canvas_pro_backend PRIVATE Threads::Threads)

if (WIN32)
    # cpp-httplib exige Windows 10 o superior: 0x0A00 es el valor de _WIN32_WINNT para Windows 10.
    target_compile_definitions(pixel_canvas_pro_backend PRIVATE _WIN32_WINNT=0x0A00)
    # Enlazamos Winsock 2, que es la API de sockets de Windows.
    target_link_libraries(pixel_canvas_pro_backend PRIVATE ws2_32)
endif ()

if (MINGW)
    # httplib.h es muy grande; en Debug el ensamblador de MinGW puede fallar con
    # "too many sections", así que permitimos objetos grandes.
    target_compile_options(pixel_canvas_pro_backend PRIVATE -Wa,-mbig-obj)
endif ()

if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(pixel_canvas_pro_backend PRIVATE -Wall -Wextra)
endif ()

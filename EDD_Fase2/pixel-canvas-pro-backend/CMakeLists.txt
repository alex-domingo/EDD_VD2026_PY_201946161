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
# Sacamos main.cpp: todo lo demás va a una biblioteca que comparten el servidor y las pruebas.
list(FILTER FUENTES_BACKEND EXCLUDE REGEX ".*/src/main\\.cpp$")

# Aplicamos las mismas opciones de compilación a cada objetivo.
function(configurar_objetivo objetivo)
    if (MINGW)
        # httplib.h es muy grande; en Debug el ensamblador de MinGW puede fallar con
        # "too many sections", así que permitimos objetos grandes.
        target_compile_options(${objetivo} PRIVATE -Wa,-mbig-obj)
    endif ()
    if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${objetivo} PRIVATE -Wall -Wextra)
    endif ()
endfunction()

# ---------------------------------------------------------------------------------------------
# Núcleo: estructuras, Graphviz y API (todo menos main.cpp)
# ---------------------------------------------------------------------------------------------
add_library(pixel_canvas_nucleo STATIC ${FUENTES_BACKEND})
configurar_objetivo(pixel_canvas_nucleo)

# Nuestros encabezados viven en include/; las bibliotecas externas (httplib.h y json.hpp)
# en third_party/. Marcamos third_party como SYSTEM para no ver sus advertencias.
# Son PUBLIC para que los ejecutables que enlazan el núcleo también los vean.
target_include_directories(pixel_canvas_nucleo PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_include_directories(pixel_canvas_nucleo SYSTEM PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/third_party")

# Guardamos los reportes (.dot, .svg y .json) siempre en <backend>/reportes, sin importar
# desde qué carpeta ejecute CLion el programa. La carpeta está ignorada por git.
target_compile_definitions(pixel_canvas_nucleo PUBLIC
        PIXEL_CANVAS_DIRECTORIO_REPORTES="${CMAKE_CURRENT_SOURCE_DIR}/reportes")

# Los datos de prueba (Fase 11) viven en EDD_Fase2/datos-prueba, junto al backend y al frontend.
# Los usan las pruebas integrales y el servidor cuando lo iniciamos con --datos-prueba.
target_compile_definitions(pixel_canvas_nucleo PUBLIC
        PIXEL_CANVAS_DIRECTORIO_DATOS_PRUEBA="${CMAKE_CURRENT_SOURCE_DIR}/../datos-prueba")

# cpp-httplib levanta un hilo por conexión, así que enlazamos la biblioteca de hilos.
find_package(Threads REQUIRED)
target_link_libraries(pixel_canvas_nucleo PUBLIC Threads::Threads)

if (WIN32)
    # cpp-httplib exige Windows 10 o superior: 0x0A00 es el valor de _WIN32_WINNT para Windows 10.
    target_compile_definitions(pixel_canvas_nucleo PUBLIC _WIN32_WINNT=0x0A00)
    # Enlazamos Winsock 2, que es la API de sockets de Windows.
    target_link_libraries(pixel_canvas_nucleo PUBLIC ws2_32)
endif ()

# ---------------------------------------------------------------------------------------------
# Servidor: el ejecutable que levanta la API REST
# ---------------------------------------------------------------------------------------------
add_executable(pixel_canvas_pro_backend "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")
configurar_objetivo(pixel_canvas_pro_backend)
target_link_libraries(pixel_canvas_pro_backend PRIVATE pixel_canvas_nucleo)

# ---------------------------------------------------------------------------------------------
# Pruebas: un ejecutable aparte que ejercita las estructuras sin levantar el servidor
# ---------------------------------------------------------------------------------------------
file(GLOB_RECURSE FUENTES_PRUEBAS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/pruebas/*.cpp")
add_executable(pruebas_backend ${FUENTES_PRUEBAS})
configurar_objetivo(pruebas_backend)
target_include_directories(pruebas_backend PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/pruebas")
target_link_libraries(pruebas_backend PRIVATE pixel_canvas_nucleo)

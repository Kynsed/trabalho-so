# =============================================================================
#  Páreo Concorrente — SSC0140 Sistemas Operacionais I (ICMC/USP)
#
#  Windows: MSVC do Visual Studio 2026.  Linux/WSL: GCC 11 ou mais novo.
#  Os presets (CMakePresets.json) já trazem as opções certas:
#    Windows:  cmake --preset windows    -> jogo, console e testes
#    WSL:      cmake --preset wsl-tsan   -> console e testes com ThreadSanitizer
#  A raylib é baixada e compilada automaticamente na primeira configuração
#  (só essa vez precisa de internet).
# =============================================================================
cmake_minimum_required(VERSION 3.25)
project(pareo LANGUAGES C CXX)

# C++20 é obrigatório: <semaphore> e std::jthread só existem a partir dele.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# MSVC: runtime estático (/MT) em tudo, para os .exe rodarem em qualquer
# Windows sem instalar o "Visual C++ Redistributable".
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# A interface gráfica é opcional. No WSL ela fica desligada: lá compilamos só
# o núcleo, o console e os testes, para rodar o ThreadSanitizer sem janela.
option(PAREO_INTERFACE "Compilar o jogo com interface grafica (usa a raylib)" ON)

# std::jthread usa as threads do sistema operacional (no Linux, a pthread).
find_package(Threads REQUIRED)

# Avisos no nível máximo e código-fonte em UTF-8 (acentos).
# Vale só para o nosso código, não para a raylib.
function(pareo_avisos alvo)
    if(MSVC)
        target_compile_options(${alvo} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${alvo} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

# -----------------------------------------------------------------------------
#  Núcleo: threads, semáforos e regras da corrida. NÃO usa a raylib, então
#  nenhuma thread de trabalho consegue chamar a interface por engano.
#  Todo .hpp/.cpp criado em src/nucleo/ entra no build sozinho.
#  Para usar:  #include "nucleo/semaforo.hpp"
# -----------------------------------------------------------------------------
file(GLOB nucleo_cpp CONFIGURE_DEPENDS src/nucleo/*.cpp)
file(GLOB nucleo_hpp CONFIGURE_DEPENDS src/nucleo/*.hpp)
if(nucleo_cpp)
    add_library(nucleo STATIC ${nucleo_cpp} ${nucleo_hpp})
    target_include_directories(nucleo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(nucleo PUBLIC Threads::Threads)
    pareo_avisos(nucleo)
else()
    # Enquanto o núcleo só tiver cabeçalhos (.hpp), ele é uma biblioteca INTERFACE.
    add_library(nucleo INTERFACE ${nucleo_hpp})
    target_include_directories(nucleo INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(nucleo INTERFACE Threads::Threads)
endif()

# -----------------------------------------------------------------------------
#  Console: uma corrida no terminal, sem interface (Etapa 1).
# -----------------------------------------------------------------------------
add_executable(console src/console/main.cpp)
target_link_libraries(console PRIVATE nucleo)
pareo_avisos(console)

# -----------------------------------------------------------------------------
#  Testes (ctest): cada tests/teste_*.cpp vira um executável e um teste.
#  O teste passa quando o main devolve 0; o limite de 60 s pega deadlock.
# -----------------------------------------------------------------------------
enable_testing()
file(GLOB testes_cpp CONFIGURE_DEPENDS tests/teste_*.cpp)
foreach(arquivo IN LISTS testes_cpp)
    get_filename_component(teste ${arquivo} NAME_WE)
    add_executable(${teste} ${arquivo})
    target_link_libraries(${teste} PRIVATE nucleo)
    pareo_avisos(${teste})
    add_test(NAME ${teste} COMMAND ${teste})
    set_tests_properties(${teste} PROPERTIES TIMEOUT 60)
endforeach()

# -----------------------------------------------------------------------------
#  Jogo com interface: a única parte que usa a raylib.
#  Todo .hpp/.cpp criado em src/interface/ entra no build sozinho.
# -----------------------------------------------------------------------------
if(PAREO_INTERFACE)
    # Versão fixada: todos do grupo compilam exatamente a mesma raylib.
    # SYSTEM: avisos vindos dos cabeçalhos da raylib não poluem o nosso build.
    set(RAYLIB_VERSION 6.2)
    include(FetchContent)
    FetchContent_Declare(raylib
        URL https://github.com/raysan5/raylib/archive/refs/tags/${RAYLIB_VERSION}.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP OFF
        SYSTEM)
    set(BUILD_EXAMPLES OFF CACHE BOOL "Nao compilar os exemplos da raylib" FORCE)
    FetchContent_MakeAvailable(raylib)

    file(GLOB interface_fontes CONFIGURE_DEPENDS src/interface/*.cpp src/interface/*.hpp)
    add_executable(jogo src/main.cpp ${interface_fontes})
    target_link_libraries(jogo PRIVATE nucleo raylib)
    pareo_avisos(jogo)

    # Visual Studio: o F5 já executa o jogo.
    set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT jogo)
endif()

# =============================================================================
#  Páreo Concorrente — SSC0140 Sistemas Operacionais I (ICMC/USP)
#
#  Windows: MSVC do Visual Studio 2026.  Linux/WSL: GCC 11 ou mais novo.
#  A raylib é baixada e compilada automaticamente na primeira configuração
#  (só essa vez precisa de internet).
# =============================================================================
cmake_minimum_required(VERSION 3.25)
project(pareo LANGUAGES C CXX)

# C++20 é obrigatório: <semaphore> e std::jthread só existem a partir dele.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# MSVC: runtime estático (/MT) no jogo e na raylib, para o .exe rodar em
# qualquer Windows sem instalar o "Visual C++ Redistributable".
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# -----------------------------------------------------------------------------
#  Dependência: raylib (janela, desenho, teclado e mouse)
#  - Versão fixada: todos do grupo compilam exatamente a mesma raylib.
#  - SYSTEM: avisos vindos dos cabeçalhos da raylib não poluem o nosso build.
# -----------------------------------------------------------------------------
set(RAYLIB_VERSION 6.2)

include(FetchContent)
FetchContent_Declare(raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/${RAYLIB_VERSION}.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP OFF
    SYSTEM)
set(BUILD_EXAMPLES OFF CACHE BOOL "Nao compilar os exemplos da raylib" FORCE)
FetchContent_MakeAvailable(raylib)

# -----------------------------------------------------------------------------
#  Alvo: o jogo
# -----------------------------------------------------------------------------
add_executable(jogo src/main.cpp)
target_link_libraries(jogo PRIVATE raylib)

# Avisos no nível máximo e código-fonte em UTF-8 (acentos na tela).
# Valem só para o nosso código, não para a raylib.
if(MSVC)
    target_compile_options(jogo PRIVATE /W4 /utf-8)
else()
    target_compile_options(jogo PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Visual Studio: o F5 já executa o jogo.
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT jogo)

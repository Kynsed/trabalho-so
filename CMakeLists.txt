# =============================================================================
#  Páreo Concorrente — SSC0140 Sistemas Operacionais I (ICMC/USP)
#  A classe Semaforo, pronta para usar no jogo.
#
#  Windows: MSVC do Visual Studio 2026 (cmake --preset windows).
#  Linux/WSL: GCC 11 ou mais novo.
# =============================================================================
cmake_minimum_required(VERSION 3.25)
project(pareo LANGUAGES CXX)

# C++20 é obrigatório: <semaphore> e std::jthread só existem a partir dele.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# MSVC: runtime estático (/MT), para os .exe rodarem em qualquer Windows sem
# instalar o "Visual C++ Redistributable". O executável que usar a classe
# precisa do mesmo runtime, por isso a regra vale para o projeto inteiro.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# As threads do jogo usam as do sistema operacional (no Linux, a pthread).
# Quem liga com a classe já recebe isso junto.
find_package(Threads REQUIRED)

# Avisos no nível máximo e código-fonte em UTF-8 (acentos).
function(pareo_avisos alvo)
    if(MSVC)
        target_compile_options(${alvo} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${alvo} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

# -----------------------------------------------------------------------------
#  Classe Semaforo: src/semaforo.hpp (declaração) e src/semaforo.cpp (métodos).
#
#  Para usar no jogo:
#    target_link_libraries(jogo PRIVATE semaforo)
#  e no código:
#    #include "semaforo.hpp"
# -----------------------------------------------------------------------------
add_library(semaforo STATIC src/semaforo.cpp src/semaforo.hpp)
target_include_directories(semaforo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(semaforo PUBLIC Threads::Threads)
pareo_avisos(semaforo)

# -----------------------------------------------------------------------------
#  Classe Thread: src/thread.hpp (declaração) e src/thread.cpp (métodos).
# -----------------------------------------------------------------------------
add_library(thread STATIC src/thread.cpp src/thread.hpp)
target_include_directories(thread PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(thread PUBLIC Threads::Threads)
pareo_avisos(thread)

# -----------------------------------------------------------------------------
#  Executável principal do jogo: src/main.cpp
# -----------------------------------------------------------------------------
find_package(raylib REQUIRED)

add_executable(jogo src/main.cpp)
target_link_libraries(jogo PRIVATE semaforo thread raylib)
pareo_avisos(jogo)

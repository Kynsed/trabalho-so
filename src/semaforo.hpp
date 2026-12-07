#pragma once
#include <atomic>
#include <semaphore>
#include <string>

class Semaforo {
public:

    static constexpr int MAX = 64;

    Semaforo(std::string nome_do_semaforo, int valor_inicial);

    Semaforo(const Semaforo&) = delete;
    Semaforo& operator=(const Semaforo&) = delete;

    void P();
    void V(int n = 1);
    bool tentarP();

    const std::string& nome() const;
    int valor() const;
    int esperando() const;

private:

    std::counting_semaphore<MAX> semaforo_;
    std::string nome_;
    std::atomic<int> valor_;
    std::atomic<int> esperando_;
};

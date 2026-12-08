#pragma once
#include <atomic>
#include <semaphore>
#include <string>

using namespace std;

class Semaforo {
public:

    static constexpr int MAX = 64;

    Semaforo(string nome_do_semaforo, int valor_inicial);

    Semaforo(const Semaforo&) = delete;
    Semaforo& operator=(const Semaforo&) = delete;

    void P();
    void V(int n = 1);
    bool tentarP();

    const string& nome() const;
    int valor() const;
    int esperando() const;

private:

    counting_semaphore<MAX> semaforo_;
    string nome_;
    atomic<int> valor_;
    atomic<int> esperando_;
};

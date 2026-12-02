#pragma once
#include <atomic>     
#include <semaphore>
#include <string>     

class Semaforo {
public:

    static constexpr int MAX = 64;

    Semaforo(std::string nome_do_semaforo, int valor_inicial)
        : semaforo_(valor_inicial),
          nome_(nome_do_semaforo),
          valor_(valor_inicial),
          esperando_(0) {}

    Semaforo(const Semaforo&) = delete;
    Semaforo& operator=(const Semaforo&) = delete;

    void P() {
        esperando_++;          // mais uma thread esperando
        semaforo_.acquire();   // bloqueia enquanto não houver permissão
        esperando_--;          // deixou de esperar
        valor_--;              // consumiu
    }

    void V(int n = 1) {
        valor_ += n;           
        semaforo_.release(n);  // libera as n permissões
    }

    bool tentarP() {
        if (semaforo_.try_acquire()) {
            valor_--;
            return true;
        }
        return false;
    }

    const std::string& nome() const { return nome_; }
    int valor() const { return valor_.load(); }
    int esperando() const { return esperando_.load(); }

private:

    std::counting_semaphore<MAX> semaforo_;  
    std::string nome_;                                
    std::atomic<int> valor_;                          
    std::atomic<int> esperando_;                     
};

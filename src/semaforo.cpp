#include "semaforo.hpp"

using namespace std;

Semaforo::Semaforo(string nome_do_semaforo, int valor_inicial)
    : semaforo_(valor_inicial),
      nome_(nome_do_semaforo),
      valor_(valor_inicial),
      esperando_(0) {}

void Semaforo::P() {
    esperando_++;          // mais uma thread esperando
    semaforo_.acquire();   // bloqueia enquanto não houver permissão
    esperando_--;          // deixou de esperar
    valor_--;              // consumiu
}

void Semaforo::V(int n) {
    valor_ += n;
    semaforo_.release(n);  // libera as n permissões
}

bool Semaforo::tentarP() {
    if (semaforo_.try_acquire()) {
        valor_--;
        return true;
    }
    return false;
}

const string& Semaforo::nome() const { return nome_; }

int Semaforo::valor() const { return valor_.load(); }

int Semaforo::esperando() const { return esperando_.load(); }

#include "thread.hpp"
#include <utility>

using namespace std;

Thread::Thread(int id, string nome)
    : id_(id),
      nome_(move(nome)),
      em_execucao_(false) {}

Thread::~Thread() {
    aguardar();
}

void Thread::iniciar(function<void(int)> tarefa) {
    aguardar();
    em_execucao_.store(true);
    thread_ = jthread([this, func = move(tarefa)]() {
        func(id_);
        em_execucao_.store(false);
    });
}

void Thread::aguardar() {
    if (thread_.joinable()) {
        thread_.join();
    }
}

int Thread::id() const { return id_; }

const string& Thread::nome() const { return nome_; }

bool Thread::em_execucao() const { return em_execucao_.load(); }

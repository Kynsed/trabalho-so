#pragma once
#include <atomic>
#include <functional>
#include <string>
#include <thread>

using namespace std;

class Thread {
public:

    Thread(int id, string nome);
    ~Thread();

    Thread(const Thread&) = delete;
    Thread& operator=(const Thread&) = delete;

    void iniciar(function<void(int)> tarefa);
    void aguardar();

    int id() const;
    const string& nome() const;
    bool em_execucao() const;

private:

    int id_;
    string nome_;
    atomic<bool> em_execucao_;
    jthread thread_;
};

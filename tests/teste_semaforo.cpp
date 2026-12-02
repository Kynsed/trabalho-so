#include "nucleo/semaforo.hpp"

#include <atomic>
#include <chrono>
#include <iostream>
#include <thread>


static bool esperarAte(const Semaforo& s, int valor) {
    
    auto prazo = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    
    while (s.esperando() != valor) {
        if (std::chrono::steady_clock::now() > prazo) {
            return false;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return true;
}


static int falhou(const char* motivo) {
    std::cerr << "FALHOU: " << motivo << '\n';
    return 1;
}

int main() {
    {
        Semaforo s("teste", 1);
        s.P();
        if (s.valor() != 0) return falhou("depois do P(), o valor deveria ser 0");
        s.V();
        if (s.valor() != 1) return falhou("depois do V(), o valor deveria voltar a 1");
    }


    {
        Semaforo s("teste", 0);
        if (s.tentarP()) return falhou("tentarP() passou com valor 0");
        s.V();
        if (!s.tentarP()) return falhou("tentarP() falhou depois de um V()");
        if (s.valor() != 0) return falhou("depois do tentarP(), o valor deveria ser 0");
    }


    {
        Semaforo s("teste", 0);
        std::atomic<bool> passou{false};

  
        std::jthread t([&] {
            s.P();          
            passou = true;
        });

        if (!esperarAte(s, 1)) {
            s.V();          
            return falhou("a thread não ficou bloqueada no P()");
        }
        if (passou) {
            return falhou("a thread passou do P() sem nenhum V()");
        }

        s.V();              
        t.join();           //
        if (!passou) return falhou("a thread não passou depois do V()");
    }


    {
        Semaforo s("teste", 0);
        std::jthread a([&] { s.P(); });
        std::jthread b([&] { s.P(); });
        std::jthread c([&] { s.P(); });

        if (!esperarAte(s, 3)) {
            s.V(3);         
            return falhou("as três threads não ficaram bloqueadas no P()");
        }

        s.V(3);             
        a.join();
        b.join();
        c.join();
        if (s.valor() != 0) return falhou("depois do V(3), o valor deveria ser 0");
        if (s.esperando() != 0) return falhou("ainda há threads esperando");
    }

    std::cout << "teste_semaforo: tudo certo\n";
    return 0;
}

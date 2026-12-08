#include "raylib.h"

#if defined(__clang__)
    #pragma clang diagnostic push
    #pragma clang diagnostic ignored "-Wmissing-field-initializers"
    #pragma clang diagnostic ignored "-Wunused-parameter"
#elif defined(__GNUC__)
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wmissing-field-initializers"
    #pragma GCC diagnostic ignored "-Wunused-parameter"
    #pragma GCC diagnostic ignored "-Wunused-result"
#elif defined(_MSC_VER)
    #pragma warning(push, 0)
#endif

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

#if defined(__clang__)
    #pragma clang diagnostic pop
#elif defined(__GNUC__)
    #pragma GCC diagnostic pop
#elif defined(_MSC_VER)
    #pragma warning(pop)
#endif

#include "semaforo.hpp"
#include "thread.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <random>
#include <string>
#include <thread>
#include <vector>

using namespace std;

struct EstadoLargada {
    atomic<int> prontas{0};
    atomic<bool> vai{false};
};

struct AnimacaoCavalo {
    float posX = 50.0f;
    float alvoMeioX = 50.0f;
    float origemFinalX = 50.0f;
    float velocidadeSuspense = 0.0f;
    bool chegou = false;
    double tempoChegada = 0.0;
};

float suavizar(float t) {
    t = clamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

int dinheiro = 100;

int main() {
    constexpr int larguraJanela = 1600;
    constexpr int alturaJanela = 1200;
    constexpr int numCavalos = 6;

    InitWindow(larguraJanela, alturaJanela, "Corrida de Cavalos");
    SetTargetFPS(60);

    GuiSetStyle(DEFAULT, TEXT_SIZE, 20);

    Texture2D texturaCavalo{};
    const char* caminhosImagem[] = {
        "assets/image.png",
        "../assets/image.png",
        "../../assets/image.png"
    };
    for (const char* caminho : caminhosImagem) {
        if (FileExists(caminho)) {
            texturaCavalo = LoadTexture(caminho);
            break;
        }
    }

    Semaforo semaforoChegada("chegada", 1);
    vector<unique_ptr<Thread>> cavalos;
    cavalos.reserve(numCavalos);
    for (int i = 1; i <= numCavalos; ++i) {
        cavalos.push_back(make_unique<Thread>(i, "Cavalo " + to_string(i)));
    }

    vector<int> ordemChegada;
    ordemChegada.reserve(numCavalos);
    mutex mutexOrdem;
    atomic<int> finalizados{0};
    bool corridaEmAndamento = false;
    bool corridaIniciada = false;
    bool aguardandoRetorno = false;
    double tempoInicioCorrida = 0.0;
    double tempoFimCorrida = 0.0;
    array<AnimacaoCavalo, numCavalos> animacoes{};
    mt19937 rng(random_device{}());

    int aposta = 0;
    int cavaloSelecionado = 1;
    bool apostaTrancada = false;
    int valorApostado = 0;
    int cavaloApostado = 1;
    string resultadoAposta;
    Color corResultadoAposta = LIGHTGRAY;

    constexpr int tamanhoFonteTitulo = 26;
    constexpr int tamanhoFonteLista = 24;
    constexpr int tamanhoFonteDinheiro = 44;

    constexpr const char* nomesCavalos[numCavalos] = {
        "Pie-O-My",
        "TM Opera O",
        "Tira Tampa",
        "Epona",
        "Secretariat",
        "Red Rum"
    };

    while (!WindowShouldClose()) {
        if (corridaEmAndamento && finalizados.load() == numCavalos) {
            for (auto& cavalo : cavalos) {
                cavalo->aguardar();
            }
            corridaEmAndamento = false;
            aguardandoRetorno = true;
            tempoFimCorrida = GetTime();

            if (apostaTrancada && valorApostado > 0 && !ordemChegada.empty()) {
                if (ordemChegada[0] == cavaloApostado) {
                    const int premio = valorApostado * 3;
                    dinheiro += premio;
                    resultadoAposta = "1o lugar! Ganhou " + to_string(premio) + " (3x)!";
                    corResultadoAposta = GOLD;
                } else if (ordemChegada.size() >= 2 && ordemChegada[1] == cavaloApostado) {
                    const int premio = valorApostado * 2;
                    dinheiro += premio;
                    resultadoAposta = "2o lugar! Ganhou " + to_string(premio) + " (2x)!";
                    corResultadoAposta = GREEN;
                } else {
                    resultadoAposta = string(nomesCavalos[cavaloApostado - 1]) + " nao ganhou...";
                    corResultadoAposta = ORANGE;
                }
            } else {
                resultadoAposta = "Corrida finalizada (aposta de 0).";
                corResultadoAposta = LIGHTGRAY;
            }

            apostaTrancada = false;
            valorApostado = 0;
            aposta = clamp(aposta, 0, dinheiro);
        }

        const int larguraTela = GetScreenWidth();
        const int alturaTela = GetScreenHeight();
        const double agora = GetTime();

        constexpr float cavaloInicioX = 50.0f;
        const float chegadaX = static_cast<float>(larguraTela - 100);
        const float cavaloFimX = chegadaX - 15.0f;

        vector<int> ordemAtual;
        {
            lock_guard<mutex> lock(mutexOrdem);
            ordemAtual = ordemChegada;
        }

        if (corridaIniciada) {
            constexpr double duracaoAbertura = 1.0;
            constexpr double duracaoFinal = 0.35;
            constexpr double atrasoRetorno = 3.0;
            constexpr double duracaoRetorno = 0.6;

            if (aguardandoRetorno && (agora - tempoFimCorrida) >= atrasoRetorno) {
                const float tRetorno = static_cast<float>((agora - tempoFimCorrida - atrasoRetorno) / duracaoRetorno);
                const float fator = suavizar(tRetorno);
                for (auto& anim : animacoes) {
                    anim.posX = cavaloFimX + (cavaloInicioX - cavaloFimX) * fator;
                }
                if (tRetorno >= 1.0f) {
                    aguardandoRetorno = false;
                    corridaIniciada = false;
                }
            } else {
                for (int id : ordemAtual) {
                    auto& anim = animacoes[static_cast<size_t>(id - 1)];
                    if (!anim.chegou) {
                        anim.chegou = true;
                        anim.tempoChegada = agora;
                        anim.origemFinalX = anim.posX;
                    }
                }

                for (int i = 0; i < numCavalos; ++i) {
                    auto& anim = animacoes[static_cast<size_t>(i)];
                    if (!anim.chegou) {
                        const double decorrido = agora - tempoInicioCorrida;
                        if (decorrido <= duracaoAbertura) {
                            const float t = static_cast<float>(decorrido / duracaoAbertura);
                            anim.posX = cavaloInicioX + (anim.alvoMeioX - cavaloInicioX) * suavizar(t);
                        } else {
                            const float tempoExtra = static_cast<float>(decorrido - duracaoAbertura);
                            anim.posX = min(anim.alvoMeioX + anim.velocidadeSuspense * tempoExtra, chegadaX - 90.0f);
                        }
                    } else {
                        const float t = static_cast<float>((agora - anim.tempoChegada) / duracaoFinal);
                        anim.posX = anim.origemFinalX + (cavaloFimX - anim.origemFinalX) * suavizar(t);
                    }
                }
            }
        }

        BeginDrawing();
        ClearBackground(Color{34, 110, 44, 255});

        // ---------------------------------------------------------------------
        // Metade superior: Pista e cavalos
        // ---------------------------------------------------------------------
        constexpr int pistaTopoY = 80;
        const int pistaBaseY = alturaTela / 2 - 40;
        const int alturaRaia = (pistaBaseY - pistaTopoY) / numCavalos;
        constexpr int pistaInicioX = 40;
        const int pistaFimX = larguraTela - 40;
        constexpr float largadaX = 160.0f;

        for (int i = 0; i <= numCavalos; ++i) {
            const float y = static_cast<float>(pistaTopoY + i * alturaRaia);
            DrawLineEx(Vector2{static_cast<float>(pistaInicioX), y}, Vector2{static_cast<float>(pistaFimX), y}, 2.0f, WHITE);
        }

        DrawLineEx(Vector2{largadaX, static_cast<float>(pistaTopoY)}, Vector2{largadaX, static_cast<float>(pistaBaseY)}, 4.0f, WHITE);
        DrawLineEx(Vector2{chegadaX, static_cast<float>(pistaTopoY)}, Vector2{chegadaX, static_cast<float>(pistaBaseY)}, 4.0f, WHITE);

        constexpr Color coresCavalos[numCavalos] = {
            Color{200, 40, 40, 255},
            Color{40, 90, 210, 255},
            Color{190, 140, 20, 255},
            Color{140, 50, 180, 255},
            Color{210, 95, 25, 255},
            Color{25, 145, 160, 255}
        };

        constexpr int cavaloLargura = 150;
        constexpr int cavaloAltura = 100;
        constexpr int fonteCavalo = 25;
        constexpr int fonteNomeCavalo = 18;

        for (int i = 0; i < numCavalos; ++i) {
            const int raiaTopoY = pistaTopoY + i * alturaRaia;
            const int cavaloY = raiaTopoY - 40;
            const int cavaloX = static_cast<int>(round(animacoes[static_cast<size_t>(i)].posX));

            if (texturaCavalo.id != 0) {
                const Rectangle origem{
                    0.0f,
                    0.0f,
                    static_cast<float>(texturaCavalo.width),
                    static_cast<float>(texturaCavalo.height)
                };
                const Rectangle destino{
                    static_cast<float>(cavaloX),
                    static_cast<float>(cavaloY),
                    static_cast<float>(cavaloLargura),
                    static_cast<float>(cavaloAltura)
                };
                DrawTexturePro(texturaCavalo, origem, destino, Vector2{0.0f, 0.0f}, 0.0f, coresCavalos[i]);
            } else {
                DrawRectangle(cavaloX, cavaloY, cavaloLargura, cavaloAltura, coresCavalos[i]);
                DrawRectangleLines(cavaloX, cavaloY, cavaloLargura, cavaloAltura, BLACK);
            }

            const char* numTexto = TextFormat("%d", i + 1);
            const int numLargura = MeasureText(numTexto, fonteCavalo);
            DrawText(
                numTexto,
                cavaloX + (cavaloLargura - numLargura) / 2,
                cavaloY + (cavaloAltura - fonteCavalo) / 2,
                fonteCavalo,
                WHITE
            );

            DrawText(
                nomesCavalos[i],
                pistaInicioX + 200,
                raiaTopoY + alturaRaia - fonteNomeCavalo - 4,
                fonteNomeCavalo,
                WHITE
            );
        }

        const int meioY = alturaTela / 2;
        constexpr Color corBancada = Color{110, 74, 44, 255};
        constexpr Color corPainelEscuro = Color{76, 48, 28, 255};

        DrawRectangle(0, meioY, larguraTela, alturaTela - meioY, corBancada);

        const int cercaY = meioY - 12;
        constexpr int cercaBarraAltura = 8;
        constexpr int cercaPosteLargura = 8;
        constexpr int cercaPosteAltura = 26;
        constexpr int cercaEspacamento = 24;
        DrawRectangle(0, cercaY - cercaBarraAltura / 2, larguraTela, cercaBarraAltura, WHITE);
        for (int x = 12; x < larguraTela; x += cercaEspacamento) {
            DrawRectangle(x, cercaY - cercaPosteAltura / 2, cercaPosteLargura, cercaPosteAltura, WHITE);
        }

        const int baseY = meioY + 40;

        // ---------------------------------------------------------------------
        // Painel esquerdo (metade inferior): Apostas
        // ---------------------------------------------------------------------
        constexpr float painelX = 120.0f;
        constexpr float larguraBotaoAjuste = 110.0f;
        constexpr float alturaBotaoAjuste = 42.0f;
        constexpr float espacoAjuste = 10.0f;
        constexpr float larguraPainel = 4.0f * larguraBotaoAjuste + 3.0f * espacoAjuste;

        const Rectangle caixaApostas{
            painelX - 24.0f,
            static_cast<float>(baseY) - 20.0f,
            larguraPainel + 48.0f,
            480.0f
        };
        DrawRectangleRec(caixaApostas, corPainelEscuro);
        DrawRectangleLinesEx(caixaApostas, 3.0f, BLACK);

        DrawText("Aposta", static_cast<int>(painelX), baseY, tamanhoFonteTitulo, RAYWHITE);
        DrawText("1o lugar paga 3x; 2o paga 2x", static_cast<int>(painelX), baseY + 34, 20, LIGHTGRAY);
        const string textoValorAposta = "Valor: " + to_string(aposta);
        DrawText(textoValorAposta.c_str(), static_cast<int>(painelX), baseY + 66, 28, GOLD);

        const bool travarControlesAposta = apostaTrancada || corridaEmAndamento;
        if (travarControlesAposta) {
            GuiDisable();
        }

        auto aplicarAjuste = [&](int delta) {
            aposta = clamp(aposta + delta, 0, dinheiro);
        };

        const float linha1Y = static_cast<float>(baseY) + 110.0f;
        const float linha2Y = static_cast<float>(baseY) + 162.0f;

        if (GuiButton(Rectangle{painelX + 0.0f * (larguraBotaoAjuste + espacoAjuste), linha1Y, larguraBotaoAjuste, alturaBotaoAjuste}, "-1")) {
            aplicarAjuste(-1);
        }
        if (GuiButton(Rectangle{painelX + 1.0f * (larguraBotaoAjuste + espacoAjuste), linha1Y, larguraBotaoAjuste, alturaBotaoAjuste}, "-10")) {
            aplicarAjuste(-10);
        }
        if (GuiButton(Rectangle{painelX + 2.0f * (larguraBotaoAjuste + espacoAjuste), linha1Y, larguraBotaoAjuste, alturaBotaoAjuste}, "-100")) {
            aplicarAjuste(-100);
        }
        if (GuiButton(Rectangle{painelX + 3.0f * (larguraBotaoAjuste + espacoAjuste), linha1Y, larguraBotaoAjuste, alturaBotaoAjuste}, "zero")) {
            aposta = 0;
        }

        if (GuiButton(Rectangle{painelX + 0.0f * (larguraBotaoAjuste + espacoAjuste), linha2Y, larguraBotaoAjuste, alturaBotaoAjuste}, "+1")) {
            aplicarAjuste(1);
        }
        if (GuiButton(Rectangle{painelX + 1.0f * (larguraBotaoAjuste + espacoAjuste), linha2Y, larguraBotaoAjuste, alturaBotaoAjuste}, "+10")) {
            aplicarAjuste(10);
        }
        if (GuiButton(Rectangle{painelX + 2.0f * (larguraBotaoAjuste + espacoAjuste), linha2Y, larguraBotaoAjuste, alturaBotaoAjuste}, "+100")) {
            aplicarAjuste(100);
        }
        if (GuiButton(Rectangle{painelX + 3.0f * (larguraBotaoAjuste + espacoAjuste), linha2Y, larguraBotaoAjuste, alturaBotaoAjuste}, "tudo")) {
            aposta = dinheiro;
        }

        DrawText("Cavalo:", static_cast<int>(painelX), baseY + 224, 22, RAYWHITE);
        constexpr float larguraCavalo = 70.0f;
        constexpr float espacoCavalo = 10.0f;
        for (int i = 1; i <= numCavalos; ++i) {
            bool ativo = (cavaloSelecionado == i);
            const float x = painelX + static_cast<float>(i - 1) * (larguraCavalo + espacoCavalo);
            if (GuiToggle(Rectangle{x, static_cast<float>(baseY) + 256.0f, larguraCavalo, 46.0f}, TextFormat("%d", i), &ativo)) {
                cavaloSelecionado = i;
            }
        }

        if (travarControlesAposta) {
            GuiEnable();
        }

        const bool podeApostar = !travarControlesAposta && aposta > 0;
        if (!podeApostar) {
            GuiDisable();
        }
        if (GuiButton(Rectangle{painelX, static_cast<float>(baseY) + 322.0f, larguraPainel, 50.0f}, "Apostar") && podeApostar) {
            valorApostado = aposta;
            cavaloApostado = cavaloSelecionado;
            apostaTrancada = true;
            dinheiro -= valorApostado;
            aposta = 0;
            resultadoAposta.clear();
        }
        if (!podeApostar) {
            GuiEnable();
        }

        if (apostaTrancada) {
            const string textoApostado = "Apostado: " + to_string(valorApostado) + ", Cavalo: " + nomesCavalos[cavaloApostado - 1];
            DrawText(textoApostado.c_str(), static_cast<int>(painelX), baseY + 392, 24, SKYBLUE);
        } else {
            DrawText("Apostado: 0, Cavalo: -", static_cast<int>(painelX), baseY + 392, 22, LIGHTGRAY);
            if (!resultadoAposta.empty()) {
                DrawText(resultadoAposta.c_str(), static_cast<int>(painelX), baseY + 430, 22, corResultadoAposta);
            }
        }

        // ---------------------------------------------------------------------
        // Painel direito (metade inferior): Corrida
        // ---------------------------------------------------------------------
        const float corridaCentroX = static_cast<float>(larguraTela) * 0.72f;
        constexpr float larguraBotaoCorrida = 280.0f;
        constexpr float alturaBotaoCorrida = 54.0f;
        const float botaoCorridaX = corridaCentroX - larguraBotaoCorrida / 2.0f;

        if (corridaEmAndamento) {
            GuiDisable();
        }
        const bool iniciarClicado = GuiButton(Rectangle{botaoCorridaX, static_cast<float>(baseY), larguraBotaoCorrida, alturaBotaoCorrida}, "Começar corrida");
        if (corridaEmAndamento) {
            GuiEnable();
        }

        if (iniciarClicado && !corridaEmAndamento) {
            for (auto& cavalo : cavalos) {
                cavalo->aguardar();
            }

            if (!apostaTrancada) {
                valorApostado = 0;
            }
            resultadoAposta.clear();

            {
                lock_guard<mutex> lock(mutexOrdem);
                ordemChegada.clear();
            }
            finalizados.store(0);
            corridaEmAndamento = true;
            corridaIniciada = true;
            aguardandoRetorno = false;
            tempoInicioCorrida = agora;

            uniform_real_distribution<float> distMeio(0.20f, 0.60f);
            uniform_real_distribution<float> distVelSuspense(60.0f, 165.0f);
            for (auto& anim : animacoes) {
                anim.posX = cavaloInicioX;
                anim.alvoMeioX = cavaloInicioX + distMeio(rng) * (cavaloFimX - cavaloInicioX);
                anim.origemFinalX = anim.alvoMeioX;
                anim.velocidadeSuspense = distVelSuspense(rng);
                anim.chegou = false;
                anim.tempoChegada = 0.0;
            }

            auto largada = make_shared<EstadoLargada>();
            for (auto& cavalo : cavalos) {
                cavalo->iniciar([largada, &semaforoChegada, &ordemChegada, &mutexOrdem, &finalizados](int id) {
                    this_thread::sleep_for(chrono::milliseconds(2000));

                    if (largada->prontas.fetch_add(1, memory_order_acq_rel) + 1 == numCavalos) {
                        largada->vai.store(true, memory_order_release);
                    } else {
                        while (!largada->vai.load(memory_order_acquire)) {
                            this_thread::yield();
                        }
                    }

                    constexpr int passosCorrida = 50;
                    constexpr int iteracoesPorPasso = 1000000;
                    volatile uint64_t acumulador = 0;
                    for (int passo = 0; passo < passosCorrida; ++passo) {
                        for (int k = 0; k < iteracoesPorPasso; ++k) {
                            acumulador = acumulador + static_cast<uint64_t>(k);
                        }
                        this_thread::yield();
                    }

                    semaforoChegada.P();
                    {
                        lock_guard<mutex> lock(mutexOrdem);
                        ordemChegada.push_back(id);
                    }
                    this_thread::sleep_for(chrono::milliseconds(500));
                    semaforoChegada.V();

                    finalizados.fetch_add(1);
                });
            }
        }

        constexpr float larguraCaixaResultados = 420.0f;
        const Rectangle caixaResultados{
            corridaCentroX - larguraCaixaResultados / 2.0f,
            static_cast<float>(baseY) + 66.0f,
            larguraCaixaResultados,
            325.0f
        };
        DrawRectangleRec(caixaResultados, corPainelEscuro);
        DrawRectangleLinesEx(caixaResultados, 3.0f, BLACK);

        const int centroListaX = static_cast<int>(corridaCentroX);
        if (corridaEmAndamento) {
            const char* aviso = TextFormat("Em andamento (esperando: %d)", semaforoChegada.esperando());
            const int larguraAviso = MeasureText(aviso, 22);
            DrawText(aviso, centroListaX - larguraAviso / 2, baseY + 80, 22, LIGHTGRAY);
        } else if (!ordemAtual.empty()) {
            const char* tituloOrdem = "Ordem de chegada:";
            const int larguraTitulo = MeasureText(tituloOrdem, tamanhoFonteTitulo);
            DrawText(tituloOrdem, centroListaX - larguraTitulo / 2, baseY + 80, tamanhoFonteTitulo, RAYWHITE);
        }

        for (size_t i = 0; i < ordemAtual.size(); ++i) {
            const int posY = baseY + 130 + static_cast<int>(i) * 40;
            const char* linha = TextFormat("%d. %s", static_cast<int>(i) + 1, nomesCavalos[ordemAtual[i] - 1]);
            const int larguraLinha = MeasureText(linha, tamanhoFonteLista);
            Color corLinha = (i == 0) ? GOLD : RAYWHITE;
            if (apostaTrancada && ordemAtual[i] == cavaloApostado && i != 0) {
                corLinha = SKYBLUE;
            }
            DrawText(linha, centroListaX - larguraLinha / 2, posY, tamanhoFonteLista, corLinha);
        }

        // ---------------------------------------------------------------------
        // Dinheiro na parte central inferior
        // ---------------------------------------------------------------------
        const string textoDinheiro = "Dinheiro: " + to_string(dinheiro);
        const int larguraTextoDinheiro = MeasureText(textoDinheiro.c_str(), tamanhoFonteDinheiro);
        const int textoDinheiroX = (larguraTela - larguraTextoDinheiro) / 2;
        const int textoDinheiroY = alturaTela - tamanhoFonteDinheiro - 22;
        DrawText(textoDinheiro.c_str(), textoDinheiroX, textoDinheiroY, tamanhoFonteDinheiro, WHITE);

        EndDrawing();
    }

    if (texturaCavalo.id != 0) {
        UnloadTexture(texturaCavalo);
    }

    CloseWindow();
    return 0;
}

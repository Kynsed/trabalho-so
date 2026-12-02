# Plano de desenvolvimento

Jogo de corrida de cavalos com apostas para a disciplina SSC0140 – Sistemas Operacionais I (ICMC/USP), em C++20 com raylib. Entrega: quarta, 09/12/2026.

A parte de threads e semáforos é construída e testada primeiro, sem interface. São 9 etapas (0 a 8): o jogo fica jogável na sexta, 04/12, e o vídeo é gravado na segunda, 07/12.

## 1. A ideia

Cada cavalo é uma thread. Todos correm ao mesmo tempo, e quem entra primeiro na linha de chegada, protegida por um semáforo, vence. O jogador começa com 100 de dinheiro e aposta em um cavalo a cada corrida.

Três decisões dão forma à ideia:

1. **O semáforo resolve a condição de corrida, não cria.** Condição de corrida é um defeito: várias threads mexem no mesmo dado sem proteção, e o resultado depende da ordem em que rodam. Por exemplo, dois cavalos leem "ninguém chegou" e os dois se declaram campeões. No jogo, a linha de chegada é uma seção crítica protegida por semáforo: quem entra primeiro fica em 1º, e não tem como haver dois vencedores. Para *mostrar* a condição de corrida, o jogo tem um modo didático sem o semáforo. Esse é o "antes e depois" do vídeo.
2. **A disputa acontece na chegada, não na largada.** Se todos os cavalos disputassem o semáforo logo no início, quem decidiria seria o escalonador do SO, em microssegundos. Não haveria corrida para assistir, o resultado tenderia a favorecer a thread criada primeiro e a aposta ficaria injusta. Por isso cada cavalo percorre a pista com passos aleatórios e só disputa o semáforo ao cruzar a linha. Quando dois chegam quase juntos, quem decide é o semáforo.
3. **Um semáforo para cada padrão visto em aula.** A mesma corrida mostra quatro usos diferentes de semáforo (tabela abaixo), o que dá mais material para os 35% da nota de semáforos e para o vídeo.

## 2. Threads e semáforos

| Thread | Qtd. | Papel |
|---|---|---|
| Principal (interface) | 1 | Janela, teclado/mouse, apostas e desenho a 60 FPS; dá a largada. **É a única que chama a raylib** |
| Cavalo | N (padrão: 5) | Percorre a pista e disputa a linha de chegada |
| Juiz | 1 | Espera todos chegarem, confere o pódio e publica o resultado |

| Semáforo | Tipo (valor inicial) | Padrão | Uso no jogo |
|---|---|---|---|
| Largada | contador (0) | sinalização (barreira) | Os cavalos ficam bloqueados até a interface liberar N permissões no "Já!". Todos largam juntos, sem espera ativa |
| Pista | binário (1) | exclusão mútua | Protege as posições: os cavalos escrevem e a interface copia uma "foto" (snapshot) a cada quadro |
| Linha de chegada | binário (1) | seção crítica | Registra a colocação; quem entra primeiro vence |
| Chegadas | contador (0) | sinal de término | Cada cavalo sinaliza ao chegar; o juiz espera N sinais |
| Trecho estreito *(opcional)* | contador (K) | recurso limitado | Só K cavalos passam por vez num gargalo; os outros fazem fila na tela |

**Como funciona uma corrida:**

1. O jogador aposta e a interface cria as threads.
2. Os cavalos ficam bloqueados na Largada.
3. Depois da contagem 3‑2‑1, a interface libera N permissões.
4. Os cavalos correm e escrevem suas posições na Pista; a interface lê a foto.
5. Quem cruza a linha entra na Linha de chegada, recebe sua colocação e sinaliza em Chegadas.
6. O juiz recebe os N sinais, confere o pódio e publica o resultado.
7. A interface paga a aposta e espera todas as threads terminarem (join).

## 3. Arquitetura

```text
trabalho-so/
├── CMakeLists.txt · CMakePresets.json · .editorconfig
├── src/
│   ├── nucleo/             ← sem raylib: threads, semáforos e regras
│   │   ├── semaforo        ← encapsula o semáforo do C++20 (P/V, nome, contadores)
│   │   ├── config          ← nº de cavalos, pista, velocidades, saldo, prêmio
│   │   ├── estado_pista    ← posições e estado de cada thread      [Pista]
│   │   ├── linha_chegada   ← pódio: quem entra primeiro vence      [Linha de chegada]
│   │   ├── cavalo · juiz   ← o código de cada thread               [Chegadas]
│   │   ├── corrida         ← largada, ciclo de vida, encerramento  [Largada]
│   │   └── apostas         ← carteira, aposta, pagamento (lógica pura)
│   ├── interface/          ← única parte que usa a raylib
│   │   ├── telas           ← menu, aposta, corrida, resultado, fim de jogo
│   │   ├── desenho_pista
│   │   └── painel_concorrencia
│   ├── console/main.cpp    ← versão sem janela (demonstração e ThreadSanitizer)
│   └── main.cpp            ← janela e troca de telas
├── tests/                  ← teste_*.cpp: semáforo, apostas, estresse, encerramento, modo sem semáforo
├── assets/                 ← fonte TTF (sprites só no polimento)
├── docs/                   ← PLANO, MANUAL, MAPA_CONCORRENCIA, PLANO_DE_TESTES, ROTEIRO_VIDEO
├── third_party/raylib/     ← cópia da raylib 6.2 para o pacote de entrega (Etapa 8)
└── scripts/                ← empacotamento (Etapa 8)
```

**Alvos do CMake**

| Alvo | Fontes | Usa raylib? |
|---|---|---|
| `nucleo` | `src/nucleo/*.hpp` e `*.cpp` (arquivo novo entra sozinho no build) | não |
| `console` | `src/console/main.cpp` | não |
| `teste_*` | um executável por `tests/teste_*.cpp`, rodados pelo `ctest` com limite de 60 s | não |
| `jogo` | `src/main.cpp` e `src/interface/*` (arquivo novo entra sozinho no build) | sim |

O `jogo` só é compilado com a opção `PAREO_INTERFACE` ligada, que é o padrão. O preset do WSL desliga essa opção, e lá a raylib nem é baixada.

**Decisões técnicas**

- **Só a biblioteca padrão do C++20 para concorrência** (`std::jthread`, `std::counting_semaphore`, `std::binary_semaphore`), dentro de uma classe `Semaforo` com as operações P/V vistas em aula.
    - Funciona no Windows e no Linux.
    - Não precisa do `windows.h`, que dá conflito com a raylib.
    - Não usa mutex nem `condition_variable`: toda sincronização passa por semáforo, o que deixa claro o que está sendo avaliado.
- **A parte de concorrência não depende da raylib.** Dá para testar sem abrir janela e rodar o ThreadSanitizer no WSL. Como o alvo `nucleo` nem enxerga os cabeçalhos da raylib, nenhuma thread de trabalho consegue chamá-la por engano. Isso importa porque a raylib não é thread-safe: só a thread que abriu a janela pode usá-la.
- **Seções críticas curtas:** a interface copia a foto da pista e libera o semáforo antes de desenhar. Ela consulta o resultado do juiz sem ficar esperando.
- **As threads duram uma corrida:** são criadas antes da largada e finalizadas no fim. Se o jogador fechar a janela, o programa pede parada (`stop_token`) e libera quem está bloqueado na Largada, então nunca trava ao sair.
- **Um gerador de números aleatórios por thread** (`std::mt19937`): `rand()` e o `GetRandomValue` da raylib não funcionam bem com várias threads.
- **Acentos na tela:** o código é compilado com `/utf-8` e salvo em UTF-8 (`.editorconfig`). A fonte padrão da raylib já tem os acentos do português; uma fonte TTF carregada traz por padrão só os caracteres ASCII, então os acentuados precisam ser pedidos no `LoadFontEx`.
- **raylib 6.2 fixa**, baixada pelo CMake na primeira configuração. O runtime do MSVC é estático, então o `.exe` roda sem instalar o Visual C++ Redistributable.

## 4. Ambiente e comandos

- **Windows:** MSVC do Visual Studio 2026, com o CMake que vem junto (não há `cmake` no PATH). No VS Code, a extensão CMake Tools usa o preset *Windows (Visual Studio 2026)* e o F5 compila e roda o jogo. Também dá para abrir no Visual Studio o `pareo.slnx` da pasta de build. O build fica em `%USERPROFILE%\build\trabalho-so`, fora do OneDrive.
- **WSL (Ubuntu):** GCC 15.2 e CMake 4.2. O preset `wsl-tsan` compila só o núcleo, o console e os testes, com o ThreadSanitizer, em `~/build/trabalho-so-tsan`.
- **Não usar:** o g++ do MinGW 6.3 (sem `<semaphore>`) nem o clang++ 18 (incompatível com a biblioteca do VS 2026).

No Windows, na pasta do repositório. O `cmake` e o `ctest` ficam em `Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin`, dentro da pasta do Visual Studio:

```powershell
cmake --preset windows
cmake --build --preset debug
ctest --preset windows
```

No WSL, na pasta do repositório (`/mnt/c/...`):

```bash
cmake --preset wsl-tsan
cmake --build --preset wsl-tsan
ctest --preset wsl-tsan
```

## 5. Etapas

A ordem segue o risco: a parte de concorrência vale 70% da nota, então é feita e testada antes de qualquer tela. Toda etapa termina com:

- compilação limpa no MSVC e no GCC;
- todos os testes passando (`ctest` nos dois presets);
- commit com a tag `etapa-N`;
- validação do grupo.

**Etapa 0: Base do projeto** (seg 30/11) — concluída

- Repositório git, estrutura de pastas e este plano.
- CMake com alvos separados: `nucleo` (biblioteca sem raylib), `jogo`, `console` e testes (CTest).
- raylib 6.2 fixa, baixada pelo CMake.
- Presets: Windows (MSVC, Debug e Release) e WSL (GCC + ThreadSanitizer, só núcleo, console e testes).
- C++20, avisos do compilador no máximo, `/utf-8` e runtime estático.
- *Pronto quando:* abre uma janela 1280×720 a 60 FPS e o `ctest` passa nos dois compiladores.

**Etapa 1: Concorrência, ainda sem interface** (ter 01/12)

- Classe `Semaforo` com contadores para o painel; configurações num lugar só.
- Threads Cavalo e Juiz; controle da corrida (largada, foto da pista, encerramento).
- Comentários `[THREAD-n]` / `[SEMÁFORO-n]` escritos junto com o código, porque o enunciado pede a explicação no código-fonte.
- *Pronto quando:* a versão de console roda uma corrida com largada simultânea, progresso e pódio, e encerra direito se for interrompida.

**Etapa 2: Testes da concorrência** (qua 02/12)

- Teste de estresse: milhares de corridas aceleradas, conferindo sempre que:
    - há exatamente 1 vencedor;
    - o pódio tem os N cavalos, cada um uma vez;
    - todas as threads terminam;
    - nenhuma corrida passa do tempo limite (ou seja, sem deadlock).
- Cancelamento no meio da largada e no meio da corrida.
- ThreadSanitizer sem alertas; início do `PLANO_DE_TESTES`.
- *Pronto quando:* tudo passa nos dois compiladores e o ThreadSanitizer não aponta nada.

**Etapa 3: Interface da pista** (qui 03/12)

- Raias, cavalos (formas, cores e nomes), linha de chegada, contagem 3‑2‑1 e destaque do vencedor.
- O desenho usa só a foto da pista. A conversão de posição para pixels fica na interface, porque o núcleo não sabe nada da tela.
- *Pronto quando:* dá para assistir à corrida inteira, os textos aparecem com acentos e dá para fechar a janela no meio sem travar.

**Etapa 4: Apostas e telas (versão mínima jogável)** (sex 04/12)

- Saldo inicial de 100.
- Aposta: escolhe o cavalo e o valor (mínimo 10, de 10 em 10, até o saldo).
- Prêmio configurável (ex.: 4× a aposta).
- Fim de jogo quando o saldo zera, com opção de jogar de novo.
- Sequência de telas: Menu → Aposta → Largada → Corrida → Resultado → nova aposta ou fim de jogo.
- Testes das regras de aposta.
- *Pronto quando:* dá para jogar várias corridas seguidas até perder tudo ou sair. **Ponto-chave:** a partir daqui o trabalho já pode ser entregue.

**Etapa 5: Recursos didáticos** (sáb 05/12)

- **Painel de concorrência** (tecla F1): mostra ao vivo o estado de cada thread (aguardando largada, correndo, esperando semáforo, na seção crítica, chegou) e o valor de cada semáforo.
- **Modo sem semáforo** (tecla F2): tira a proteção da linha de chegada e coloca um atraso artificial para aumentar a chance do erro.
    - Aparecem dois "1º lugar" ou colocações perdidas; o juiz detecta e mostra em vermelho. Nesse modo a aposta não vale.
    - A leitura e a escrita são feitas em passos separados, sobre variáveis atômicas: a condição de corrida é real, mas sem comportamento indefinido do C++.
- *Opcionais:* trecho estreito; cavalos favoritos e azarões, com prêmios calculados por simulação.
- *Pronto quando:* cada semáforo tem uma demonstração visível e o erro do modo sem semáforo aparece sempre que se quiser.

**Etapa 6: Robustez e versão final** (dom 06/12)

- Casos extremos: fechar em qualquer tela, apostar tudo, saldo insuficiente, 2 e 8 cavalos, minimizar a janela.
- Revisão focada em concorrência: todo dado compartilhado protegido, seções críticas curtas, nenhuma chamada à raylib fora da thread principal.
- Ritmo da corrida (uns 10 s); som e sprites só se sobrar tempo.
- *Pronto quando:* o plano de testes está 100% e a versão Release roda em outro computador sem instalar nada.

**Etapa 7: Documentação** (dom 06/12 a seg 07/12)

- README: como compilar e rodar no Windows e no Linux, com as dependências da raylib.
- MANUAL: como instalar, como jogar e a parte técnica, explicando o porquê e o como de cada thread e cada semáforo (exigido pelo enunciado).
- MAPA_CONCORRENCIA: cada marcador do código com arquivo e linha. Serve de guia para mostrar o código no vídeo.
- Relatório curto com os resultados das etapas 2 e 5 (ex.: "sem semáforo, X% das corridas deram errado; com semáforo, nenhuma em N mil").
- ROTEIRO_VIDEO com as falas divididas entre todos; versões em PDF.

**Etapa 8: Vídeo e entrega** (seg 07/12 a qua 09/12)

- Gravação na seg 07/12: a ideia, o jogo sendo jogado, as threads e os semáforos no código e o modo sem semáforo ao vivo. Todos falam.
- Pacote na ter 08/12: executável, assets, código-fonte, cópia da raylib em `third_party/raylib` (com `-DFETCHCONTENT_SOURCE_DIR_RAYLIB=third_party/raylib`, o build não precisa de internet), documentos em PDF e link do vídeo, testado numa pasta limpa.
- Entrega na qua 09/12, com um dia de folga.

## 6. O que o enunciado pede e onde está no plano

| Exigência | Peso | Onde |
|---|---|---|
| Semáforos corretos | 35% | Etapas 1 e 2 (4 semáforos, cada um com um papel) e 5 (demonstração) |
| Mais de uma thread, correta | 35% | Etapas 1 e 2 (interface, N cavalos e juiz) |
| Apresentação e documentação | 30% | Etapas 7 e 8 |
| Manual: instalar, jogar, threads e semáforos (por quê e como) | — | Etapa 7 |
| Threads e semáforos explicados no código-fonte | — | Comentários desde a Etapa 1 e mapa na Etapa 7 |
| Entregar as bibliotecas necessárias | — | Etapa 8 (cópia da raylib no pacote e executável que roda sozinho) |
| Vídeo com todos falando e o jogo sendo jogado | — | Etapa 8 |

## 7. Riscos

- **"Trabalhos iguais terão sua nota dividida":** corrida de threads é um exemplo clássico de SO. O que diferencia o nosso: apostas, painel ao vivo, modo sem semáforo e nome e visual próprios.
- **Só 9 dias até a entrega:** a versão jogável precisa estar pronta na sex 04/12, e os opcionais da Etapa 5 são os primeiros a sair se atrasar. Vale combinar cedo a data da gravação com o grupo.
- **Gastar tempo com gráficos:** nada de arte antes da versão jogável estar pronta.

## 8. Padrões adotados

5 cavalos, prêmio de 4× a aposta, aposta mínima de 10 (de 10 em 10) e trecho estreito como opcional.

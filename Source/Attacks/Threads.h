//
// A fase 2 do Vitor: as threads.
//

#pragma once

#include <array>
#include <deque>
#include <string>
#include <vector>

#include "Fase.h"
#include "../Regras/Dificuldade.h"
#include "../Regras/Variacao.h"

/// A fase 2 do Vitor e a programacao concorrente de verdade: ele se divide em quatro threads
/// (pthread_create), cada uma com um programa - o produtor e o consumidor de um buffer limitado, o
/// fork/join e a barreira -, e um escalonador as poe para rodar: as vezes num nucleo so, uma de cada vez
/// (o round-robin), as vezes em dois, as vezes nos quatro, todas juntas. A thread que perde o
/// processador congela - ela e os tiros dela - ate voltar. No fim, o pthread_join: as quatro voltam a
/// ser uma. A ordem dos trechos, os quanta, o programa de cada thread e o lugar de cada uma sao
/// sorteados: nenhuma luta repete a outra.
namespace Threads {

    /// Os nomes que o codigo e os dados dividem. Um teste confere cada um.
    constexpr const char* kFaseDasThreads = "StateTwo";
    constexpr const char* kGatilhoDaCopia = "copia";
    constexpr const char* kGatilhoDoItem = "produzir";
    constexpr const char* kGatilhoDaTarefa = "fork";
    constexpr const char* kGatilhoDoTrabalhador = "trabalhador";
    constexpr const char* kCaraDaCopia = "Copia";

    constexpr int kThreads = 4;
    /// O nome da thread i, que tambem e a cara do chip dela (Instrucao): T1 e o proprio Vitor.
    [[nodiscard]] std::string Nome(int i);

    // ---- O tempo da fase (segundos da fase) ----

    constexpr float kDivide = 1.4f;    ///< o pthread_create: as copias saem dele ate aqui
    constexpr float kJunta = 18.9f;    ///< o pthread_join: o escalonador para, os tiros voltam a andar
    constexpr float kJuntou = 19.7f;   ///< as copias ja voltaram para dentro dele

    enum class Programa { Produtor, Consumidor, ForkJoin, Barreira };
    [[nodiscard]] const char* NomeDoPrograma(Programa p);

    /// Um trecho do escalonador: quantos nucleos, de quando a quando.
    struct Trecho {
        int nucleos = 1;
        float de = 0.0f;
        float ate = 0.0f;
    };

    // ---- O degrau (Dificuldade.h) ----

    struct Degrau {
        float quantumMenor = 0.9f;
        float quantumMaior = 1.6f;
        int capacidadeMenor = 5;
        int capacidadeMaior = 7;
        /// O produtor e o consumidor: segundos de processador por item.
        float entreProducoes = 0.45f;
        float entreConsumos = 0.55f;
        float velocidadeDoConsumo = 320.0f;
        /// O fork/join: quantas vezes a tarefa se divide (2 -> 4 tarefas), o passo, o angulo entre duas
        /// tarefas vizinhas no fim da divisao, e quanto a mira do join aparece antes de elas correrem
        /// para ela.
        int niveisDoFork = 2;
        float entreDivisoes = 0.55f;
        float aberturaDoFork = 34.0f;
        float velocidadeDoFork = 160.0f;
        float miraDoJoin = 0.75f;
        float velocidadeDoJoin = 400.0f;
        float descansoDoFork = 1.1f;
        /// A barreira: quantos trabalhadores, a velocidade de cada um (sorteada), o passo entre eles,
        /// a espera depois de o ultimo chegar e a velocidade com que todos descem juntos.
        int trabalhadoresMenor = 5;
        int trabalhadoresMaior = 6;
        float velocidadeDoTrabalhadorMenor = 110.0f;
        float velocidadeDoTrabalhadorMaior = 290.0f;
        float entreTrabalhadores = 0.14f;
        float esperaNaBarreira = 0.4f;
        float velocidadeDaBarreira = 250.0f;
        float descansoDaBarreira = 1.0f;
    };
    [[nodiscard]] Degrau DegrauDo(Dificuldade::Nivel n);

    // ---- O plano da fase ----

    struct Plano {
        std::array<Programa, kThreads> programa{};   ///< o programa da thread i
        std::array<int, kThreads> vaga{};            ///< a vaga da thread i no alto, 0 a 3 da esquerda
        std::vector<Trecho> trechos;                 ///< de kDivide a kJunta, sem buraco
        int capacidade = 6;                          ///< o tamanho do buffer
    };
    /// Sorteia o plano: o programa e a vaga de cada thread, e de 3 a 4 trechos - sempre um de um nucleo
    /// so e um de quatro -, nunca dois seguidos com os mesmos nucleos.
    [[nodiscard]] Plano Sortear(Variacao::Sorteio& s, const Degrau& d);
    /// Quantos nucleos em 't'; fora do escalonador, nenhum.
    [[nodiscard]] int NucleosEm(const Plano& p, float t);
    /// A thread que roda o programa 'programa'.
    [[nodiscard]] int QuemRoda(const Plano& p, Programa programa);
    /// O x da vaga v, como fracao da largura do campo: 1/8, 3/8, 5/8 e 7/8.
    [[nodiscard]] float XDaVaga(int v);

    // ---- O escalonador ----

    enum class Estado { Pronta, Rodando, Bloqueada };
    struct Escalonador {
        std::array<Estado, kThreads> estado{Estado::Pronta, Estado::Pronta, Estado::Pronta, Estado::Pronta};
        std::array<float, kThreads> fimDoQuantum{};
        std::deque<int> fila;   ///< as prontas, na ordem em que vao rodar
        int nucleos = 0;
    };
    /// Ninguem rodando, e a fila numa ordem sorteada.
    [[nodiscard]] Escalonador Comecar(Variacao::Sorteio& s);
    /// O escalonador em 'agora', com 'nucleos' processadores; 'bloqueada[i]' quando a thread i nao
    /// pode rodar (o buffer). O round-robin: quem gasta o quantum vai para o fim da fila - se alguem
    /// espera; quem bloqueia sai do processador e da fila, e volta ao fim dela quando desbloqueia.
    /// Devolve se alguem entrou ou saiu do processador.
    bool Escalar(Escalonador& e, float agora, int nucleos, const std::array<bool, kThreads>& bloqueada,
                 Variacao::Sorteio& s, const Degrau& d);
    [[nodiscard]] bool Rodando(const Escalonador& e, int i);
    [[nodiscard]] int QuantasRodando(const Escalonador& e);

    // ---- O buffer do produtor e do consumidor ----

    struct Buffer {
        int itens = 0;
        int capacidade = 6;
    };
    [[nodiscard]] bool Cheio(const Buffer& b);
    [[nodiscard]] bool Vazio(const Buffer& b);

    // ---- Os programas ----

    enum class Evento {
        Produziu,   ///< produtor: um item a mais no buffer
        Consumiu,   ///< consumidor: o item mais velho sai do buffer, mirado no aluno
        Lancou,     ///< fork/join: a tarefa sai da thread
        Dividiu,    ///< fork/join: cada tarefa vira duas ('n': o nivel, de 1)
        Mirou,      ///< fork/join: o ponto do join aparece onde o aluno esta
        Juntou,     ///< fork/join: as tarefas correm para o ponto do join
        Soltou,     ///< barreira: o trabalhador 'n' sai
        Chegou,     ///< barreira: o trabalhador 'n' chegou na barreira e espera
        Liberou     ///< barreira: chegaram todos, e descem juntos
    };
    struct Acontecimento {
        Evento evento = Evento::Produziu;
        int n = 0;
    };

    /// Um trabalhador da barreira: onde ele espera, a velocidade, e quando sai e chega (segundos de
    /// processador no ciclo).
    struct Trabalhador {
        float x = 0.0f;
        float velocidade = 0.0f;
        float saida = 0.0f;
        float chegada = 0.0f;
        bool chegou = false;
    };

    /// De onde a thread solta os trabalhadores, a altura da barreira e a largura do campo.
    struct Geometria {
        float x = 0.0f;
        float y = 0.0f;
        float yDaBarreira = 0.0f;
        float xMenor = 0.0f;
        float xMaior = 0.0f;
    };

    /// O que uma thread esta fazendo: tudo no tempo de processador dela - parada, ela nao anda.
    struct Rotina {
        Programa programa = Programa::Produtor;
        float t = 0.0f;
        float cpu = 0.0f;        ///< todo o processador que ela ja teve: o balanco dela
        float proximo = 0.0f;    ///< produtor e consumidor: quando faz o proximo item
        int passo = 0;           ///< fork/join: os eventos ja feitos no ciclo; barreira: os soltos
        bool liberou = false;
        float liberouEm = 0.0f;
        std::vector<Trabalhador> trabalhadores;
    };
    [[nodiscard]] Rotina NovaRotina(Programa p, const Degrau& d);
    /// 'dt' segundos de processador para a rotina 'r'. So quem esta rodando roda.
    std::vector<Acontecimento> Rodar(Rotina& r, float dt, Buffer& b, const Degrau& d, Variacao::Sorteio& s,
                                     const Geometria& g);
    /// O produtor com o buffer cheio, e o consumidor com ele vazio.
    [[nodiscard]] bool Bloqueada(const Rotina& r, const Buffer& b);

    /// A thread que roda balanca de um lado para o outro, no tempo de processador dela: fora do
    /// processador ela congela no meio do balanco. Quem a olha ve quem esta rodando - e quem fica
    /// embaixo de uma nao fica parado.
    constexpr float kBalanco = 46.0f;
    constexpr float kPeriodoDoBalanco = 2.4f;
    /// Quanto a thread com 'cpu' segundos de processador esta fora da vaga dela, em x.
    [[nodiscard]] float Balanco(float cpu);

    /// Os instantes do ciclo do fork/join, em segundos de processador.
    [[nodiscard]] float MiraDoFork(const Degrau& d);
    [[nodiscard]] float JoinDoFork(const Degrau& d);
    [[nodiscard]] float CicloDoFork(const Degrau& d);
    [[nodiscard]] int TarefasDoFork(const Degrau& d);
    constexpr float kAntesDaMira = 0.35f;
    /// O angulo entre as duas filhas de uma tarefa no nivel 'nivel' (de 1): a arvore abre mais no
    /// comeco e menos no fim, e as tarefas do ultimo nivel ficam todas a aberturaDoFork uma da outra -
    /// um leque, sem duas no mesmo rumo.
    [[nodiscard]] float AberturaDaDivisao(const Degrau& d, int nivel);
    /// O leque inteiro, da primeira tarefa a ultima, em graus.
    [[nodiscard]] float LequeDoFork(const Degrau& d);

    // ---- O placar ----

    /// "pthread_create()", "2 núcleos · T1 T3 rodando", "pthread_join()".
    [[nodiscard]] std::string Placar(const Escalonador& e, float t);
    /// O nome embaixo da thread: "T2 produtor", e o motivo quando ela esta bloqueada.
    [[nodiscard]] std::string Rotulo(int i, Programa p, Estado e);
    /// "buffer 3/6".
    [[nodiscard]] std::string TextoDoBuffer(const Buffer& b);
}

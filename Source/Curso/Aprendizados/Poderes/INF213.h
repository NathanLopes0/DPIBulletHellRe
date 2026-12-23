//
// As regras puras dos poderes da INF 213 (o Salles): a arvore de busca, a fila circular, a lista
// encadeada, a heap, a pilha e o vetor dinamico. O lado SDL de cada um esta em
// Scenes/Battle/PoderesDoAluno/, e a previa da carta em Previas/INF213.cpp.
//

#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "../../../Motor/Math.h"
#include "../Ritmo.h"

namespace Aprendizados {

    // ---- A arvore de busca (INF 213, o Salles): a Duvida desce ate o professor comparando ----
    namespace ArvoreDeBusca {
        /// A subida entre duas comparacoes (px).
        constexpr float kAlturaDoPasso = 70.0f;
        /// O alcance da busca para o lado (px): o primeiro passo vai a metade, e cada um a metade do
        /// anterior - a busca binaria, no espaco.
        constexpr float kAlcance = 480.0f;
        /// Depois de tantas comparacoes a Duvida ja chegou: segue reto.
        constexpr int kPassos = 7;
        /// A rapidez da Duvida que busca (px/s): mais lenta que a de sempre, para o galho se ver.
        constexpr float kRapidez = 1050.0f;
        /// Quanto a Duvida vai para o lado no passo 'k' (0, 1, 2...): a metade do anterior.
        float Lado(int k);
        /// Se a Duvida de numero 'n' (0, 1, 2... na luta) busca: uma em cada duas.
        bool Busca(int n);
        /// A comparacao da Duvida em 'x' com o professor em 'alvo': -1 ('<', ele a esquerda), +1 ('>'),
        /// e 0 quando ele ja esta na frente (achou).
        int Comparar(float x, float alvo);
        /// Mais perto que isto (px), a comparacao acha.
        constexpr float kAchou = 6.0f;
        /// O rumo (unitario, para cima) do passo 'k' para o lado 'sinal' (-1, 0 ou +1).
        Vector2 Rumo(int k, int sinal);
        /// Quanto o galho fica na tela (s).
        constexpr float kVidaDoGalho = 0.5f;
    }

    // ---- A fila circular (INF 213, o Salles): as bordas do campo se ligam ----
    namespace FilaCircular {
        /// A cada 12 s, por 4 s.
        constexpr Ritmo kRitmo{5.0f, 12.0f, 4.0f};
        /// Encostado na borda e andando para fora (mais rapido que isto, px/s), o aluno sai do outro
        /// lado.
        constexpr float kAndando = 1.0f;
        constexpr float kEncostado = 0.5f;
        /// Para onde vai o aluno em 'x', andando a 'vx', com o campo dele de 'minimo' a 'maximo' (os
        /// limites do Player::PrenderNoCampo): a outra borda, se ele encosta numa andando para fora.
        std::optional<float> Volta(float x, float vx, float minimo, float maximo);
        /// A volta deixa um anel na saida e na chegada por este tempo (s).
        constexpr float kVidaDaVolta = 0.4f;
    }

    // ---- A lista encadeada (INF 213): quatro nos em arco barram tiros ----
    namespace Lista {
        constexpr int kNos = 4;
        /// malloc(): um no novo a cada tanto (s), enquanto falta algum.
        constexpr float kMalloc = 4.0f;
        /// O arco: a distancia do centro do aluno (px), o angulo entre dois nos (rad) e o raio de cada no.
        constexpr float kRaio = 52.0f;
        constexpr float kEntreNos = 0.5f;
        constexpr float kRaioDoNo = 10.0f;
        /// Onde fica o no 'k' de 'n', do centro do aluno: em arco por cima dele, centrado, da esquerda
        /// para a direita.
        Vector2 Lugar(int k, int n);
        /// Se o tiro em 'onde', de raio 'raio', encosta no no em 'no'.
        bool Encosta(Vector2 no, Vector2 onde, float raio);
    }

    // ---- A heap (INF 213): os tiros mais perto viram uma heap, e o mais perto sai primeiro ----
    namespace Heap {
        /// Pronta a cada tanto (s), e a primeira vez cedo; age quando ha tiro no alcance (px).
        constexpr float kRecarga = 9.0f;
        constexpr float kPrimeira = 6.0f;
        constexpr float kAlcance = 160.0f;
        /// Os que entram na heap, os que saem (extractMin) e o tempo entre dois (s).
        constexpr int kNaHeap = 7;
        constexpr int kExtrai = 3;
        constexpr float kEntreExtracoes = 0.25f;
        /// A vez: a heap se forma, e sai um a cada kEntreExtracoes.
        constexpr float kVez = kEntreExtracoes * static_cast<float>(kExtrai);
        /// A heap dos tiros em 'tiros' perto de 'aluno': os indices dos kNaHeap mais perto, no
        /// alcance, do mais perto ao mais longe - um vetor em ordem ja e uma heap de minimo.
        std::vector<std::size_t> Montar(Vector2 aluno, const std::vector<Vector2>& tiros);
        /// O pai do lugar 'k' da heap (o 0 e a raiz).
        int Pai(int k);
    }

    // ---- A pilha (INF 213): a capivara empilha os tiros que encostam nela e devolve ----
    namespace Pilha {
        /// push() ate tantos; pop() a cada tanto (s), ou cheia - um a cada kEntrePops (s). Devolvendo, ela
        /// nao empilha: cheia, sao uns 4 s em que o aluno esta sem ela, e cada pop se ve sair do topo.
        constexpr int kMaior = 8;
        constexpr float kPop = 10.0f;
        constexpr float kEntrePops = 0.5f;
        /// A capivara: o alcance da boca (px), a rapidez (px/s) e quanto abaixo do aluno ela anda (px).
        constexpr float kBoca = 30.0f;
        constexpr float kRapidez = 420.0f;
        constexpr float kAbaixo = 34.0f;
        /// Se a pilha devolve: cheia, ou com algum e 'desde' s desde o primeiro push com ela vazia.
        bool Devolve(int pilha, float desde);
    }

    // ---- O vetor dinamico (INF 213): o bolso de estrelas cresce ----
    namespace VetorDinamico {
        /// A prova comeca com kComeca estrelas, e cabem ate kMaximo. O vetor nasce com kCapacidade casas - as
        /// do bolso de sempre - e, quando chega uma a mais, realloc(): dobra, e nao encolhe mais.
        constexpr int kComeca = 2;
        constexpr int kCapacidade = 3;
        constexpr int kMaximo = 6;
        /// Quantas casas o vetor passa a ter com 'estrelas' dentro, tendo tido 'casas'.
        int Casas(int casas, int estrelas);
        /// Gastar e um pop_back(): a onda vai a kOnda px do aluno, e mais kPorEstrela por estrela que 'havia'
        /// no bolso antes do gasto.
        constexpr float kOnda = 100.0f;
        constexpr float kPorEstrela = 50.0f;
        float Onda(int havia);
    }
}

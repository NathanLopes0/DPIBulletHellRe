//
// As regras puras dos poderes da INF 213 (o Salles): a arvore de busca, a arvore AVL, a lista
// encadeada, a heap, a pilha, o vetor dinamico e a recursao. O lado SDL de cada um esta em
// Scenes/Battle/PoderesDoAluno/, e a previa da carta em Previas/INF213.cpp.
//

#pragma once

#include <cstddef>
#include <vector>

#include "../../../Motor/Math.h"
#include "../Raspoes.h"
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

    // ---- A arvore AVL (INF 213, o Salles): raspao demais de um lado, e ela gira ----
    namespace Avl {
        /// O fator de balanceamento: os raspoes pela direita menos os pela esquerda, desde a ultima rotacao. Em
        /// kLimite, para qualquer lado, a arvore gira, e ele recomeca.
        constexpr int kLimite = 2;
        /// A rotacao: os tiros a ate kAlcance (px) dao meia-volta em torno do aluno em kGira (s), a pelo menos
        /// kFolga (px) dele - fora da faixa do raspao -, e saem para longe, a pelo menos kSai (px/s).
        constexpr float kAlcance = 170.0f;
        constexpr float kGira = 0.8f;
        constexpr float kFolga = 56.0f;
        constexpr float kSai = 260.0f;
        class Fator {
        public:
            /// O combo da classe (o off-by-one): ele comeca em 1, e nao em zero.
            void ComecarDeUm();
            /// Mais um raspao, pelo 'lado' (-1 a esquerda, 1 a direita). Devolve o giro, se ela desequilibrou:
            /// pesou a direita, a rotacao e a esquerda (-1); pesou a esquerda, e a direita (1). Senao, 0.
            int Pesar(int lado);
            /// Ela girou: descansa, e ate la nenhum raspao pesa.
            void Girou() { mDescanso.Comecar(); }
            void Andar(const float dt) { mDescanso.Andar(dt); }
            [[nodiscard]] int Quanto() const { return mFator; }
            /// A barra: o peso ate desequilibrar; depois de girar, a do descanso.
            [[nodiscard]] Recarga NaGrade() const;

        private:
            int mComeca = 0;
            int mFator = 0;
            Raspoes::Descanso mDescanso;
        };
        /// Onde esta, com 'u' (0 a 1) da rotacao para o lado 'giro' feita, quem estava em 'desvio' (px, do centro
        /// do aluno) quando ela comecou.
        Vector2 Girar(Vector2 desvio, int giro, float u);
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

    // ---- A recursao (INF 213): no foco a funcao chama ela mesma, e na volta cada chamada e uma onda ----
    namespace Recursao {
        /// Uma chamada a cada kChamada s com o foco segurado, ate kMaximo na pilha. Ao soltar, chega o caso
        /// base, e elas retornam, da ultima para a primeira, uma a cada kRetorno s.
        constexpr float kChamada = 0.6f;
        constexpr int kMaximo = 5;
        constexpr float kRetorno = 0.12f;
        /// Ate onde vai (px, do aluno) a onda do retorno 'k' (0 e o do caso base): cada uma cobre a de dentro,
        /// como cada chamada espera a que ela fez.
        constexpr float kOnda = 80.0f;
        constexpr float kPorRetorno = 45.0f;
        float Onda(int k);
    }
}

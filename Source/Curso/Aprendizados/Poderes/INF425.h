//
// As regras puras dos poderes da INF 425 (o Daniel): a regressao, o outlier, o k-medias, a PCA, o
// histograma e o bootstrap. O lado SDL de cada um esta em Scenes/Battle/PoderesDoAluno/, e a previa da
// carta em Previas/INF425.cpp.
//

#pragma once

#include <deque>
#include <optional>
#include <utility>
#include <cstddef>
#include <vector>

#include "../../../Motor/Math.h"
#include "../Ritmo.h"

namespace Aprendizados {

    // ---- A regressao (INF 425, o Daniel): a Duvida mira onde a reta diz que o professor vai estar ----
    namespace Regressao {
        /// O modelo treina com as Duvidas do gatilho: ele comeca com uma em cada kDe mirando pela reta, e a cada
        /// kEpoca acertos e uma em cada menos, ate todas. kErros erros seguidos, e ele recomeca.
        constexpr int kDe = 4;
        constexpr int kEpoca = 5;
        constexpr int kErros = 3;
        struct Modelo {
            /// Uma em cada tantas mira pela reta: de kDe a 1.
            int cadaQuantas = kDe;
            /// Os acertos desde a ultima epoca, e os erros seguidos.
            int acertos = 0;
            int erros = 0;
            /// Devolve se ele melhorou.
            bool Acertou();
            /// Devolve se ele recomecou (e tinha o que perder).
            bool Errou();
            /// Se a Duvida de numero 'n' mira: a ultima de cada 'cadaQuantas'.
            [[nodiscard]] bool Mira(int n) const;
            /// Quanto ele ja aprendeu, de 0 a 1.
            [[nodiscard]] float Aprendeu() const;
        };
        /// A reta passa pelos lugares do professor do ultimo tanto (s), um a cada kPasso (s).
        constexpr float kJanela = 1.0f;
        constexpr float kPasso = 0.1f;
        /// O que a reta mostra fica tanto (s) depois da ultima Duvida que mirou.
        constexpr float kVidaDaReta = 0.6f;
        /// A reta dos minimos quadrados, no tempo: onde o professor esta pela reta em 'em', e a velocidade
        /// dela (px/s).
        struct Reta {
            Vector2 em;
            Vector2 velocidade;
        };
        /// A reta dos 'pontos' (o tempo e o lugar), aos 'agora' s. Com menos de dois tempos diferentes,
        /// nada.
        std::optional<Reta> Ajustar(const std::vector<std::pair<float, Vector2>>& pontos, float agora);
    }

    // ---- O outlier (INF 425): o aluno fora da curva, e os tiros desviam ----
    namespace Outlier {
        /// A cada 15 s, por 2,5 s.
        constexpr Ritmo kRitmo{7.5f, 15.0f, 2.5f};
        /// Desvia o tiro a ate tanto (px) do aluno, virando ate kGiro graus por s, sem perder a rapidez.
        constexpr float kAlcance = 90.0f;
        constexpr float kGiro = 540.0f;
        /// A 'velocidade' do tiro em 'tiro' virada, em 'dt' s, para longe do 'aluno': para o rumo que o
        /// tira de perto dele. Parado, ou em cima do aluno, nao vira.
        Vector2 Desviar(Vector2 tiro, Vector2 velocidade, Vector2 aluno, float dt);
    }

    // ---- O k-medias (INF 425): os tiros perto do aluno viram tres grupos, e cada grupo vira um ----
    namespace KMedias {
        /// A cada 12 s; a vez e o puxao ate o centroide, so o desenho.
        constexpr Ritmo kRitmo{6.0f, 12.0f, 0.6f};
        /// Os tiros a ate tanto (px) do aluno, em kGrupos grupos.
        constexpr float kAlcance = 220.0f;
        constexpr int kGrupos = 3;
        /// O tiro que fica nao vai para o centroide a menos de tanto (px) do aluno: fica onde estava.
        constexpr float kSeguro = 60.0f;
        /// Quantas voltas o Lloyd da.
        constexpr int kVoltas = 8;
        struct Agrupamento {
            std::vector<int> grupo;          ///< o grupo de cada ponto, na ordem deles
            std::vector<Vector2> centros;    ///< um por grupo
        };
        /// Os 'pontos' em ate 'k' grupos: os centros comecam no primeiro e, depois, no mais longe dos ja
        /// escolhidos; o Lloyd anda kVoltas. Com 'k' pontos ou menos, um grupo por ponto. Sem pontos,
        /// nada.
        Agrupamento Agrupar(const std::vector<Vector2>& pontos, int k);
    }

    // ---- A PCA (INF 425): andar num eixo so o acha, e nele o aluno anda mais rapido ----
    namespace Pca {
        /// No eixo principal, tantas vezes mais rapido; no outro, como sempre.
        constexpr float kFator = 1.6f;
        /// Os dados sao os passos do aluno nos ultimos kJanela (s) andando. Com a janela cheia e pelo menos
        /// kAcha da variancia num eixo so, ele e a PC1; ela vale ate a variancia nele cair de kPerde, ou o
        /// aluno ficar parado por kParado (s).
        constexpr float kJanela = 0.6f;
        constexpr float kAcha = 0.9f;
        constexpr float kPerde = 0.7f;
        constexpr float kParado = 0.25f;
        /// Um passo maior que isto (px) num quadro e um salto (o snapshot, o cache...), e nao andar.
        constexpr float kSalto = 40.0f;
        /// A componente principal dos 'passos' (unitaria; o sinal nao importa): o autovetor do maior
        /// autovalor de soma(p * p^T). Sem passo nenhum, nada.
        std::optional<Vector2> Componente(const std::vector<Vector2>& passos);
        /// Quanto da variancia dos 'passos' esta no 'eixo' (unitario), de 0 a 1.
        float Explicada(const std::vector<Vector2>& passos, Vector2 eixo);
        /// Cercado, a reducao de dimensao vira precisao: com kMuitos tiros a ate kPerto (px) dele, o aluno anda a
        /// kPreciso da rapidez em qualquer rumo, ate sobrar menos que kMuitos - 1.
        constexpr float kPerto = 120.0f;
        constexpr int kMuitos = 4;
        constexpr float kPreciso = 0.65f;
        /// Se ele anda com precisao agora, com 'perto' tiros em volta; 'antes', se ja andava.
        bool Cercado(bool antes, int perto);
        /// O que a precisao tira do 'passo'.
        Vector2 Freio(Vector2 passo);
        /// O que o 'passo' ganha no eixo 'eixo' (unitario): (kFator - 1) vezes a parte dele no eixo.
        Vector2 Ganho(Vector2 passo, Vector2 eixo);
        /// A nuvem dos passos, e a PC1 achada nela.
        class Nuvem {
        public:
            /// Mais 'dt' s, em que o aluno andou 'passo' (px). Devolve se a PC1 foi achada agora.
            bool Andar(Vector2 passo, float dt);
            void Esquecer();
            [[nodiscard]] const std::optional<Vector2>& Eixo() const { return mEixo; }
            /// Quanto da janela os passos ja enchem, de 0 a 1.
            [[nodiscard]] float Cheia() const;

        private:
            /// Cada passo, com o tempo dele.
            std::deque<std::pair<float, Vector2>> mPassos;
            float mAndando = 0.0f;
            float mParado = 0.0f;
            std::optional<Vector2> mEixo;
        };
    }

    // ---- O histograma (INF 425): a coluna mais cheia do campo e cortada ----
    namespace Histograma {
        /// O campo vira tantas colunas, e a mais cheia fica marcada: o aluno que fica kDentro s nela a corta.
        /// Marca pela primeira vez aos kPrimeiro s, e de novo kEspera s depois de cada corte; as barras do
        /// corte ficam kBarras s na tela.
        constexpr int kColunas = 8;
        constexpr float kPrimeiro = 4.0f;
        constexpr float kEspera = 8.0f;
        constexpr float kDentro = 0.8f;
        constexpr float kBarras = 1.0f;
        /// So marca uma coluna com tantos tiros ou mais; e a marca fica pelo menos kFica s no lugar, para dar
        /// tempo de chegar.
        constexpr int kMinimo = 3;
        constexpr float kFica = 1.2f;
        /// A coluna de 'x' no campo de 'esquerda' a 'direita' (0 a kColunas - 1).
        int Coluna(float x, float esquerda, float direita);
        /// Quantos 'tiros' (o x de cada um) em cada coluna.
        std::vector<int> Contar(const std::vector<float>& tiros, float esquerda, float direita);
        /// A coluna mais cheia; no empate, a mais perto de 'perto' (a do aluno), e depois a da esquerda.
        /// Sem tiro nenhum, nada.
        std::optional<int> MaisCheia(const std::vector<int>& contas, int perto);
        /// A marca: a coluna, ha quantos segundos esta nela, e ha quantos o aluno esta dentro.
        struct Marca {
            std::optional<int> coluna;
            float desde = 0.0f;
            float dentro = 0.0f;
        };
        /// Mais 'dt' s, com as 'contas' de agora e o aluno na coluna 'doAluno'. Devolve se a coluna marcada e
        /// cortada agora. Com o aluno nela, a marca nao sai do lugar, a menos que os tiros todos saiam.
        bool Andar(Marca& marca, const std::vector<int>& contas, int doAluno, float dt);
        /// A barra aos 't' s: acesa por kBarras depois do ultimo corte, aos 'ultimo' s (negativo: nenhum);
        /// enchendo ate marcar de novo; cheia, marcando.
        Recarga EmT(float t, float ultimo);
    }

    // ---- O bootstrap (INF 425): a amostragem com reposicao - o Ponto Extra gasto volta ----
    namespace Bootstrap {
        /// O primeiro gasto da prova volta para o bolso, e depois um a cada tantos.
        constexpr int kACada = 4;
        /// Se o gasto 'n' da prova (0, 1, 2...) volta.
        bool Volta(int n);
        /// Gastar sorteia uma amostra dos tiros do professor, e ela some: um sim, um nao, na ordem em que estao
        /// em campo. Se o de indice 'i' esta nela.
        bool NaAmostra(std::size_t i);
    }
}

//
// As regras puras dos poderes da INF 425 (o Daniel): a regressao, o outlier, o k-medias, a PCA e o
// histograma. O lado SDL de cada um esta em Scenes/Battle/PoderesDoAluno/, e a previa da carta em
// Previas/INF425.cpp.
//

#pragma once

#include <optional>
#include <utility>
#include <vector>

#include "../../../Motor/Math.h"
#include "../Ritmo.h"

namespace Aprendizados {

    // ---- A regressao (INF 425, o Daniel): a Duvida mira onde a reta diz que o professor vai estar ----
    namespace Regressao {
        /// Uma Duvida do gatilho em cada tanto mira pela reta.
        constexpr int kCadaQuantas = 3;
        bool Mira(int n);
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

    // ---- A PCA (INF 425): o aluno anda mais rapido no eixo em que mais anda ----
    namespace Pca {
        /// A cada 10 s, por 3 s; a espera corre no relogio do poder.
        constexpr Ritmo kRitmo{5.0f, 10.0f, 3.0f};
        /// No eixo principal, tantas vezes mais rapido; no outro, como sempre.
        constexpr float kFator = 1.6f;
        /// O eixo sai dos passos do ultimo tanto (s).
        constexpr float kJanela = 1.0f;
        /// Um passo maior que isto (px) num quadro e um salto (o snapshot, o cache...), e nao andar.
        constexpr float kSalto = 40.0f;
        /// A componente principal dos 'passos' (unitaria; o sinal nao importa): o autovetor do maior
        /// autovalor de soma(p * p^T). Sem passo nenhum, nada.
        std::optional<Vector2> Componente(const std::vector<Vector2>& passos);
        /// O que o 'passo' ganha no eixo 'eixo' (unitario): (kFator - 1) vezes a parte dele no eixo.
        Vector2 Ganho(Vector2 passo, Vector2 eixo);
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
}

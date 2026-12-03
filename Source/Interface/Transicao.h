//
// A troca de tela: a cena velha some em blocos, e a nova aparece do mesmo jeito.
//

#pragma once

/// Um "dissolver" de pixel art: a tela e uma grade de blocos, e cada bloco cobre quando a cobertura
/// passa do limiar dele - um xadrez ordenado (Bayer 4x4) somado a uma varredura da esquerda para a
/// direita, de cima para baixo. Cobre rapido, a cena troca por baixo, e revela um pouco mais devagar.
/// Puro: so numeros. O Game desenha os blocos e congela a cena velha enquanto cobre.
namespace Transicao {

    /// O lado de cada bloco, em pixels de tela: 30 x 20 blocos em 1200 x 800.
    constexpr int kLadoDoBloco = 40;
    /// Quanto tempo leva para cobrir a tela toda, e para revelar a nova.
    constexpr float kParaCobrir = 0.18f;
    constexpr float kParaRevelar = 0.28f;
    /// Quanto do limiar vem do xadrez; o resto e a varredura.
    constexpr float kPesoDoXadrez = 0.6f;

    /// O bloco (coluna, linha) de uma grade 'colunas' x 'linhas' esta coberto com esta cobertura
    /// (0 a 1)? Com 0 nenhum, com 1 todos.
    [[nodiscard]] bool Coberto(int coluna, int linha, int colunas, int linhas, float cobertura);

    /// O andamento de uma troca: parada, cobrindo (ate a tela inteira cobrir) ou revelando.
    class Andamento {
    public:
        enum class Fase { Parada, Cobrindo, Revelando };

        /// Comeca a cobrir, de onde a cobertura estiver (uma troca pedida no meio de uma revelacao
        /// nao pisca).
        void Cobrir();
        /// A cena nova entrou: comeca a revelar, da tela coberta.
        void Revelar();
        void Atualizar(float deltaTime);

        [[nodiscard]] Fase Agora() const { return mFase; }
        /// Cobrindo: a cena velha nao anda nem le botoes.
        [[nodiscard]] bool Cobrindo() const { return mFase == Fase::Cobrindo; }
        /// A tela inteira coberta: a hora de trocar a cena.
        [[nodiscard]] bool Coberta() const { return mFase == Fase::Cobrindo && mCobertura >= 1.0f; }
        [[nodiscard]] float Cobertura() const { return mCobertura; }

    private:
        Fase mFase = Fase::Parada;
        float mCobertura = 0.0f;
    };
}

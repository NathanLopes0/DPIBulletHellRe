//
// A pose do professor na batalha: parado, andando, atacando ou recebendo perguntas.
//

#pragma once

/// Os professores de arte final tem uma folha de animacao (Assets/Teachers/DPIBH<Nome>Animado, de
/// Ferramentas/animar_professores.py): quatro animacoes de quatro quadros, nesta ordem. Esta regra
/// escolhe qual toca, pelo que o professor faz - so o enfeite: nada aqui muda uma colisao, um tiro
/// ou um sorteio, e a linha de base nao muda com ela. Nao conhece SDL, ator nem cena.
namespace PoseDoProfessor {

    enum class Animacao { Parado, Andando, Atacando, Perguntado };

    /// O nome dela na folha: "Idle", "Andando", "Atacando", "Perguntado".
    const char* Nome(Animacao a);

    /// Cada uma tem kQuadros quadros seguidos na folha, a partir de PrimeiroQuadro.
    constexpr int kQuadros = 4;
    int PrimeiroQuadro(Animacao a);

    /// Quadros por segundo: a respiracao e devagar, o passo e o ataque sao rapidos.
    float Ritmo(Animacao a);

    /// O ataque toca uma vez (os quatro quadros, no Ritmo dele) e so volta depois de kEntreAtaques
    /// desde o comeco do anterior: o fluxo continuo de um professor nao o deixa de bracos para cima
    /// a luta inteira.
    constexpr float kDuracaoDoAtaque = 0.5f;
    constexpr float kEntreAtaques = 0.9f;
    /// Cada pergunta ouvida segura a pose por este tempo; o aluno perguntando sem parar a mantem.
    constexpr float kDuracaoDaPergunta = 0.8f;

    /// Andando: a rapidez (suavizada em kSuavizacao segundos) passa de kComecaAAndar, em px/s, e
    /// para abaixo de kParaDeAndar - a folga evita o pisca-pisca de quem anda devagar.
    constexpr float kComecaAAndar = 40.0f;
    constexpr float kParaDeAndar = 15.0f;
    constexpr float kSuavizacao = 0.12f;
    /// Mais que isto num quadro e um salto (o professor que aparece em outro lugar), e nao um passo.
    constexpr float kSalto = 40.0f;

    class Estado {
    public:
        /// O professor soltou um disparo.
        void Atacou();
        /// Uma pergunta do aluno chegou nele, e ele ouviu.
        void FoiPerguntado();
        /// O tempo passa: 'dt' segundos, em que o desenho andou 'andou' pixels.
        void Passar(float dt, float andou);

        /// O ataque, depois a pergunta, depois o passo; sem nada, parado.
        [[nodiscard]] Animacao Agora() const;

    private:
        float mAtaque = 0.0f;               ///< O que falta do ataque.
        float mDesdeOAtaque = kEntreAtaques; ///< Desde o comeco do ultimo.
        float mPergunta = 0.0f;
        float mRapidez = 0.0f;
        bool mAndando = false;
    };
}

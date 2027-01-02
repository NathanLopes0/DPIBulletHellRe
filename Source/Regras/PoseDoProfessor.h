//
// A pose do professor na batalha: parado, andando, atacando ou recebendo perguntas.
//

#pragma once

/// Os professores de arte final tem uma folha de animacao (Assets/Teachers/DPIBH<Nome>Animado)
/// com quatro animacoes; quantos quadros cada uma tem, a folha diz
/// (PosesDaFolha.h). Esta regra escolhe qual toca, pelo que o professor faz - so o enfeite: nada aqui muda uma colisao, um tiro
/// ou um sorteio, e a linha de base nao muda com ela. Nao conhece SDL, ator nem cena.
namespace PoseDoProfessor {

    enum class Animacao { Parado, Andando, Atacando, Perguntado };

    /// O nome dela na folha: "Idle", "Andando", "Atacando", "Perguntado".
    const char* Nome(Animacao a);

    /// Uma folha curta tem ate estes quadros por animacao (a do Ferreira): o ritmo dela e o ataque dela
    /// sao outros.
    constexpr int kFolhaCurta = 4;

    /// Quadros por segundo de uma animacao com 'quadros' quadros na folha: a respiracao e devagar, e o
    /// passo, o ataque e a resposta cabem no tempo deles, tenham os quadros que tiverem.
    float Ritmo(Animacao a, int quadros);

    /// O ataque toca uma vez, em 'duracao' segundos, e so volta depois de 'entre' segundos desde o
    /// comeco do anterior: o fluxo continuo de um professor nao o deixa de bracos para cima a luta
    /// inteira. O da folha comprida prepara, ergue o objeto da materia e arremessa: demora mais.
    struct Ataque {
        float duracao;
        float entre;
    };
    constexpr Ataque kAtaqueCurto{0.5f, 0.9f};
    constexpr Ataque kAtaqueComObjeto{0.72f, 1.6f};
    Ataque AtaqueDe(int quadros);

    /// Parado, a folha comprida da uma volta neste tempo, em segundos.
    constexpr float kDuracaoDaRespiracao = 3.0f;
    /// Um passo com cada perna, em segundos.
    constexpr float kDuracaoDoPasso = 0.5f;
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
        /// 'quadrosDoAtaque': quantos a folha do professor tem no ataque.
        explicit Estado(int quadrosDoAtaque = kFolhaCurta);

        /// O professor soltou um disparo.
        void Atacou();
        /// Uma pergunta do aluno chegou nele, e ele ouviu.
        void FoiPerguntado();
        /// O tempo passa: 'dt' segundos, em que o desenho andou 'andou' pixels.
        void Passar(float dt, float andou);

        /// O ataque, depois a pergunta, depois o passo; sem nada, parado.
        [[nodiscard]] Animacao Agora() const;

    private:
        Ataque mTempos;
        float mAtaque = 0.0f;               ///< O que falta do ataque.
        float mDesdeOAtaque;                ///< Desde o comeco do ultimo.
        float mPergunta = 0.0f;
        float mRapidez = 0.0f;
        bool mAndando = false;
    };
}

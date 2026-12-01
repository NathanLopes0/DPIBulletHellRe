//
// O branco: quem erra demais em pouco tempo fica sem perguntar, ate passar ou ate o parceiro explicar.
//

#pragma once

#include <array>

/// Na dupla (requisitos-coop-2.md, D19 e D20), quem erra kErros questoes em kJanela segundos da
/// branco: nao pergunta, mas continua andando. O branco passa sozinho em kDuracao; o parceiro que
/// fica perto (kAlcance) por kExplicar o explica antes. Os dois de branco, juntos, se lembram da
/// materia devagar (kLembrarJuntos). Depois de sair, kCalma segundos sem branco de novo. Nao conhece
/// aluno, cena nem SDL: quem decide quem esta perto de quem e a batalha.
namespace Branco {

    constexpr int kErros = 3;
    constexpr float kJanela = 6.0f;
    constexpr float kDuracao = 6.0f;
    constexpr float kCalma = 6.0f;
    /// De centro a centro: o parceiro encostado, ou quase.
    constexpr float kAlcance = 90.0f;
    /// O parceiro de cabeca fresca explica depressa; dois de branco se lembram devagar.
    constexpr float kExplicar = 0.8f;
    constexpr float kLembrarJuntos = 2.0f;

    /// Como o branco de um quadro acabou.
    enum class Fim { Nao, Sozinho, Explicado };

    class Estado {
    public:
        /// O aluno errou uma questao em 'agora' (segundos de luta). Devolve se deu branco agora: a
        /// kErros-esima dentro de kJanela, fora de um branco e da calma depois dele.
        bool Errou(float agora);

        /// Um quadro de 'dt' segundos, terminando em 'agora'. 'tempoDaExplicacao' e em quanto tempo
        /// quem esta perto explica a materia inteira - kExplicar, kLembrarJuntos -, ou zero se ninguem
        /// esta perto: a explicacao so anda enquanto ha alguem, e se a pessoa sai, recomeca. Devolve se
        /// o branco acabou neste quadro, e como.
        Fim Avancar(float agora, float dt, float tempoDaExplicacao);

        /// Acaba o branco agora, como se tivesse sido explicado (os dois de branco que se lembraram
        /// juntos saem no mesmo quadro). Sem branco, nada.
        void Acabar(float agora);

        /// Da o branco agora, sem os erros e mesmo na calma: o tutorial da dupla o provoca para o
        /// parceiro aprender a explicar. Devolve se deu (quem ja esta de branco continua).
        bool Forcar();

        [[nodiscard]] bool DeBranco() const { return mResto > 0.0f; }
        /// O que falta para o branco passar sozinho, de 1 (acabou de dar) a 0: o anel que se esvazia.
        [[nodiscard]] float Resto() const { return mResto / kDuracao; }
        /// O quanto a explicacao em curso ja andou, de 0 a 1: o anel que se enche.
        [[nodiscard]] float Explicado() const { return mExplicacao; }

    private:
        void Sair(float agora);

        /// Os instantes dos ultimos erros, numa roda: o mais antigo e o que sai.
        std::array<float, kErros> mErros{};
        int mQuantos = 0;
        int mProximo = 0;
        float mResto = 0.0f;
        float mCalmaAte = -1.0e9f;
        float mExplicacao = 0.0f;
    };
}

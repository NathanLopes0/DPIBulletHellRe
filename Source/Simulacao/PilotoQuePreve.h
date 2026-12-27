//
// O piloto que preve: joga varios futuros no proprio jogo, e fica com o que rende mais nota.
//

#pragma once

#include <cstddef>
#include <random>
#include <vector>

#include "../Motor/Math.h"

class Battle;
class Game;

/// O --piloto preve. De kQuadrosPorOrdem em kQuadrosPorOrdem quadros, o processo do jogo se duplica (fork)
/// uma vez por jogada candidata: cada copia joga uns segundos dela sem desenhar, com as regras de verdade, e
/// conta a nota em que chegou. O jogo de fora segue a melhor. Por isso ele nao conhece materia nenhuma: a
/// gravidade, as bases ou os caramelos entram na conta porque mexem na nota.
///
/// A copia leva junto o sorteio, e ve os tiros que ainda vao sair: e um piloto que conhece o futuro, a prova
/// de que a nota existe, e nao a medida de quem joga. So onde ha fork (Linux e macOS).
class PilotoQuePreve {
public:
    /// O que o piloto faz num pedaco da jogada.
    struct Ordem {
        Vector2 alvo;
        bool segueOChefe = false;   ///< o alvo e o do piloto que desvia (PilotoDoAluno), e nao 'alvo'
        bool desvia = true;         ///< vai desviando dos tiros (Simulacao::Desviar); senao, em linha reta
        bool atira = true;
        bool gasta = false;         ///< aperta o Ponto Extra
    };

    explicit PilotoQuePreve(Game& jogo);

    /// Antes de cada quadro do jogo de fora: na hora de decidir, joga os futuros e troca a jogada.
    void AntesDoQuadro();

    /// A ordem do quadro que vai ser jogado.
    [[nodiscard]] const Ordem& Agora() const;

    /// Se este processo e uma das copias.
    [[nodiscard]] bool NumaCopia() const { return mCopia != nullptr; }
    /// Na copia, a luta se decidiu: conta a nota e acaba com ela. Nao volta.
    [[noreturn]] void AcabarACopia(float nota, int sofridos, bool aprovado);

    /// Quantas vezes o jogo de fora chegou a uma nota diferente da que a copia tinha previsto.
    [[nodiscard]] int Desvios() const { return mDesvios; }

private:
    using Jogada = std::vector<Ordem>;

    /// O que cada copia escreve na memoria que divide com o jogo de fora.
    struct Resultado {
        float valor = 0.0f;
        float notaDaPrimeira = 0.0f;   ///< a nota no fim da primeira ordem, que e a que vai ser jogada
        bool acabou = false;
    };

    [[nodiscard]] Battle* Luta() const;
    void Decidir(const Battle& luta);
    [[nodiscard]] Ordem Sortear(const Battle& luta);
    [[nodiscard]] Jogada JogadaNova(const Battle& luta);
    [[nodiscard]] Jogada Mudar(const Battle& luta, const Jogada& de);
    /// Joga cada uma num processo, 'mProcessos' por vez.
    void Jogar(const std::vector<Jogada>& jogadas, std::size_t desde);
    [[noreturn]] void NaCopia(const Jogada& jogada, Resultado& resultado);

    Game& mJogo;
    std::mt19937 mSorteio;
    std::size_t mProcessos = 1;
    Resultado* mResultados = nullptr;
    Resultado* mCopia = nullptr;
    int mSofridosAntes = 0;
    double mSoma = 0.0;
    int mQuadrosDaCopia = 0;

    Jogada mJogada;
    std::size_t mOrdem = 0;
    int mQuadroDaOrdem = 0;
    float mPrevista = -1.0f;
    int mDesvios = 0;
};

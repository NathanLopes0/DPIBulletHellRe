//
// A musica feita para uma luta: cada parte dela dura o que dura uma fase.
//

#pragma once

#include <deque>
#include <optional>

/// Onde a musica devia estar em cada troca de fase. As duas comecam juntas e andam no mesmo ritmo, mas um engasgo
/// do computador para a luta, e nao a musica.
class PartesDaMusica {
public:
    /// Quanto as duas podem se separar sem se notar (s).
    static constexpr double kFolga = 0.10;

    /// Comeca uma fase de 'duracao' s, com a musica aos 'musica' s. Devolve para onde a levar - o comeco da parte
    /// desta fase - ou nada, se ela ja esta la.
    std::optional<double> Entrar(double duracao, double musica);

private:
    double mInicio = 0.0;    ///< da parte em curso
    double mDuracao = 0.0;   ///< da fase em curso
};

/// O ritmo dela, que e o do relogio da fase: quanto do ultimo instante ele andou. Parado (o hlt), ela para; aos pulsos
/// (o overclock, em que o professor perde tres de cada quatro quadros), ela anda devagar e por igual, e nao engasga
/// junto.
class RitmoDaMusica {
public:
    /// O instante (s): dois ciclos do overclock (Aprendizados::Overclock::kCiclo), e curto para a parada ser uma parada.
    static constexpr float kInstante = 0.14f;

    /// Mais um quadro de 'dt' s, em que o relogio ficou 'parado' ou andou. Devolve o ritmo, de 0 a 1.
    double Andar(float dt, bool parado);

private:
    struct Quadro {
        float dt;
        bool parado;
    };
    std::deque<Quadro> mQuadros;   ///< os do ultimo instante, do mais velho ao de agora
};

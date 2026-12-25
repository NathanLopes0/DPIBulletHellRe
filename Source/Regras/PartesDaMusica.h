//
// A musica feita para uma luta: cada parte dela dura o que dura uma fase.
//

#pragma once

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

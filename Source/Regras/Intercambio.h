//
// O Programa de Intercambio do Vladimir - para onde cada aluno vai, e quando.
//

#pragma once

#include <vector>

#include "../Motor/Math.h"

/// O Vladimir e o professor de linguagens nos dois sentidos - as formais da disciplina e as
/// estrangeiras da diretoria de Relacoes Internacionais.
namespace Intercambio {

    /// Para onde vai cada aluno, na mesma ordem em que eles vieram. Com dois ou mais, cada um vai
    /// para o lugar do seguinte da lista - com dois, e uma troca.
    std::vector<Vector2> Destinos(const std::vector<Vector2>& posicoes, float largura);

    /// O relogio de uma fase com Intercambio.
    struct Relogio {
        float aCada = 0.0f;
        float aviso = 0.0f;
        float t = 0.0f;
    };

    /// O relogio e valido (periodo positivo, aviso menor que o periodo)?
    bool Valido(const Relogio& r);

    /// Anda o relogio. Devolve true no quadro em que a troca acontece.
    bool Avancar(Relogio& r, float deltaTime);

    /// O aviso esta aceso? (do inicio do aviso ate a troca)
    bool Avisando(const Relogio& r);

    // ---- O desenho da troca (EfeitoDaTroca.h) ----

    /// Quanto antes da troca o desenho comeca a crescer: bem antes do aviso do placar.
    inline constexpr float kPreparo = 3.0f;

    /// Quao perto esta a troca: 0 ate faltar 'preparo' segundos, e dai cresce por igual ate 1, no
    /// quadro dela. Num periodo mais curto que 'preparo', cresce o periodo inteiro.
    float Proximidade(const Relogio& r, float preparo = kPreparo);

    /// O pulso do desenho, de 0 a 1, para uma 'proximidade': bate cada vez mais depressa, e chega a
    /// troca aceso.
    float Pulso(float proximidade);

    /// O ponto 'u' (0 a 1) do caminho de 'de' a 'ate': um arco que passa 'altura' px acima da reta.
    Vector2 NoCaminho(const Vector2& de, const Vector2& ate, float altura, float u);
}

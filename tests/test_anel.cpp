//
// A geometria do anel cheio que mira.
//

#include "doctest.h"

#include <cmath>
#include <vector>

#include "../Source/Attacks/Anel.h"

namespace {
    /// Os angulos de um leque da WaveAttack: de central - abertura / 2, um passo de
    /// abertura / (n - 1) por projetil.
    std::vector<float> Leque(const int n, const float central, const float abertura) {
        std::vector<float> a;
        const float passo = n > 1 ? abertura / static_cast<float>(n - 1) : 0.0f;
        for (int i = 0; i < n; ++i) a.push_back(central - abertura / 2.0f + static_cast<float>(i) * passo);
        return a;
    }
}

TEST_CASE("Anel: poe um tiro na direcao do alvo, com n par ou impar, e fecha a volta") {
    for (int n = 2; n <= 20; ++n) {
        CAPTURE(n);
        for (const float alvo : {90.0f, 37.0f, 140.0f}) {
            const auto angulos = Leque(n, Anel::Centro(n, alvo), Anel::Abertura(n));
            bool acertou = false;
            for (const float a : angulos) acertou = acertou || std::fabs(a - alvo) < 1e-3f;
            CHECK(acertou);
            const float volta = angulos.back() - angulos.front() + 360.0f / static_cast<float>(n);
            CHECK(volta == doctest::Approx(360.0f));
        }
    }
}

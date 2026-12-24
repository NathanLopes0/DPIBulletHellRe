//
// A bolha do Ponto Extra que cai: o convite para pegar (BolhaDaEstrela.h).
//

#include "doctest.h"

#include "../Source/Interface/BolhaDaEstrela.h"

namespace B = BolhaDaEstrela;

TEST_CASE("BolhaDaEstrela: parada, ela cabe no colisor da estrela") {
    constexpr float kColisor = 32.0f;   // ExtraPointItem: a folha de 16 px na escala 2
    for (float t = 0.0f; t < 2.0f * B::kPeriodo; t += 0.05f) CHECK(B::Raio(t) <= kColisor);
}

TEST_CASE("BolhaDaEstrela: os brilhos andam para dentro, e acendem chegando") {
    for (int k = 0; k < B::kBrilhos; ++k) {
        int voltas = 0;
        for (float t = 0.0f; t < 2.0f * B::kChegaEm; t += 0.02f) {
            const B::Brilho antes = B::Chegando(k, t), depois = B::Chegando(k, t + 0.02f);
            CHECK(antes.onde.Length() <= B::kDeLonge + 0.01f);
            CHECK(antes.onde.Length() >= B::kRaio);
            if (depois.onde.Length() > antes.onde.Length()) {
                ++voltas;   // chegou, e nasce de novo longe, apagado
                CHECK(depois.aceso < 0.1f);
            } else {
                CHECK(depois.aceso >= antes.aceso);
            }
        }
        CHECK(voltas >= 1);
        CHECK(voltas <= 3);
    }
}

TEST_CASE("BolhaDaEstrela: so chama quem esta perto, e se estica so para o lado dele") {
    CHECK(B::Chamado(B::kChamaDe + 1.0f) == 0.0f);
    CHECK(B::Chamado(B::kChamaToda) == doctest::Approx(1.0f));
    CHECK(B::Chamado(200.0f) > 0.0f);
    CHECK(B::Chamado(200.0f) < 1.0f);

    const Vector2 direita(1.0f, 0.0f);
    CHECK(B::Borda(0.0f, 0.0f, direita, 1.0f).x == doctest::Approx(B::kRaio + B::kEstica));
    CHECK(B::Borda(0.0f, Math::Pi, direita, 1.0f).x == doctest::Approx(-B::kRaio));
    CHECK(B::Borda(0.0f, 0.0f, direita, 0.0f).x == doctest::Approx(B::kRaio));
}

TEST_CASE("BolhaDaEstrela: o fio anda da estrela para o aluno") {
    CHECK(B::NoFio(0, 0.0f) >= B::kRaio);
    CHECK(B::NoFio(0, 0.1f) > B::NoFio(0, 0.0f));
    CHECK(B::NoFio(1, 0.1f) - B::NoFio(0, 0.1f) == doctest::Approx(B::kEntreOsDoFio));
}

//
// O balanco do corpo (Source/Regras/Balanco.h).
//

#include "doctest.h"

#include "../Source/Regras/Balanco.h"

namespace {
    constexpr Balanco::Medidas kMedidas{6.0f, 300.0f, 0.05f, 2.0f, 0.04f, 2.0f};

    /// Anda 'segundos' a 'rapidez' px/s para o lado, em quadros de 'dt'.
    void Andar(Balanco& b, const float segundos, const float rapidez, const float dt = 1.0f / 60.0f) {
        for (float t = 0.0f; t < segundos - dt / 2.0f; t += dt) b.Passar(dt, rapidez * dt, rapidez < 0 ? -rapidez * dt : rapidez * dt);
    }
}

TEST_CASE("Balanco: inclina para o lado em que anda, ate o limite, e volta") {
    Balanco b(kMedidas);
    Andar(b, 0.5f, 300.0f);
    CHECK(b.Inclinacao() == doctest::Approx(6.0f).epsilon(0.01));
    // Mais depressa que a cheia nao passa do limite; devagar, inclina menos.
    Andar(b, 0.5f, 900.0f);
    CHECK(b.Inclinacao() <= 6.0f);
    Andar(b, 0.5f, -150.0f);
    CHECK(b.Inclinacao() == doctest::Approx(-3.0f).epsilon(0.01));
    Andar(b, 0.5f, 0.0f);
    CHECK(b.Inclinacao() == doctest::Approx(0.0f).epsilon(0.01));
}

TEST_CASE("Balanco: a virada passa pelo meio, igual em qualquer taxa de quadros") {
    Balanco a(kMedidas), b(kMedidas);
    Andar(a, 0.1f, 300.0f, 0.02f);
    Andar(b, 0.1f, 300.0f, 0.01f);
    CHECK(a.Inclinacao() == doctest::Approx(b.Inclinacao()).epsilon(0.001));
    CHECK(a.Inclinacao() < 6.0f);
    const float antes = a.Inclinacao();
    Andar(a, 0.02f, -300.0f, 0.02f);
    CHECK(a.Inclinacao() < antes);
    CHECK(a.Inclinacao() > -6.0f);
}

TEST_CASE("Balanco: o salto nao inclina") {
    Balanco b(kMedidas);
    b.Passar(1.0f / 60.0f, 110.0f, 110.0f);
    CHECK(b.Inclinacao() == 0.0f);
}

TEST_CASE("Balanco: o recuo vem inteiro e some sozinho") {
    Balanco b(kMedidas);
    CHECK(b.Recuo() == 0.0f);
    b.Golpear();
    CHECK(b.Recuo() == 2.0f);
    Andar(b, 0.2f, 0.0f);
    CHECK(b.Recuo() < 0.05f);
}

TEST_CASE("Balanco: so respira parado, e so quem tem respiro") {
    Balanco b(kMedidas), mudo(Balanco::Medidas{6.0f, 300.0f, 0.05f, 2.0f, 0.04f, 0.0f});
    Andar(b, Balanco::kEsperaDoRespiro + 0.75f * Balanco::kCiclo, 0.0f);
    CHECK(b.Respiro() == 2.0f);
    Andar(b, 0.5f * Balanco::kCiclo, 0.0f);
    CHECK(b.Respiro() == 0.0f);
    Andar(b, 0.5f * Balanco::kCiclo, 0.0f);
    CHECK(b.Respiro() == 2.0f);
    Andar(b, 0.05f, 300.0f);
    CHECK(b.Respiro() == 0.0f);
    Andar(mudo, Balanco::kEsperaDoRespiro + 0.75f * Balanco::kCiclo, 0.0f);
    CHECK(mudo.Respiro() == 0.0f);
}

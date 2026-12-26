//
// O Programa de Intercambio: para onde cada aluno vai, e quando.
//

#include "doctest.h"

#include "../Source/Regras/Intercambio.h"

#include <vector>

// A parte que da para testar de uma mecanica que mexe nos jogadores.

TEST_CASE("Intercambio: em dupla, um vai para o lugar do outro") {
    const auto d = Intercambio::Destinos({Vector2(300, 682), Vector2(900, 650)}, 1200.0f);
    REQUIRE(d.size() == 2);
    CHECK(d[0].x == doctest::Approx(900.0f));
    CHECK(d[0].y == doctest::Approx(650.0f));
    CHECK(d[1].x == doctest::Approx(300.0f));
    CHECK(d[1].y == doctest::Approx(682.0f));
}

TEST_CASE("Intercambio: sozinho, o aluno vai para o espelho e fica na mesma altura") {

    // O espelho e da largura, e nao do centro do aluno: x vira largura - x.
    const auto d = Intercambio::Destinos({Vector2(200, 682)}, 1200.0f);
    REQUIRE(d.size() == 1);
    CHECK(d[0].x == doctest::Approx(1000.0f));
    CHECK(d[0].y == doctest::Approx(682.0f));

    const auto meio = Intercambio::Destinos({Vector2(600, 500)}, 1200.0f);
    CHECK(meio[0].x == doctest::Approx(600.0f));
}

TEST_CASE("Intercambio: sem aluno, nao ha destino") {
    CHECK(Intercambio::Destinos({}, 1200.0f).empty());
}

TEST_CASE("Intercambio: a troca acontece a cada periodo, e o aviso acende antes") {

    Intercambio::Relogio r;
    r.aCada = 8.0f;
    r.aviso = 1.5f;

    // Ate 6,5s, nada.
    CHECK_FALSE(Intercambio::Avancar(r, 6.4f));
    CHECK_FALSE(Intercambio::Avisando(r));

    // De 6,5s ate a troca, o aviso fica aceso.
    CHECK_FALSE(Intercambio::Avancar(r, 0.2f));
    CHECK(Intercambio::Avisando(r));

    // Aos 8s, a troca - e o aviso apaga no mesmo quadro.
    CHECK(Intercambio::Avancar(r, 1.5f));
    CHECK_FALSE(Intercambio::Avisando(r));

    // A segunda troca e 8s depois da primeira, e nao 8s depois do quadro em que ela foi notada.
    CHECK(r.t == doctest::Approx(0.1f));
    CHECK_FALSE(Intercambio::Avancar(r, 7.85f));
    CHECK(Intercambio::Avancar(r, 0.05f));
}

TEST_CASE("Intercambio: um relogio invalido nunca troca nem avisa") {

    // Aviso do tamanho do periodo seria um aviso aceso para sempre.
    for (const auto& r0 : {Intercambio::Relogio{8.0f, 8.0f, 0.0f},
                           Intercambio::Relogio{0.0f, 0.0f, 0.0f},
                           Intercambio::Relogio{8.0f, -1.0f, 0.0f}}) {
        auto r = r0;
        CAPTURE(r.aCada);
        CAPTURE(r.aviso);
        CHECK_FALSE(Intercambio::Valido(r));
        CHECK_FALSE(Intercambio::Avancar(r, 100.0f));
        CHECK_FALSE(Intercambio::Avisando(r));
    }
}

TEST_CASE("Intercambio: a proximidade cresce por igual ate a troca, e recomeca do zero") {
    Intercambio::Relogio r{8.0f, 1.5f, 0.0f};
    CHECK(Intercambio::Proximidade(r, 3.0f) == doctest::Approx(0.0f));
    r.t = 5.0f;
    CHECK(Intercambio::Proximidade(r, 3.0f) == doctest::Approx(0.0f));
    r.t = 6.5f;
    CHECK(Intercambio::Proximidade(r, 3.0f) == doctest::Approx(0.5f));
    r.t = 7.999f;
    CHECK(Intercambio::Proximidade(r, 3.0f) > 0.99f);
    REQUIRE(Intercambio::Avancar(r, 0.01f));
    CHECK(Intercambio::Proximidade(r, 3.0f) == doctest::Approx(0.0f));

    // Um periodo mais curto que o preparo, e um relogio que nunca troca.
    CHECK(Intercambio::Proximidade({2.0f, 0.5f, 1.0f}, 3.0f) == doctest::Approx(0.5f));
    CHECK(Intercambio::Proximidade({}, 3.0f) == doctest::Approx(0.0f));
}

TEST_CASE("Intercambio: o pulso acelera, e chega a troca aceso") {
    int primeira = 0, segunda = 0;
    bool subindo = true;
    float antes = Intercambio::Pulso(0.0f);
    CHECK(antes == doctest::Approx(0.0f));
    for (int k = 1; k <= 1000; ++k) {
        const float p = static_cast<float>(k) / 1000.0f;
        const float agora = Intercambio::Pulso(p);
        if (subindo && agora < antes) ++(p < 0.5f ? primeira : segunda);
        subindo = agora >= antes;
        antes = agora;
    }
    CHECK(segunda > primeira);
    CHECK(Intercambio::Pulso(1.0f) == doctest::Approx(1.0f));
}

TEST_CASE("Intercambio: o caminho sai do aluno, chega no destino e passa por cima") {
    const Vector2 de(200, 680), ate(1000, 600);
    CHECK(Intercambio::NoCaminho(de, ate, 46.0f, 0.0f).x == doctest::Approx(200.0f));
    CHECK(Intercambio::NoCaminho(de, ate, 46.0f, 1.0f).y == doctest::Approx(600.0f));
    const Vector2 meio = Intercambio::NoCaminho(de, ate, 46.0f, 0.5f);
    CHECK(meio.x == doctest::Approx(600.0f));
    CHECK(meio.y == doctest::Approx(594.0f));
}

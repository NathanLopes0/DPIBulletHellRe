//
// Os agravantes do semestre (requisitos-semestre.md, S7): as regras puras de Curso/Agravantes.
//

#include "doctest.h"

#include "../Source/Curso/Agravantes/Agravantes.h"

TEST_CASE("Agravantes: cada materia com o dela, os niveis e os derrubaveis") {
    CHECK(Agravantes::DaMateria("INF420") == Agravantes::Id::MapaDeCalor);
    CHECK_FALSE(Agravantes::DaMateria("INF491").has_value());
    CHECK_FALSE(Agravantes::DaMateria("").has_value());
    CHECK(Agravantes::Nivel(0) == 1);
    CHECK(Agravantes::Nivel(2) == 2);
    CHECK(Agravantes::Nivel(7) == 3);
    // Um em cada tres e derrubavel: o terceiro, o sexto...
    CHECK_FALSE(Agravantes::Derrubavel(0));
    CHECK_FALSE(Agravantes::Derrubavel(1));
    CHECK(Agravantes::Derrubavel(2));
    CHECK(Agravantes::Derrubavel(5));
}

TEST_CASE("Agravantes: o mapa de calor aprende onde o aluno fica, e esquece aos poucos") {
    namespace M = Agravantes::MapaDeCalor;
    // Cada nivel tem mais tiros, mais rapidos, mais vezes.
    for (int n = 1; n < 3; ++n) {
        CHECK(M::Periodo(n + 1) < M::Periodo(n));
        CHECK(M::Tiros(n + 1) > M::Tiros(n));
        CHECK(M::Rapidez(n + 1) > M::Rapidez(n));
    }
    M::Mapa mapa;
    CHECK_FALSE(mapa.MaisQuente().has_value());
    mapa.Aquecer(2, 3, 1.0f);
    CHECK(mapa.Calor(2, 3) == doctest::Approx(1.0f));
    REQUIRE(mapa.MaisQuente().has_value());
    CHECK(*mapa.MaisQuente() == std::make_pair(2, 3));
    // Uma meia-vida depois, o calor de antes caiu pela metade, e a celula nova e a mais quente.
    mapa.Aquecer(0, 0, M::kMeiaVida);
    CHECK(mapa.Calor(2, 3) == doctest::Approx(0.5f));
    CHECK(*mapa.MaisQuente() == std::make_pair(0, 0));
    // Fora da grade, nada aquece; e nada se le.
    mapa.Aquecer(M::kColunas, 0, 100.0f);
    CHECK(mapa.Calor(M::kColunas, 0) == 0.0f);
    CHECK(*mapa.MaisQuente() == std::make_pair(0, 0));
    // A celula de um ponto, presa dentro da grade.
    const Vector2 minimo(0.0f, 0.0f);
    const Vector2 maximo(800.0f, 600.0f);
    CHECK(M::Celula(Vector2(0.0f, 0.0f), minimo, maximo) == std::make_pair(0, 0));
    CHECK(M::Celula(Vector2(150.0f, 250.0f), minimo, maximo) == std::make_pair(1, 2));
    CHECK(M::Celula(Vector2(900.0f, -5.0f), minimo, maximo) == std::make_pair(M::kColunas - 1, 0));
    CHECK(M::Celula(Vector2(799.0f, 599.0f), minimo, maximo) == std::make_pair(M::kColunas - 1, M::kLinhas - 1));
}

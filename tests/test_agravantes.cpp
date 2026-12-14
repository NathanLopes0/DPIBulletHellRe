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

TEST_CASE("Agravantes: o overfitting mira o caminho que o aluno acabou de fazer") {
    namespace O = Agravantes::Overfitting;
    CHECK(Agravantes::DaMateria("INF425") == Agravantes::Id::Overfitting);
    for (int n = 1; n < 3; ++n) {
        CHECK(O::Periodo(n + 1) < O::Periodo(n));
        CHECK(O::Tiros(n + 1) > O::Tiros(n));
        CHECK(O::Rapidez(n + 1) > O::Rapidez(n));
    }
    O::Caminho c;
    CHECK(c.Escolher(0.0f, 3).empty());
    // Um ponto a cada kPasso, so os do ultimo kJanela.
    for (int k = 0; k <= 40; ++k) c.Guardar(0.1f * static_cast<float>(k), Vector2(10.0f * static_cast<float>(k), 0.0f));
    CHECK(c.Tamanho() <= static_cast<std::size_t>(O::kJanela / O::kPasso) + 1);
    // Aos 4 s, contam os de 1 a 3 s: tres espalhados, do mais velho ao mais novo que conta.
    const std::vector<Vector2> tres = c.Escolher(4.0f, 3);
    REQUIRE(tres.size() == 3u);
    CHECK(tres.front().x >= 100.0f);
    CHECK(tres.back().x <= 300.0f);
    CHECK(tres.front().x < tres[1].x);
    CHECK(tres[1].x < tres.back().x);
    // Logo depois de chegar, nada conta ainda.
    O::Caminho novo;
    novo.Guardar(5.0f, Vector2(1.0f, 1.0f));
    CHECK(novo.Escolher(5.5f, 3).empty());
    CHECK(novo.Escolher(6.0f, 3).size() == 1u);
    // A parede mais perto; no meio, a da esquerda.
    CHECK(O::Parede(100.0f, 0.0f, 800.0f) == -1);
    CHECK(O::Parede(700.0f, 0.0f, 800.0f) == 1);
    CHECK(O::Parede(400.0f, 0.0f, 800.0f) == -1);
}

//
// Por onde a luz corre na selecao de fases (Curso/CaminhoDaGrade.h) e o carimbo da matricula (Interface/Carimbo.h).
//

#include "doctest.h"

#include <cmath>
#include <vector>

#include "../Source/Curso/CaminhoDaGrade.h"
#include "../Source/Interface/Carimbo.h"
#include "../Source/Interface/Confirmacao.h"

using namespace CaminhoDaGrade;

namespace {
    // Tres colunas. A primeira tem os botoes 0 (y 100) e 1 (y 300), a segunda o 2 (y 200), e a terceira o 3 (y 200)
    // e o 4 (y 400). O tronco 0 esta em x 200, e o tronco 1 em x 400; cada ramo tem 50 px.
    const std::vector<Ramo> kRamos = {
        {0, 0, {150, 100}, 200}, {0, 1, {150, 300}, 200}, {0, 2, {250, 200}, 200},
        {1, 2, {350, 200}, 400}, {1, 3, {450, 200}, 400}, {1, 4, {450, 400}, 400},
    };

    /// Se cada fio comeca onde o anterior termina, no lugar e na distancia.
    bool SemEmenda(const std::vector<Fio>& c) {
        for (size_t i = 1; i < c.size(); ++i) {
            if (c[i].de.x != c[i - 1].ate.x || c[i].de.y != c[i - 1].ate.y) return false;
            if (c[i].inicio != doctest::Approx(c[i - 1].inicio + c[i - 1].Comprimento())) return false;
        }
        return true;
    }
}

TEST_CASE("caminho: de uma materia a outra, a luz vai da ponta de uma a ponta da outra sem falha") {
    const auto c = Rota(kRamos, 0, 2);
    REQUIRE(c.size() == 3u);
    CHECK(SemEmenda(c));
    CHECK(c.front().de.x == 150.0f);
    CHECK(c.back().ate.x == 250.0f);
    CHECK(c.back().ate.y == 200.0f);
    CHECK(Alcance(c) == doctest::Approx(50.0f + 100.0f + 50.0f));
    // E de volta, pelo mesmo caminho.
    const auto volta = Rota(kRamos, 2, 0);
    CHECK(SemEmenda(volta));
    CHECK(volta.front().de.x == 250.0f);
    CHECK(volta.back().ate.y == 100.0f);
    CHECK(Alcance(volta) == doctest::Approx(Alcance(c)));
}

TEST_CASE("caminho: na mesma coluna ela da a volta pelo tronco da direita") {
    const auto c = Rota(kRamos, 0, 1);
    REQUIRE(c.size() == 3u);
    CHECK(c[1].de.x == 200.0f);
    CHECK(Alcance(c) == doctest::Approx(50.0f + 200.0f + 50.0f));
}

TEST_CASE("caminho: na mesma altura, o tronco e so a emenda dos dois ramos") {
    const auto c = Rota(kRamos, 2, 3);
    REQUIRE(c.size() == 3u);
    CHECK(SemEmenda(c));
    CHECK(c[1].Comprimento() == 0.0f);
    CHECK(Alcance(c) == doctest::Approx(100.0f));
}

TEST_CASE("caminho: sem tronco comum, ou ao abrir a tela, nao ha caminho") {
    CHECK(Rota(kRamos, 0, 3).empty());
    CHECK(Rota(kRamos, -1, 2).empty());
    CHECK(Rota(kRamos, 2, 2).empty());
    CHECK(Alcance({}) == 0.0f);
}

TEST_CASE("caminho: o que a materia abre acende so para a frente, e so ate quem pede por ela") {
    // O 2 abre o 3 (na altura dele) e o 4 (200 px abaixo).
    const auto dois = Adiante(kRamos, 2, {3, 4});
    REQUIRE(dois.size() == 4u);   // o ramo dele, o tronco para baixo, e os dois ramos
    CHECK(dois.front().de.x == 350.0f);
    CHECK(Alcance(dois) == doctest::Approx(50.0f + 200.0f + 50.0f));
    // So o 3: o tronco nao desce ate o 4.
    const auto um = Adiante(kRamos, 2, {3});
    REQUIRE(um.size() == 3u);
    CHECK(Alcance(um) == doctest::Approx(100.0f));
    // Do meio, o tronco vai para os dois lados.
    const std::vector<Ramo> aberto = {{0, 0, {50, 200}, 100}, {0, 1, {150, 100}, 100}, {0, 2, {150, 300}, 100}};
    CHECK(Adiante(aberto, 0, {1, 2}).size() == 5u);
    // Quem nao abre nada, e quem esta em outro tronco.
    CHECK(Adiante(kRamos, 3, {}).empty());
    CHECK(Adiante(kRamos, 0, {4}).empty());
}

TEST_CASE("caminho: o pulso parte e chega sem salto, e a cauda se recolhe em quem chegou") {
    const float alcance = 300.0f;
    CHECK(PulsoEm(0.0f, alcance).cabeca == 0.0f);
    float antes = 0.0f;
    float maiorPasso = 0.0f;
    for (float t = 0.0f; t <= Duracao(alcance); t += 1.0f / 60.0f) {
        const Pulso p = PulsoEm(t, alcance);
        CHECK(p.cabeca >= antes);
        CHECK(p.cauda <= p.cabeca);
        maiorPasso = std::max(maiorPasso, p.cabeca - antes);
        antes = p.cabeca;
    }
    CHECK(maiorPasso < alcance * 0.15f);
    // No meio da ida o risco tem corpo: a cauda ainda esta la atras.
    const Pulso meio = PulsoEm(kAtrasoDaCauda, alcance);
    CHECK(meio.cabeca - meio.cauda > alcance * 0.5f);
    const Pulso fim = PulsoEm(Duracao(alcance), alcance);
    CHECK(fim.cabeca == doctest::Approx(alcance));
    CHECK(fim.cauda == doctest::Approx(alcance));
    CHECK(Brilho(fim, alcance) == 0.0f);
    // O caminho comprido leva mais, e nenhum leva tempo demais: o cursor troca a cada 0,2 s.
    CHECK(Ida(50.0f) == kIdaMinima);
    CHECK(Ida(5000.0f) == kIdaMaxima);
}

TEST_CASE("caminho: o risco e mais claro na cabeca, e so existe entre ela e a cauda") {
    const Pulso p{200.0f, 100.0f};
    CHECK(Brilho(p, 200.0f) == doctest::Approx(1.0f));
    CHECK(Brilho(p, 150.0f) == doctest::Approx(0.5f));
    CHECK(Brilho(p, 99.0f) == 0.0f);
    CHECK(Brilho(p, 201.0f) == 0.0f);
}

TEST_CASE("caminho: a luz do que a materia abre cresce a partir dela, enche o caminho e fica") {
    const float alcance = 300.0f;
    CHECK(BrilhoAdiante(-0.1f, 0.0f, alcance) == 0.0f);   // ainda espera o risco chegar
    CHECK(BrilhoAdiante(kCrescer / 2.0f, 10.0f, alcance) > 0.9f);
    CHECK(BrilhoAdiante(kCrescer / 2.0f, 290.0f, alcance) == 0.0f);
    CHECK(BrilhoAdiante(kCrescer, alcance, alcance) == doctest::Approx(1.0f));
    for (float t = kCrescer; t < 6.0f; t += 0.1f) CHECK(BrilhoAdiante(t, 150.0f, alcance) >= 0.7f);
}

TEST_CASE("carimbo: cai, bate no tamanho certo, e tudo cabe na espera") {
    CHECK(Carimbo::Escala(0.0f) == 0.0f);
    CHECK(Carimbo::Escala(Carimbo::kCai) == doctest::Approx(Carimbo::kNoAr));
    CHECK(Carimbo::Escala(Carimbo::kBate - 0.001f) == doctest::Approx(1.0f).epsilon(0.03));
    CHECK(Carimbo::Escala(Carimbo::kBate) < 1.0f);   // espreme
    CHECK(Carimbo::Escala(Carimbo::kDuracao) == doctest::Approx(1.0f).epsilon(0.001));
    CHECK(Carimbo::Respingo(Carimbo::kBate - 0.01f) < 0.0f);
    CHECK(Carimbo::kBate + Carimbo::kVidaDoRespingo < Carimbo::kDuracao);
    CHECK(Carimbo::kDuracao < 1.0f);
}

TEST_CASE("carimbo: com uma espera maior a acao demora mais, mas o pisca continua curto") {
    int vezes = 0;
    Confirmacao c;
    c.Comecar([&] { ++vezes; }, Carimbo::kDuracao);
    CHECK(c.Clarao());
    c.Atualizar(Confirmacao::kDuracao + Confirmacao::kPiscada * 0.5f);
    CHECK(vezes == 0);
    CHECK(c.Andando());
    for (float t = c.Tempo(); t < Carimbo::kDuracao; t += 0.02f) CHECK_FALSE(Confirmacao::ClaraoEm(t));
    c.Atualizar(Carimbo::kDuracao);
    CHECK(vezes == 1);
    // A seguinte volta a espera de sempre.
    c.Comecar([&] { ++vezes; });
    c.Atualizar(Confirmacao::kDuracao);
    CHECK(vezes == 2);
}

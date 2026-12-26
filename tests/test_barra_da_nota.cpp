//
// A barra da nota e a tela de carregamento: o que elas mostram a cada quadro.
//

#include "doctest.h"

#include "../Source/Interface/BarraDaNota.h"
#include "../Source/Interface/Carregamento.h"

TEST_CASE("BarraDaNota: o preenchimento corre atras da nota e chega nela") {
    BarraDaNota::Estado e = BarraDaNota::Comecar(40.0f);
    CHECK(e.mostrada == doctest::Approx(40.0f));
    BarraDaNota::Avancar(e, 50.0f, 0.016f);
    CHECK(e.mostrada > 40.0f);
    CHECK(e.mostrada < 50.0f);            // nao salta
    CHECK(e.brilho > 0.9f);               // subiu: o clarao
    for (int i = 0; i < 120; ++i) BarraDaNota::Avancar(e, 50.0f, 0.016f);
    CHECK(e.mostrada == doctest::Approx(50.0f));
    CHECK(e.brilho == doctest::Approx(0.0f));
}

TEST_CASE("BarraDaNota: a cor do cheio diz se o aluno esta passando") {
    for (const float n : {0.0f, 20.0f, 39.99f}) {
        CAPTURE(n);
        const auto c = BarraDaNota::Cor(n);
        CHECK(c.r >= 100);
        CHECK(static_cast<int>(c.g) + c.b == 0);
    }
    // Na prova final, amarelo: verde e vermelho juntos.
    for (const float n : {40.0f, 50.0f, 59.99f}) {
        CAPTURE(n);
        const auto c = BarraDaNota::Cor(n);
        CHECK(c.r > c.g);
        CHECK(c.g >= 139);
        CHECK(c.b == 0);
    }
    for (const float n : {60.0f, 80.0f, 99.99f}) {
        CAPTURE(n);
        const auto c = BarraDaNota::Cor(n);
        CHECK(c.g > 230);
        CHECK(c.g > c.r);
    }
    // Os tons de sempre, no comeco de cada faixa e a um quarto dela.
    struct Tom { float nota; int r, g, b; };
    for (const Tom& t : {Tom{0.0f, 100, 0, 0}, Tom{10.0f, 138, 0, 0}, Tom{40.0f, 180, 150, 0}, Tom{45.0f, 198, 147, 0},
                         Tom{60.0f, 144, 238, 144}, Tom{70.0f, 108, 242, 140}}) {
        CAPTURE(t.nota);
        const auto c = BarraDaNota::Cor(t.nota);
        CHECK(c.r == t.r);
        CHECK(c.g == t.g);
        CHECK(c.b == t.b);
    }
    // E a nota cheia e dourada, e nao mais um verde.
    const auto cheia = BarraDaNota::Cor(100.0f);
    CHECK(cheia.r == 255);
    CHECK(cheia.g > 180);
    CHECK(cheia.b < 60);
}

TEST_CASE("BarraDaNota: a queda deixa um rastro parado, que depois encolhe ate a nota") {
    BarraDaNota::Estado e = BarraDaNota::Comecar(70.0f);
    BarraDaNota::Avancar(e, 62.0f, 0.016f);
    CHECK(e.rastro == doctest::Approx(70.0f));
    CHECK(e.tremor > 0.9f);
    // Parado no comeco...
    for (int i = 0; i < 10; ++i) BarraDaNota::Avancar(e, 62.0f, 0.016f);
    CHECK(e.rastro == doctest::Approx(70.0f));
    // ...e depois some.
    for (int i = 0; i < 120; ++i) BarraDaNota::Avancar(e, 62.0f, 0.016f);
    CHECK(e.rastro == doctest::Approx(62.0f));
    CHECK(e.tremor == doctest::Approx(0.0f));
    // O rastro nunca fica atras do preenchimento.
    BarraDaNota::Avancar(e, 80.0f, 0.016f);
    CHECK(e.rastro >= e.mostrada);
}

TEST_CASE("BarraDaNota: duas quedas seguidas guardam o rastro da primeira, e a queda pequena nao sacode") {
    BarraDaNota::Estado e = BarraDaNota::Comecar(80.0f);
    BarraDaNota::Avancar(e, 75.0f, 0.016f);
    BarraDaNota::Avancar(e, 70.0f, 0.016f);
    CHECK(e.rastro == doctest::Approx(80.0f));
    BarraDaNota::Estado f = BarraDaNota::Comecar(80.0f);
    BarraDaNota::Avancar(f, 79.9f, 0.016f);
    CHECK(f.tremor == doctest::Approx(0.0f));
    CHECK(BarraDaNota::X(50.0f, 1000) == doctest::Approx(500.0f));
    CHECK(BarraDaNota::X(150.0f, 1000) == doctest::Approx(1000.0f));
    CHECK(BarraDaNota::X(-5.0f, 1000) == doctest::Approx(0.0f));
}

TEST_CASE("BarraDaNota: os raios da nota cheia andam para a direita e nao fogem da altura da barra") {
    constexpr int kLargura = 1000, kAltura = 28;
    for (int r = 0; r < BarraDaNota::kRaios; ++r) {
        for (int q = 0; q < 600; ++q) {
            const auto raio = BarraDaNota::Raio(r, static_cast<float>(q) * 0.016f, kLargura, kAltura);
            for (std::size_t i = 0; i < raio.size(); ++i) {
                CHECK(raio[i].y >= -BarraDaNota::kSobraDoRaio);
                CHECK(raio[i].y <= static_cast<float>(kAltura) + BarraDaNota::kSobraDoRaio);
                if (i > 0) CHECK(raio[i].x > raio[i - 1].x);
            }
        }
    }
    const auto antes = BarraDaNota::Raio(1, 0.10f, kLargura, kAltura);
    const auto depois = BarraDaNota::Raio(1, 0.20f, kLargura, kAltura);
    CHECK(depois[0].x > antes[0].x);
    CHECK(depois[3].y != doctest::Approx(antes[3].y));   // muda de forma
}

TEST_CASE("BarraDaNota: o 100 perdido aparece inteiro, racha, cai e some") {
    CHECK(BarraDaNota::QuebraDoCem(-1.0f).opacidade == doctest::Approx(0.0f));
    const auto inteiro = BarraDaNota::QuebraDoCem(0.1f);
    CHECK(inteiro.opacidade == doctest::Approx(1.0f));
    CHECK(inteiro.afastamento == doctest::Approx(0.0f));
    const auto rachado = BarraDaNota::QuebraDoCem(BarraDaNota::kRachaEm + 0.01f);
    CHECK(rachado.afastamento > 0.0f);
    const auto caindo = BarraDaNota::QuebraDoCem(BarraDaNota::kDuracaoDaQuebra - 0.05f);
    CHECK(caindo.queda > rachado.queda);
    CHECK(caindo.opacidade < rachado.opacidade);
    CHECK(BarraDaNota::QuebraDoCem(BarraDaNota::kDuracaoDaQuebra).opacidade == doctest::Approx(0.0f));
}

TEST_CASE("Carregamento: a barra nao enche num piscar, segura cheia, e o veu some depois") {
    Carregamento::Estado e;
    // O carregamento de verdade acaba de uma vez...
    Carregamento::Avancar(e, 1.0f, 0.016f);
    CHECK(e.mostrado < 0.1f);             // ...mas a barra anda no ritmo dela
    CHECK_FALSE(Carregamento::Pronto(e));
    CHECK(Carregamento::Opacidade(e) == doctest::Approx(1.0f));
    float t = 0.016f;
    while (!Carregamento::Pronto(e) && t < 5.0f) { Carregamento::Avancar(e, 1.0f, 0.016f); t += 0.016f; }
    CHECK(t >= 0.7f + Carregamento::kSegura - 0.05f);   // vazia a cheia, e cheia um instante
    CHECK(Carregamento::Opacidade(e) == doctest::Approx(1.0f).epsilon(0.1));
    CHECK_FALSE(Carregamento::Acabou(e));
    while (!Carregamento::Acabou(e) && t < 5.0f) { Carregamento::Avancar(e, 1.0f, 0.016f); t += 0.016f; }
    CHECK(Carregamento::Opacidade(e) == doctest::Approx(0.0f));
}

TEST_CASE("Carregamento: a barra nunca passa do progresso de verdade") {
    Carregamento::Estado e;
    for (int i = 0; i < 200; ++i) Carregamento::Avancar(e, 0.4f, 0.016f);
    CHECK(e.mostrado == doctest::Approx(0.4f));
    CHECK_FALSE(Carregamento::Pronto(e));
    CHECK(e.cheia < 0.0f);
}

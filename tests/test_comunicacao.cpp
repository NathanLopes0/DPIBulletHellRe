//
// A comunicacao minima da dupla: o sinal do Botao 3 e o "valeu" de quem foi coberto.
//

#include "doctest.h"

#include <set>

#include "../Source/Interface/Comunicacao.h"

using namespace Comunicacao;

TEST_CASE("Comunicacao: o primeiro sinal sai sempre, e o proximo so depois da espera") {
    CHECK(PodeSinalizar(0.0f, kNuncaSinalizou));
    CHECK(PodeSinalizar(42.0f, kNuncaSinalizou));
    CHECK_FALSE(PodeSinalizar(10.0f + kEsperaDoSinal * 0.5f, 10.0f));
    CHECK(PodeSinalizar(10.0f + kEsperaDoSinal, 10.0f));
}

TEST_CASE("Comunicacao: o anel do sinal abre e apaga, e a joinha sobe e apaga") {
    CHECK(RaioDoSinal(0.0f) < RaioDoSinal(kDuracaoDoSinal * 0.5f));
    CHECK(RaioDoSinal(kDuracaoDoSinal * 0.5f) < RaioDoSinal(kDuracaoDoSinal));
    CHECK(AlfaDoSinal(0.0f) == doctest::Approx(1.0f));
    CHECK(AlfaDoSinal(kDuracaoDoSinal) == doctest::Approx(0.0f));
    CHECK(AlfaDoSinal(kDuracaoDoSinal * 0.5f) > 0.0f);

    CHECK(SubidaDoValeu(0.0f) == doctest::Approx(0.0f));
    CHECK(SubidaDoValeu(kDuracaoDoValeu) > SubidaDoValeu(kDuracaoDoValeu * 0.5f));
    // Inteiro no comeco, para ser visto; apagado no fim.
    CHECK(AlfaDoValeu(0.1f) == doctest::Approx(1.0f));
    CHECK(AlfaDoValeu(kDuracaoDoValeu * 0.9f) < 1.0f);
    CHECK(AlfaDoValeu(kDuracaoDoValeu) == doctest::Approx(0.0f));
    // Ela nasce acima do "v" da mira (Battle::kAlturaDaMira, 44), e nao em cima dele.
    CHECK(kAlturaDoValeu - kPixelDaJoinha * kAlturaDaJoinha / 2.0f > 44.0f + 8.0f);
}

TEST_CASE("Comunicacao: a joinha cabe na grade dela, com o polegar para cima") {
    std::set<std::pair<int, int>> pixels;
    for (const Faixa& f : Joinha()) {
        CHECK(f.linha >= 0);
        CHECK(f.linha < kAlturaDaJoinha);
        CHECK(f.de >= 0);
        CHECK(f.de <= f.ate);
        CHECK(f.ate < kLarguraDaJoinha);
        for (int x = f.de; x <= f.ate; ++x) pixels.insert({x, f.linha});
    }
    // Em cima, so o polegar, na metade do pulso: no meio da mao, ele se leria como outro dedo.
    int noAlto = 0;
    for (const auto& [x, y] : pixels) {
        if (y != 0) continue;
        ++noAlto;
        CHECK(x <= kLarguraDaJoinha / 2);
    }
    CHECK(noAlto == 2);
    // A mao vai de ponta a ponta, e entre um dedo e outro ha um vao.
    CHECK(pixels.count({0, 5}) == 1);
    CHECK(pixels.count({kLarguraDaJoinha - 1, 5}) == 1);
    CHECK(pixels.count({kLarguraDaJoinha - 1, 6}) == 0);
    CHECK(pixels.count({kLarguraDaJoinha - 1, 7}) == 1);
}

TEST_CASE("Comunicacao: o toca aqui e dos dois apertos juntos, e o pulo sobe e volta ao chao") {
    CHECK(Juntos(3.0f, 3.0f));
    CHECK(Juntos(3.0f, 3.0f + kJanelaDoToque));
    CHECK(Juntos(3.0f + kJanelaDoToque, 3.0f));
    CHECK_FALSE(Juntos(3.0f, 3.0f + kJanelaDoToque + 0.05f));
    // Um aperto so nao e toque.
    CHECK_FALSE(Juntos(3.0f, kNuncaApertou));
    CHECK_FALSE(Juntos(kNuncaApertou, kNuncaApertou));

    CHECK(AlturaDoPulo(0.0f) == doctest::Approx(0.0f));
    CHECK(AlturaDoPulo(kDuracaoDoPulo * 0.5f) == doctest::Approx(16.0f));
    CHECK(AlturaDoPulo(kDuracaoDoPulo) == doctest::Approx(0.0f));
    CHECK(AlturaDoPulo(-1.0f) == doctest::Approx(0.0f));

    CHECK(AberturaDoEstouro(0.0f) == doctest::Approx(0.0f));
    CHECK(AberturaDoEstouro(kDuracaoDoEstouro) == doctest::Approx(1.0f));
    CHECK(AlfaDoEstouro(0.0f) == doctest::Approx(1.0f));
    CHECK(AlfaDoEstouro(kDuracaoDoEstouro) == doctest::Approx(0.0f));
    // Comemorar de novo cabe; martelar o botao, nao.
    CHECK(kEsperaDoToque > kJanelaDoToque);
    CHECK(kEsperaDoToque < 2.0f);
}

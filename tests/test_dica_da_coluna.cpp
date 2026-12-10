//
// A dica do Botao 3 na criacao de personagem.
//

#include "doctest.h"

#include "../Source/Interface/DicaDaColuna.h"

using namespace DicaDaColuna;

TEST_CASE("Dica da coluna: chega acesa e pisca no ritmo de quem aperta, duas vezes") {
    const float nunca = 99.0f;
    CHECK(Aceso(0.0f, nunca, false));
    CHECK(Aceso(kPeriodo * 0.25f, nunca, false));
    CHECK_FALSE(Aceso(kPeriodo * 0.75f, nunca, false));
    CHECK(Aceso(kPeriodo * 1.25f, nunca, false));
    CHECK_FALSE(Aceso(kPeriodo * 1.75f, nunca, false));
    // E para: o disco continua na tela, apagado.
    CHECK_FALSE(Aceso(kPiscando, nunca, false));
    CHECK_FALSE(Aceso(kPiscando + kPeriodo * 0.25f, nunca, false));
    CHECK_FALSE(Aceso(30.0f, nunca, false));
}

TEST_CASE("Dica da coluna: quem ja usou o 3 nao ve piscada, so o aceso de quando aperta") {
    const float nunca = 99.0f;
    CHECK_FALSE(Aceso(0.0f, nunca, true));
    CHECK_FALSE(Aceso(kPeriodo * 1.25f, nunca, true));
    CHECK(Aceso(5.0f, 0.0f, true));
    CHECK(Aceso(5.0f, kApertado * 0.5f, true));
    CHECK_FALSE(Aceso(5.0f, kApertado, true));
}

TEST_CASE("Dica da coluna: apertar acende mesmo no meio da piscada apagada") {
    CHECK(Aceso(kPeriodo * 0.75f, 0.05f, false));
}

TEST_CASE("Dica da coluna: a moldura sai de uma coluna e para na outra, sem passar") {
    CHECK(Deslize(0.0f) == doctest::Approx(0.0f));
    CHECK(Deslize(kDeslize) == doctest::Approx(1.0f));
    CHECK(Deslize(kDeslize * 10.0f) == doctest::Approx(1.0f));
    CHECK(Deslize(-1.0f) == doctest::Approx(0.0f));
    // Desacelera na chegada: na metade do tempo, ja passou da metade do caminho.
    CHECK(Deslize(kDeslize / 2.0f) > 0.5f);
    float antes = 0.0f;
    for (int i = 1; i <= 20; ++i) {
        const float agora = Deslize(kDeslize * static_cast<float>(i) / 20.0f);
        CHECK(agora >= antes);
        CHECK(agora <= 1.0f);
        antes = agora;
    }
}

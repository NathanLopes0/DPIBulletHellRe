//
// Quando o desenho do fundo da batalha aparece, e quando ele some.
//

#include "doctest.h"

#include "../Source/Interface/AparicaoDoFundo.h"

namespace {
    void Passar(AparicaoDoFundo& a, const float segundos) {
        constexpr float dt = 1.0f / 60.0f;
        for (float t = 0.0f; t < segundos; t += dt) a.Passar(dt);
    }
}

TEST_CASE("Aparicao do fundo: antes da primeira fase, so o caderno") {
    AparicaoDoFundo a;
    Passar(a, 5.0f);
    CHECK(a.Desenho() == 0.0f);
    CHECK(a.Perigo() == 0.0f);
}

TEST_CASE("Aparicao do fundo: aparece na fase nova e some depois do primeiro disparo") {
    AparicaoDoFundo a;
    for (const char* fase : {"StateOne", "StateTwo"}) {
        CAPTURE(fase);
        a.TrocarDeFase(fase);
        Passar(a, kPrimeiroDisparoDaFase);
        CHECK(a.Desenho() == doctest::Approx(1.0f));
        Passar(a, AparicaoDoFundo::kFica + AparicaoDoFundo::kSome);
        CHECK(a.Desenho() == 0.0f);
        // E nao volta no meio da fase.
        Passar(a, 20.0f);
        CHECK(a.Desenho() == 0.0f);
        CHECK(a.Perigo() == 0.0f);
    }
}

TEST_CASE("Aparicao do fundo: a cor da prova final chega e fica, mesmo com o desenho apagado") {
    AparicaoDoFundo a;
    a.TrocarDeFase("StateThree");
    Passar(a, 5.0f);
    a.TrocarDeFase("StateFinal");
    CHECK(a.Perigo() == 0.0f);
    Passar(a, AparicaoDoFundo::kEsquenta + 0.1f);
    CHECK(a.Perigo() == doctest::Approx(1.0f));
    Passar(a, 30.0f);
    CHECK(a.Desenho() == 0.0f);
    CHECK(a.Perigo() == doctest::Approx(1.0f));
}

TEST_CASE("Aparicao do fundo: com o tempo parado, nada muda") {
    AparicaoDoFundo a;
    a.TrocarDeFase("StateOne");
    Passar(a, 0.2f);
    const float antes = a.Desenho();
    a.Passar(0.0f);
    CHECK(a.Desenho() == antes);
}

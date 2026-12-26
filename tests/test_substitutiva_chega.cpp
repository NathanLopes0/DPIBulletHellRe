//
// A Prova Substitutiva chegando na tela do semestre (Interface/SubstitutivaChega.h).
//

#include "doctest.h"

#include "../Source/Interface/SubstitutivaChega.h"

using namespace SubstitutivaChega;

TEST_CASE("Substitutiva chega: racha, quebra, desce e pousa, nesta ordem, e o fundo volta no fim") {
    CHECK(kRachas[0] < kRachas[1]);
    CHECK(kRachas[1] < kQuebra);
    CHECK(kQuebra < kDesce);
    CHECK(kDesce < kPousa);
    CHECK(kPousa < kClareia);
    CHECK(Veu(0.0f) == 0.0f);
    CHECK(Veu(kQuebra) == 1.0f);
    CHECK(Veu(kPousa) == 1.0f);
    CHECK(Veu(kFim) == 0.0f);
}

TEST_CASE("Substitutiva chega: o cartao velho so treme nas rachas, e os cacos so existem depois da quebra") {
    CHECK(Tranco(kRachas[0] - 0.01f) == 0.0f);
    CHECK(Tranco(kRachas[0] + 0.01f) != 0.0f);
    CHECK(Tranco(kRachas[1] - 0.01f) == 0.0f);
    CHECK(Tranco(kRachas[1] + 0.01f) != 0.0f);
    CHECK(Tranco(kQuebra) == 0.0f);

    CHECK(Cacos(kQuebra - 0.01f, 130.0f, 250.0f).empty());
    const std::vector<Caco> cacos = Cacos(kQuebra, 130.0f, 250.0f);
    REQUIRE(cacos.size() == static_cast<std::size_t>(kColunas * kFileiras));
    // No instante da quebra eles ainda formam o cartao.
    for (const Caco& c : cacos) {
        CHECK(std::fabs(c.onde.x) <= 65.0f);
        CHECK(std::fabs(c.onde.y) <= 125.0f);
    }
    CHECK(Cacos(kQuebra + kVidaDosCacos, 130.0f, 250.0f).empty());
    CHECK(kQuebra + kVidaDosCacos < kFim);
}

TEST_CASE("Substitutiva chega: a nova vem do alto e termina parada no lugar") {
    CHECK(AlturaDaNova(kDesce - 0.01f) < 0.0f);
    CHECK(AlturaDaNova(kDesce) == doctest::Approx(kAlturaDaQueda));
    CHECK(AlturaDaNova((kDesce + kPousa) / 2.0f) < kAlturaDaQueda);
    CHECK(AlturaDaNova(kPousa) == 0.0f);
    CHECK(AlturaDaNova(kFim) == 0.0f);
    CHECK(Coluna(kQuebra) == 0.0f);
    CHECK(Coluna(kPousa) == 1.0f);
    CHECK(Coluna(kFim) == 0.0f);
    CHECK(Clarao(kPousa - 0.01f) == 0.0f);
    CHECK(Clarao(kPousa) == 1.0f);
    CHECK(Clarao(kFim) == 0.0f);
}

//
// As contas dos cosmeticos da tela da prova: a moldura do campo e a barra da nota.
//

#include "doctest.h"

#include <algorithm>

#include "../Source/Interface/EnfeitesDaTela.h"

using namespace EnfeitesDaTela;

TEST_CASE("EnfeitesDaTela: so a tela mais larga que o jogo tem faixa para a moldura") {
    // Um monitor 16:9: 1080 / 800 = 1,35, e 1920 / 1,35 = 1422 pixels do jogo.
    const float larga = SobraDoLado(1920, 1080, 1200, 800);
    CHECK(larga == doctest::Approx(111.11f).epsilon(0.001));
    CHECK(SobraDoLado(3840, 2160, 1200, 800) == doctest::Approx(larga));
    // A arte cobre a faixa inteira: nao fica preto entre ela e a beirada do monitor.
    CHECK(larga <= static_cast<float>(kFora * kEscala));
    CHECK(SobraDoLado(1200, 800, 1200, 800) == 0.0f);
    // Nestes a sobra e em cima e embaixo.
    CHECK(SobraDoLado(1280, 1024, 1200, 800) == 0.0f);
    CHECK(SobraDoLado(1080, 1920, 1200, 800) == 0.0f);
    CHECK(SobraDoLado(0, 0, 1200, 800) == 0.0f);
}

TEST_CASE("EnfeitesDaTela: a vitrine passeia pela arte inteira, sem sair dela") {
    int menor = kAlturaDoLado, maior = 0;
    for (float t = 0.0f; t < 40.0f; t += 0.05f) {
        const int de = AlturaDaVitrine(t, 80);
        menor = std::min(menor, de);
        maior = std::max(maior, de);
    }
    CHECK(menor == 0);
    CHECK(maior == kAlturaDoLado - 80);
    // Uma janela maior que a arte fica no comeco dela.
    CHECK(AlturaDaVitrine(8.0f, kAlturaDoLado + 10) == 0);
}

TEST_CASE("EnfeitesDaTela: a arte da barra se divide em dois ladrilhos iguais e nos quadros da ponta") {
    const auto pecas = PecasDaBarra(2 * 32 + 3 * 10, 10, 3);
    REQUIRE(pecas);
    CHECK(pecas->ladrilho == 32);
    CHECK(pecas->ponta == 10);
    CHECK(pecas->quadros == 3);
    CHECK_FALSE(PecasDaBarra(2 * 32 + 1 + 3 * 10, 10, 3));
    CHECK_FALSE(PecasDaBarra(3 * 10, 10, 3));
    CHECK_FALSE(PecasDaBarra(64, 10, 0));
}

TEST_CASE("EnfeitesDaTela: o desenho da ponta acaba na nota, e nas beiradas da barra para na folga") {
    constexpr int kBarra = 1120, kPonta = 40, kSobra = kFolga * kEscala;
    CHECK(Ponta(500, kBarra, kPonta, 0) + kPonta == 500);
    CHECK(Ponta(500, kBarra, kPonta, 12) + kPonta == 512);
    CHECK(Ponta(0, kBarra, kPonta, 12) == -kSobra);
    CHECK(Ponta(kBarra, kBarra, kPonta, 12) + kPonta == kBarra + kSobra);
}

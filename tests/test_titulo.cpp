// O titulo do menu em pecas: onde cada letra vai, com e sem o Natal.

#include "doctest.h"

#include <cmath>

#include "../Source/Interface/Titulo.h"
#include "../Source/Regras/Natal.h"

namespace {
    // Os quadros de Assets/DPIBHTitleMainMenu.json (Ferramentas/gerar_titulo.py), numa imagem de 1200x800.
    const std::vector<Titulo::Retangulo> kQuadros{
        {144.0f, 40.0f, 280.0f, 368.0f},   // D, com a estrelinha de baixo
        {472.0f, 40.0f, 240.0f, 368.0f},   // P
        {736.0f, 40.0f, 408.0f, 368.0f},   // I, com as duas estrelinhas
        {0.0f, 424.0f, 1128.0f, 152.0f},   // Bullet Hell, com os rastros e as balas
    };
    constexpr float kLargura = 1200.0f;
    constexpr float kAltura = 800.0f;

    /// O topo e a base de uma peca colocada, em pixels da imagem.
    float Topo(const Titulo::Retangulo& q, const Titulo::Colocada& c) {
        return kAltura / 2.0f + c.y - q.h * c.escala / 2.0f;
    }
    float Base(const Titulo::Retangulo& q, const Titulo::Colocada& c) {
        return kAltura / 2.0f + c.y + q.h * c.escala / 2.0f;
    }
}

TEST_CASE("Titulo: fora do Natal, cada peca fica onde estava na imagem") {
    const auto lugares = Titulo::Montar(kQuadros, kLargura, kAltura, false);
    REQUIRE(lugares.size() == kQuadros.size());
    for (size_t i = 0; i < kQuadros.size(); ++i) {
        CAPTURE(i);
        CHECK(lugares[i].x == doctest::Approx(kQuadros[i].x + kQuadros[i].w / 2.0f - kLargura / 2.0f));
        CHECK(lugares[i].y == doctest::Approx(kQuadros[i].y + kQuadros[i].h / 2.0f - kAltura / 2.0f));
        CHECK(lugares[i].escala == doctest::Approx(1.0f));
    }
}

TEST_CASE("Titulo: no Natal, o DPI encolhe e desce, e o Bullet Hell fica") {
    const auto antes = Titulo::Montar(kQuadros, kLargura, kAltura, false);
    const auto natal = Titulo::Montar(kQuadros, kLargura, kAltura, true);
    for (size_t i = 0; i < 3; ++i) {
        CAPTURE(i);
        CHECK(natal[i].escala == doctest::Approx(Titulo::kEscalaNoNatal));
        CHECK(Topo(kQuadros[i], natal[i]) == doctest::Approx(40.0f + Titulo::kDescidaNoNatal));
    }
    CHECK(natal[3].x == doctest::Approx(antes[3].x));
    CHECK(natal[3].y == doctest::Approx(antes[3].y));
    CHECK(natal[3].escala == doctest::Approx(1.0f));
    // O DPI nao encosta no Bullet Hell.
    for (size_t i = 0; i < 3; ++i) CHECK(Base(kQuadros[i], natal[i]) < Topo(kQuadros[3], natal[3]));
    // As letras continuam na mesma ordem e com o mesmo meio.
    CHECK(natal[0].x < natal[1].x);
    CHECK(natal[1].x < natal[2].x);
    // A caixa do DPI encolhe em volta do proprio meio.
    const float esquerda = natal[0].x - kQuadros[0].w * natal[0].escala / 2.0f;
    const float direita = natal[2].x + kQuadros[2].w * natal[2].escala / 2.0f;
    CHECK((esquerda + direita) / 2.0f == doctest::Approx((144.0f + 1144.0f) / 2.0f - kLargura / 2.0f));
    CHECK(direita - esquerda == doctest::Approx((1144.0f - 144.0f) * Titulo::kEscalaNoNatal));
}

TEST_CASE("Titulo: no Natal, o gorro do D cabe inteiro em cima da letra") {
    // O menu poe o meio da imagem a 800 / 2.2 da tela: a imagem comeca 36 pixels acima da borda.
    const float acimaDaTela = kAltura / 2.0f - 800.0f / 2.2f;
    const auto natal = Titulo::Montar(kQuadros, kLargura, kAltura, true);
    const float topoDoD = Topo(kQuadros[0], natal[0]) - acimaDaTela;   // na tela
    REQUIRE(topoDoD > 0.0f);

    // Um D cheio, para o gorro achar a letra.
    Natal::Alfa d;
    d.largura = 280;
    d.altura = 368;
    d.valores.assign(280 * 368, 255);
    const auto gorro = Natal::NaPrimeiraLetra(d, -topoDoD / natal[0].escala);
    REQUIRE(gorro);
    // Em cima da letra, e nao descido sobre ela.
    CHECK(gorro->baseY < 0.25f * 280.0f);
    const float alturaDoGorro = gorro->largura * Natal::kAlturaDaImagem / (Natal::kAbaAte - Natal::kAbaDe);
    const float pontaNaTela = topoDoD + (gorro->baseY - alturaDoGorro) * natal[0].escala;
    CHECK(pontaNaTela > 0.0f);
}

TEST_CASE("Titulo: a primeira letra e a mais a esquerda da linha de cima") {
    CHECK(Titulo::PrimeiraLetra(kQuadros, kAltura) == 0);
    // Fora de ordem, e o Bullet Hell (mais a esquerda que o D) nao conta.
    const std::vector<Titulo::Retangulo> trocados{kQuadros[2], {100.0f, 480.0f, 900.0f, 128.0f}, kQuadros[0], kQuadros[1]};
    CHECK(Titulo::PrimeiraLetra(trocados, kAltura) == 2);
    CHECK(Titulo::PrimeiraLetra({}, kAltura) == 0);
}

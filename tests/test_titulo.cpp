// O titulo do menu em pecas: onde cada letra vai, com e sem o Natal.

#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "../Source/Interface/Titulo.h"
#include "../Source/Regras/Natal.h"

namespace {
    // Os quadros de Assets/DPIBHTitleMainMenu.json (Ferramentas/gerar_titulo.py), numa imagem de 1200x800.
    const std::vector<Titulo::Retangulo> kQuadros{
        {144.0f, 40.0f, 280.0f, 368.0f},   // D, com a estrelinha de baixo
        {472.0f, 40.0f, 240.0f, 368.0f},   // P
        {736.0f, 40.0f, 408.0f, 368.0f},   // I, com as duas estrelinhas
        {0.0f, 456.0f, 1128.0f, 120.0f},   // Bullet Hell, com os rastros
        {224.0f, 416.0f, 88.0f, 40.0f},    // a bala, que o menu repete e faz andar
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

TEST_CASE("Titulo: as letras balancam pouco, em pixels inteiros, uma atras da outra") {
    // Paradas no comeco: o primeiro quadro e o titulo de sempre.
    CHECK(Titulo::Balanco(0.0f, 0) == 0);
    int menor = 0, maior = 0;
    bool diferentes = false;
    for (int passo = 0; passo < 600; ++passo) {
        const float t = static_cast<float>(passo) * 0.016f;
        for (size_t letra = 0; letra < 3; ++letra) {
            const int y = Titulo::Balanco(t, letra);
            menor = std::min(menor, y);
            maior = std::max(maior, y);
        }
        diferentes = diferentes || Titulo::Balanco(t, 0) != Titulo::Balanco(t, 2);
    }
    CHECK(menor == -static_cast<int>(Titulo::kAlturaDoBalanco));
    CHECK(maior == static_cast<int>(Titulo::kAlturaDoBalanco));
    CHECK(diferentes);
    // Uma volta inteira depois, de novo no mesmo lugar.
    CHECK(Titulo::Balanco(0.7f + Titulo::kPeriodoDoBalanco, 1) == Titulo::Balanco(0.7f, 1));
    // Primeiro para cima.
    CHECK(Titulo::Balanco(0.1f, 0) < 0);
}

TEST_CASE("Titulo: o DPI balancando nao encosta na bala, nem em dezembro") {
    for (const bool natal : {false, true}) {
        CAPTURE(natal);
        const auto lugares = Titulo::Montar(kQuadros, kLargura, kAltura, natal);
        const float topoDaBala = Topo(kQuadros[4], lugares[4]);
        for (size_t i = 0; i < 3; ++i) {
            CHECK(Base(kQuadros[i], lugares[i]) + Titulo::kAlturaDoBalanco <= topoDaBala);
        }
        // E a bala nao entra no Bullet Hell.
        CHECK(Base(kQuadros[4], lugares[4]) <= Topo(kQuadros[3], lugares[3]));
    }
}

TEST_CASE("Titulo: as balas de cada faixa cruzam a tela e voltam pelo outro lado") {
    constexpr float kTela = 1200.0f;
    constexpr float kBala = 88.0f;
    for (const Titulo::Faixa& f : Titulo::kFaixas) {
        CAPTURE(f.descida);
        // Sempre entre fora pela esquerda e fora pela direita.
        for (int passo = 0; passo < 2000; ++passo) {
            const float t = static_cast<float>(passo) * 0.016f;
            for (int b = 0; b < f.balas; ++b) {
                const int x = Titulo::XDaBala(t, f, b, kTela, kBala);
                CHECK(x >= -static_cast<int>(kBala));
                CHECK(x <= static_cast<int>(kTela));
            }
        }
        // No sentido da faixa, na velocidade dela.
        const int antes = Titulo::XDaBala(0.3f, f, 0, kTela, kBala);
        const int depois = Titulo::XDaBala(0.8f, f, 0, kTela, kBala);
        CHECK((depois - antes) * (f.paraDireita ? 1 : -1) == doctest::Approx(0.5f * f.velocidade).epsilon(0.02));
        // Igualmente espacadas: uma nunca alcanca a outra.
        for (int passo = 0; passo < 500; ++passo) {
            const float t = static_cast<float>(passo) * 0.05f;
            std::vector<int> xs;
            for (int b = 0; b < f.balas; ++b) xs.push_back(Titulo::XDaBala(t, f, b, kTela, kBala));
            std::sort(xs.begin(), xs.end());
            for (size_t k = 1; k < xs.size(); ++k) CHECK(xs[k] - xs[k - 1] >= static_cast<int>(kBala));
        }
    }
    // A primeira faixa comeca fora da tela pela esquerda, e saindo pela direita volta pela esquerda.
    const Titulo::Faixa& cima = Titulo::kFaixas[0];
    CHECK(Titulo::XDaBala(0.0f, cima, 0, kTela, kBala) == -static_cast<int>(kBala));
    const float volta = (kTela + kBala) / cima.velocidade;
    CHECK(Titulo::XDaBala(volta - 0.01f, cima, 0, kTela, kBala) > 1100);
    CHECK(Titulo::XDaBala(volta + 0.01f, cima, 0, kTela, kBala) < -80);
}

TEST_CASE("Titulo: as faixas dao a volta no Bullet Hell, e so uma passa atras do menu") {
    const auto lugares = Titulo::Montar(kQuadros, kLargura, kAltura, false);
    const float topoDaBala = Topo(kQuadros[4], lugares[4]);
    const float alturaDaBala = kQuadros[4].h;
    const float topoDoTexto = Topo(kQuadros[3], lugares[3]);
    const float baseDoTexto = Base(kQuadros[3], lugares[3]);
    // A de cima, em cima do texto; a de baixo, embaixo dele e indo para o outro lado.
    CHECK(topoDaBala + Titulo::kFaixas[0].descida + alturaDaBala <= topoDoTexto);
    CHECK(topoDaBala + Titulo::kFaixas[1].descida >= baseDoTexto);
    CHECK(Titulo::kFaixas[0].paraDireita != Titulo::kFaixas[1].paraDireita);
    // No menu a imagem comeca 36 pixels acima da tela, e a placa das opcoes, por volta de 595:
    // a faixa de baixo passa antes dela.
    const float acimaDaTela = kAltura / 2.0f - 800.0f / 2.2f;
    CHECK(topoDaBala + Titulo::kFaixas[1].descida + alturaDaBala - acimaDaTela < 595.0f);
    int atras = 0;
    for (const Titulo::Faixa& f : Titulo::kFaixas) atras += f.atrasDoMenu ? 1 : 0;
    CHECK(atras == 1);
    CHECK(Titulo::kFaixas[2].atrasDoMenu);
    CHECK(Titulo::kFaixas[2].balas < Titulo::kFaixas[0].balas);
    // Poucas de cada vez: quatro no menu, tres na atracao.
    int noMenu = 0, naAtracao = 0;
    for (const Titulo::Faixa& f : Titulo::kFaixas) {
        noMenu += f.balas;
        naAtracao += f.atrasDoMenu ? 0 : f.balas;
    }
    CHECK(noMenu == 4);
    CHECK(naAtracao == 3);
}

// O movimento das telas de escolha: o foco, a entrada em fila e a trilha da faixa do Modo Semestre.

#include "doctest.h"

#include "../Source/Interface/Destaque.h"

#include "../Source/Interface/Confirmacao.h"

#include <algorithm>
#include <cmath>
#include <set>

TEST_CASE("Destaque: o foco chega em 1 e volta a 0 no tempo dele, sem passar") {
    float foco = 0.0f;
    float antes = 0.0f;
    int quadros = 0;
    for (; foco < 1.0f && quadros < 100; ++quadros) {
        foco = Destaque::Andar(foco, true, 0.016f);
        CHECK(foco > antes);
        antes = foco;
    }
    CHECK(static_cast<float>(quadros) * 0.016f == doctest::Approx(Destaque::kFoco).epsilon(0.15));
    CHECK(Destaque::Andar(1.0f, true, 0.016f) == doctest::Approx(1.0f));
    // Trocar de cartao no meio nao pula: sai de onde estava.
    CHECK(Destaque::Andar(0.5f, false, 0.016f) < 0.5f);
    CHECK(Destaque::Andar(0.5f, false, 0.016f) > 0.3f);
    CHECK(Destaque::Andar(0.0f, false, 0.016f) == doctest::Approx(0.0f));
}

TEST_CASE("Destaque: o estalo comeca em 0, passa um pouco do lugar e termina nele") {
    CHECK(Destaque::Estalo(-1.0f) == doctest::Approx(0.0f));
    CHECK(Destaque::Estalo(0.0f) == doctest::Approx(0.0f));
    CHECK(Destaque::Estalo(1.0f) == doctest::Approx(1.0f));
    CHECK(Destaque::Estalo(3.0f) == doctest::Approx(1.0f));
    float maior = 0.0f;
    for (float x = 0.0f; x <= 1.0f; x += 0.01f) maior = std::max(maior, Destaque::Estalo(x));
    CHECK(maior == doctest::Approx(1.0f + Destaque::kPassada).epsilon(0.01));
}

TEST_CASE("Destaque: o movimento passa por poucos quadros, e anda de pixel em pixel") {
    CHECK(Destaque::EmPassos(-1.0f, 3) == doctest::Approx(0.0f));
    CHECK(Destaque::EmPassos(0.4f, 3) == doctest::Approx(1.0f / 3.0f));
    CHECK(Destaque::EmPassos(2.0f, 3) == doctest::Approx(1.0f));
    CHECK(Destaque::QuadroEm(0.0f, 10.0f, 3) == 0);
    CHECK(Destaque::QuadroEm(0.25f, 10.0f, 3) == 2);
    CHECK(Destaque::QuadroEm(0.35f, 10.0f, 3) == 0);

    std::set<float> pulsos, viradas, voos;
    for (int k = 0; k <= 400; ++k) {
        const float u = static_cast<float>(k) / 400.0f;
        pulsos.insert(Destaque::Pulso(u * Destaque::kPulso));
        viradas.insert(Destaque::ViradaEm(u).largura);
        voos.insert(Destaque::Voo(u * 1.4f, 1.4f));
        for (const float px : {Destaque::DeslocamentoDaEntrada(u), Destaque::OndaDaCarta(u * 0.7f, 0).folga}) {
            CHECK(std::fmod(std::fabs(px), static_cast<float>(Destaque::kPixel)) == doctest::Approx(0.0f));
        }
    }
    CHECK(pulsos.size() == 4);
    CHECK(viradas.size() == 6);
    CHECK(voos.size() == 10);
}

TEST_CASE("Destaque: o cursor do menu chega de fora, e depois vai e volta um pixel") {
    CHECK(Destaque::FolgaDoCursor(0.0f) == 3);
    CHECK(Destaque::FolgaDoCursor(0.05f) == 2);
    int menor = 9, maior = 0;
    for (float t = 0.13f; t < 3.0f; t += 0.016f) {
        menor = std::min(menor, Destaque::FolgaDoCursor(t));
        maior = std::max(maior, Destaque::FolgaDoCursor(t));
    }
    CHECK(menor == 0);
    CHECK(maior == 1);
}

TEST_CASE("Confirmacao: pisca, faz a acao uma vez so no fim, e o botao de novo pula") {
    int vezes = 0;
    Confirmacao c;
    CHECK_FALSE(c.Andando());
    CHECK_FALSE(c.Clarao());
    c.Atualizar(1.0f);
    c.Pular();
    CHECK(vezes == 0);

    c.Comecar([&] { ++vezes; });
    CHECK(c.Clarao());   // acesa no mesmo quadro do botao
    c.Atualizar(Confirmacao::kPiscada * 1.5f);
    CHECK_FALSE(c.Clarao());
    c.Comecar([&] { vezes += 100; });   // ja ha uma andando
    CHECK(vezes == 0);
    c.Atualizar(Confirmacao::kDuracao);
    CHECK(vezes == 1);
    CHECK_FALSE(c.Andando());
    c.Atualizar(1.0f);
    CHECK(vezes == 1);

    c.Comecar([&] { ++vezes; });
    c.Pular();
    CHECK(vezes == 2);
    CHECK_FALSE(c.Andando());
}

TEST_CASE("Destaque: o pulso vai de 0 a 1 e volta em cada volta") {
    CHECK(Destaque::Pulso(0.0f) == doctest::Approx(0.0f));
    CHECK(Destaque::Pulso(Destaque::kPulso / 2.0f) == doctest::Approx(1.0f));
    CHECK(Destaque::Pulso(Destaque::kPulso) == doctest::Approx(0.0f).epsilon(0.001));
}

TEST_CASE("Destaque: os cartoes entram em fila, e cada um termina no lugar") {
    // Com a tela abrindo, ninguem entrou; o primeiro parte antes do segundo.
    CHECK(Destaque::Entrada(0.0f, 0) == doctest::Approx(0.0f));
    for (float t = 0.0f; t < 1.5f; t += 0.02f) {
        for (int k = 1; k < 6; ++k) CHECK(Destaque::Entrada(t, k) <= Destaque::Entrada(t, k - 1));
    }
    const float fim = Destaque::kAtrasoDaEntrada + 5.0f * Destaque::kEntreEntradas + Destaque::kDuracaoDaEntrada;
    CHECK(Destaque::Entrada(fim + 0.001f, 5) == doctest::Approx(1.0f));
    CHECK(fim < 1.0f);   // a fila toda em menos de um segundo
    // Vem de baixo, e termina no lugar.
    CHECK(Destaque::DeslocamentoDaEntrada(0.0f) == doctest::Approx(Destaque::kDescida));
    CHECK(Destaque::DeslocamentoDaEntrada(1.0f) == doctest::Approx(0.0f));
}

TEST_CASE("Destaque: a trilha acende uma prova por vez, fica toda acesa, apaga e recomeca") {
    constexpr int kProvas = 6;
    const float volta = Destaque::VoltaDaTrilha(kProvas);
    for (int k = 0; k < kProvas; ++k) {
        CAPTURE(k);
        const float acende = Destaque::kEntrePassos * static_cast<float>(k);
        // Logo antes de ela acender, so as de antes; no instante, ela, com o estalo.
        if (k > 0) {
            CHECK(Destaque::PassoDaTrilha(acende - 0.01f, k, kProvas).aceso == doctest::Approx(0.0f));
            CHECK(Destaque::PassoDaTrilha(acende - 0.01f, k - 1, kProvas).aceso == doctest::Approx(1.0f));
        }
        CHECK(Destaque::PassoDaTrilha(acende + 0.001f, k, kProvas).aceso == doctest::Approx(1.0f));
        CHECK(Destaque::PassoDaTrilha(acende + 0.001f, k, kProvas).estalo > 0.9f);
        // Todas acesas no descanso, sem estalo, e apagadas no fim da volta.
        const float descanso = Destaque::kEntrePassos * kProvas + Destaque::kTrilhaAcesa * 0.5f;
        CHECK(Destaque::PassoDaTrilha(descanso, k, kProvas).aceso == doctest::Approx(1.0f));
        CHECK(Destaque::PassoDaTrilha(descanso, k, kProvas).estalo == doctest::Approx(0.0f));
        CHECK(Destaque::PassoDaTrilha(volta - 0.001f, k, kProvas).aceso < 0.01f);
    }
    // A volta seguinte e igual a primeira.
    CHECK(Destaque::PassoDaTrilha(volta + 0.5f, 1, kProvas).aceso ==
          doctest::Approx(Destaque::PassoDaTrilha(0.5f, 1, kProvas).aceso));
}

TEST_CASE("Destaque: a carta chega de costas, fica de lado no meio e termina de frente no lugar") {
    CHECK(Destaque::AndamentoDaVirada(0.0f, 0) == doctest::Approx(0.0f));
    CHECK(Destaque::AndamentoDaVirada(0.4f, 1) < Destaque::AndamentoDaVirada(0.4f, 0));
    CHECK(Destaque::AndamentoDaVirada(1.0f, 2) == doctest::Approx(1.0f));

    const auto costas = Destaque::ViradaEm(0.0f);
    CHECK_FALSE(costas.frente);
    CHECK(costas.largura == doctest::Approx(1.0f));
    CHECK(costas.descida > 0.0f);
    CHECK_FALSE(Destaque::ViradaEm(0.49f).frente);
    CHECK(Destaque::ViradaEm(0.5f).frente);
    CHECK(Destaque::ViradaEm(0.5f).largura < 0.01f);   // a troca acontece com ela de lado
    const auto lugar = Destaque::ViradaEm(1.0f);
    CHECK(lugar.frente);
    CHECK(lugar.largura == doctest::Approx(1.0f));
    CHECK(lugar.descida == doctest::Approx(0.0f));
}

TEST_CASE("Destaque: as outras se desfazem, e a escolhida pousa no caderno antes do fim do anuncio") {
    constexpr float kAnuncio = 1.4f;
    CHECK(Destaque::Desfeita(0.0f) == doctest::Approx(0.0f));
    CHECK(Destaque::Desfeita(Destaque::kDesfaz) == doctest::Approx(1.0f));
    // Ela so parte depois de as outras sumirem, e o voo nunca volta.
    CHECK(Destaque::Voo(Destaque::kDesfaz, kAnuncio) == doctest::Approx(0.0f));
    float antes = 0.0f;
    for (float t = 0.0f; t <= kAnuncio; t += 0.02f) {
        const float agora = Destaque::Voo(t, kAnuncio);
        CHECK(agora >= antes);
        antes = agora;
    }
    CHECK(Destaque::Voo(kAnuncio - Destaque::kPousado, kAnuncio) == doctest::Approx(1.0f));
    CHECK(Destaque::EscalaNoVoo(0.0f) == doctest::Approx(1.0f));
    CHECK(Destaque::EscalaNoVoo(1.0f) == doctest::Approx(Destaque::kEscalaNoCaderno));
}

TEST_CASE("Destaque: as ondas do combo saem uma atras da outra, abrem e somem") {
    CHECK(Destaque::OndaDaCarta(0.0f, 0).folga == doctest::Approx(0.0f));
    CHECK(Destaque::OndaDaCarta(0.0f, 0).opacidade == doctest::Approx(1.0f));
    CHECK(Destaque::OndaDaCarta(0.0f, 1).opacidade == doctest::Approx(0.0f));   // a segunda ainda nao saiu
    const auto primeira = Destaque::OndaDaCarta(0.5f, 0);
    const auto segunda = Destaque::OndaDaCarta(0.5f, 1);
    CHECK(primeira.folga > segunda.folga);
    CHECK(primeira.opacidade < segunda.opacidade);
    CHECK(primeira.folga < Destaque::kAlcanceDaOnda);
    CHECK(Destaque::OndaDaCarta(Destaque::kVidaDaOnda, 0).opacidade == doctest::Approx(0.0f));
}

TEST_CASE("Destaque: o reflexo atravessa a faixa, some, e volta na hora dele") {
    CHECK(Destaque::Reflexo(0.0f) == doctest::Approx(0.0f));
    CHECK(Destaque::Reflexo(Destaque::kDuracaoDoReflexo * 0.5f) == doctest::Approx(0.5f));
    CHECK(Destaque::Reflexo(Destaque::kDuracaoDoReflexo + 0.01f) < 0.0f);
    CHECK(Destaque::Reflexo(Destaque::kEntreReflexos + 0.001f) == doctest::Approx(0.0f).epsilon(0.01));
}

TEST_CASE("Destaque: em meia tela so a carta do cursor fica inteira, e a fila cabe e nao muda de largura") {
    constexpr float kCarta = 300.0f;
    constexpr float kMetade = 600.0f;
    const auto beirada = [](const Destaque::NaFila& c, const float lado) { return c.x + lado * kCarta * c.escala / 2.0f; };

    for (std::size_t cursor = 0; cursor < 3; ++cursor) {
        std::vector<float> focos(3, 0.0f);
        focos[cursor] = 1.0f;
        const auto fila = Destaque::Fila(focos, kCarta);
        REQUIRE(fila.size() == 3);
        for (std::size_t k = 0; k < 3; ++k) {
            CHECK(fila[k].escala == doctest::Approx(k == cursor ? 1.0f : Destaque::kEncolhida));
        }
        // Centrada, com folga para o brilho dos dois lados.
        CHECK(beirada(fila.front(), -1.0f) == doctest::Approx(-beirada(fila.back(), 1.0f)));
        CHECK(beirada(fila.back(), 1.0f) < kMetade / 2.0f - Destaque::kCresce);
    }

    // O cursor passando da primeira para a segunda: ninguem encosta em ninguem, e as pontas nao saem do lugar.
    const float ponta = beirada(Destaque::Fila({1.0f, 0.0f, 0.0f}, kCarta).back(), 1.0f);
    float deLa = 1.0f, paraCa = 0.0f;
    while (paraCa < 1.0f) {
        deLa = Destaque::Andar(deLa, false, 0.016f);
        paraCa = Destaque::Andar(paraCa, true, 0.016f);
        const auto fila = Destaque::Fila({deLa, paraCa, 0.0f}, kCarta);
        for (std::size_t k = 1; k < 3; ++k) {
            CHECK(beirada(fila[k], -1.0f) - beirada(fila[k - 1], 1.0f) == doctest::Approx(Destaque::kVaoDaFila));
        }
        CHECK(beirada(fila.back(), 1.0f) == doctest::Approx(ponta));
    }

    CHECK(Destaque::Fila({}, kCarta).empty());
    CHECK(Destaque::Fila({1.0f}, kCarta).front().x == doctest::Approx(0.0f));   // uma so fica no meio
}

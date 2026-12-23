// O Modo Semestre aparecendo na tela de dificuldade.

#include "doctest.h"

#include "../Source/Interface/Destaque.h"
#include "../Source/Interface/SemestreAparece.h"
#include "../Source/Interface/Transicao.h"

#include <cmath>

using namespace SemestreAparece;

namespace {
    constexpr int kSeis = 6;
    constexpr float kQuadro = 1.0f / 60.0f;

    bool NaGrade(const float x) { return std::fmod(std::fabs(x), static_cast<float>(Destaque::kPixel)) == doctest::Approx(0.0f); }
}

TEST_CASE("SemestreAparece: os tempos vem na ordem, e o capelo por ultimo") {
    // O escuro espera a tela se revelar.
    CHECK(kComecaOEscuro > Transicao::kParaRevelar);
    CHECK(kComecaOEscuro < kEscuro);
    // A primeira prova so cai com a tela escura.
    CHECK(Pousa(0, kSeis) - kQueda >= kEscuro);
    for (int k = 1; k < kSeis; ++k) CHECK(Pousa(k, kSeis) - Pousa(k - 1, kSeis) == doctest::Approx(kEntreProvas));
    CHECK(Pousa(kSeis, kSeis) - Pousa(kSeis - 1, kSeis) == doctest::Approx(kRespiro));
    CHECK(Abre(kSeis) == doctest::Approx(Pousa(kSeis, kSeis)));
    // O botao so vale com o titulo no lugar, e a ida sozinha da tempo de ler.
    CHECK(AlturaDoTitulo(Abre(kSeis) + kPodeSeguir, kSeis) == doctest::Approx(0.0f));
    CHECK(kSegueSozinha > kPodeSeguir + 3.0f);
    // Um semestre de outro tamanho so muda a conta.
    CHECK(Abre(3) < Abre(kSeis));
}

TEST_CASE("SemestreAparece: o veu escurece em degraus, e na ida clareia ate o da faixa em foco") {
    CHECK(Veu(0.0f, 0.0f, 0.6f) == doctest::Approx(0.0f));
    CHECK(Veu(kEscuro, 0.0f, 0.6f) == doctest::Approx(kVeuCheio));
    CHECK(Veu(10.0f, 0.0f, 0.6f) == doctest::Approx(kVeuCheio));
    CHECK(Veu(10.0f, 1.0f, 0.6f) == doctest::Approx(0.6f));
    float antes = 0.0f;
    for (float t = 0.0f; t < 1.5f; t += kQuadro) {
        CHECK(Veu(t, 0.0f, 0.6f) >= antes);
        antes = Veu(t, 0.0f, 0.6f);
    }
}

TEST_CASE("SemestreAparece: cada prova cai do alto, pousa no lugar e fica") {
    for (int k = 0; k <= kSeis; ++k) {
        const float pousa = Pousa(k, kSeis);
        CHECK_FALSE(ChegadaDe(k, pousa - kQueda - 0.01f, kSeis).entrou);
        const Chegada caindo = ChegadaDe(k, pousa - 0.5f * kQueda, kSeis);
        CHECK(caindo.entrou);
        CHECK_FALSE(caindo.pousou);
        CHECK(caindo.altura > 0.0f);
        CHECK(NaGrade(caindo.altura));
        const Chegada noPouso = ChegadaDe(k, pousa + 0.001f, kSeis);
        CHECK(noPouso.pousou);
        CHECK(noPouso.estalo > 0.9f);
        const Chegada depois = ChegadaDe(k, pousa + 1.0f, kSeis);
        CHECK(depois.altura == doctest::Approx(0.0f));
        CHECK(depois.estalo == doctest::Approx(0.0f));
    }
}

TEST_CASE("SemestreAparece: o tranco e do pouso, maior com o capelo, e para") {
    CHECK(Tranco(kEscuro, kSeis) == doctest::Approx(0.0f));
    const float daProva = std::fabs(Tranco(Pousa(2, kSeis) + 0.01f, kSeis));
    const float doCapelo = std::fabs(Tranco(Abre(kSeis) + 0.01f, kSeis));
    CHECK(daProva > 0.0f);
    CHECK(doCapelo > daProva);
    CHECK(Tranco(Abre(kSeis) + 1.0f, kSeis) == doctest::Approx(0.0f));
}

TEST_CASE("SemestreAparece: a faixa abre como uma janela - o risco, e depois a altura") {
    CHECK(JanelaEm(Abre(kSeis) - 0.01f, kSeis).largura == doctest::Approx(0.0f));
    const Janela risco = JanelaEm(Abre(kSeis) + 0.1f, kSeis);
    CHECK(risco.largura > 0.0f);
    CHECK(risco.largura < 1.0f);
    CHECK(risco.altura < 0.1f);
    float antes = 0.0f;
    float t = Abre(kSeis);
    for (; !Aberta(t, kSeis); t += kQuadro) {
        const Janela j = JanelaEm(t, kSeis);
        CHECK(j.largura * j.altura >= antes);
        antes = j.largura * j.altura;
        REQUIRE(t < Abre(kSeis) + 2.0f);
    }
    CHECK(JanelaEm(t, kSeis).largura == doctest::Approx(1.0f));
    CHECK(JanelaEm(t, kSeis).altura == doctest::Approx(1.0f));
}

TEST_CASE("SemestreAparece: o clarao e um so, e curto") {
    CHECK(Clarao(Abre(kSeis) - 0.01f, kSeis) == doctest::Approx(0.0f));
    CHECK(Clarao(Abre(kSeis) + 0.01f, kSeis) > 0.5f);
    CHECK(Clarao(Abre(kSeis) + 0.25f, kSeis) == doctest::Approx(0.0f));
    int acendeu = 0;
    float antes = 0.0f;
    for (float t = 0.0f; t < 15.0f; t += kQuadro) {
        const float agora = Clarao(t, kSeis);
        acendeu += agora > antes;
        antes = agora;
    }
    CHECK(acendeu == 1);
}

TEST_CASE("SemestreAparece: a poeira e o confete andam na grade de pixels, e somem") {
    const Vector2 pe(600.0f, 420.0f);
    CHECK(Poeira(pe, -0.1f).empty());
    CHECK(Poeira(pe, kVidaDaPoeira).empty());
    CHECK_FALSE(Poeira(pe, 0.1f).empty());
    CHECK(Confete(pe, 900.0f, -0.1f, 40).empty());
    CHECK(Confete(pe, 900.0f, kVidaDoConfete, 40).empty());
    const auto papeis = Confete(pe, 900.0f, 0.2f, 40);
    CHECK(papeis.size() == 40);
    for (const Pixel& p : papeis) {
        CHECK(NaGrade(p.onde.x));
        CHECK(NaGrade(p.onde.y));
        CHECK(p.onde.y < pe.y);   // no comeco, sobe
        CHECK(p.cor >= 0);
        CHECK(p.cor < 3);
    }
}

TEST_CASE("SemestreAparece: o titulo desce, e o aviso so pisca quando o botao vale") {
    CHECK(AlturaDoTitulo(Abre(kSeis), kSeis) < 0.0f);
    CHECK(AlturaDoTitulo(Abre(kSeis) + kAnuncio + 0.02f, kSeis) > 0.0f);
    CHECK_FALSE(Aviso(Abre(kSeis) + kPodeSeguir - 0.01f, kSeis));
    CHECK(Aviso(Abre(kSeis) + kPodeSeguir + 0.1f, kSeis));
    CHECK_FALSE(Aviso(Abre(kSeis) + kPodeSeguir + 0.7f, kSeis));
}

TEST_CASE("SemestreAparece: a ida comeca com o botao e termina no lugar") {
    CHECK(Ida(-1.0f) == doctest::Approx(0.0f));
    CHECK(Ida(0.0f) == doctest::Approx(0.0f));
    CHECK(Ida(kIda) == doctest::Approx(1.0f));
    CHECK(Ida(10.0f) == doctest::Approx(1.0f));
    float antes = 0.0f;
    for (float d = 0.0f; d <= kIda; d += kQuadro) {
        CHECK(Ida(d) >= antes);
        antes = Ida(d);
    }
}

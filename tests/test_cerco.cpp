//
// A prova oral: o cerco fecha em volta do visado, e so a brecha que o parceiro abre o deixa sair.
//

#include "doctest.h"

#include "../Source/Regras/Cerco.h"

using Cerco::Estado;
using Cerco::Fim;

namespace {
    constexpr float kQuadro = 0.016f;
    const Vector2 kCentro(600.0f, 500.0f);

    /// Comeca o cerco em kCentro e passa o aviso com o visado parado nele.
    Estado Valendo(const float tempo = Cerco::kTempo) {
        Estado e;
        e.Comecar(kCentro, tempo);
        for (float t = 0.0f; t < Cerco::kAviso + kQuadro; t += kQuadro) CHECK(e.Avancar(kQuadro, kCentro) == Fim::Nao);
        CHECK(e.Valendo());
        return e;
    }
}

TEST_CASE("Cerco: no aviso ele acompanha o visado; depois fecha de kRaioInicial a kRaioFinal") {
    Estado e;
    CHECK_FALSE(e.Ativo());
    e.Comecar(kCentro, Cerco::kTempo);
    CHECK(e.EmAviso());
    // O visado anda no aviso, e o cerco vai junto: ninguem foge antes de comecar.
    const Vector2 andou = kCentro + Vector2(80.0f, 0.0f);
    CHECK(e.Avancar(kQuadro, andou) == Fim::Nao);
    CHECK(e.Centro().x == doctest::Approx(andou.x));
    CHECK(e.Raio() == doctest::Approx(Cerco::kRaioInicial));
    // A parede so vale depois do aviso.
    CHECK(e.Prender(andou + Vector2(500.0f, 0.0f), Cerco::kRaioDoCorpo).x == doctest::Approx(andou.x + 500.0f));

    Estado v = Valendo();
    for (float t = 0.0f; t < Cerco::kTempo / 2.0f; t += kQuadro) CHECK(v.Avancar(kQuadro, kCentro) == Fim::Nao);
    CHECK(v.Raio() == doctest::Approx((Cerco::kRaioInicial + Cerco::kRaioFinal) / 2.0f).epsilon(0.02));
    Fim fim = Fim::Nao;
    for (float t = 0.0f; t < Cerco::kTempo && fim == Fim::Nao; t += kQuadro) fim = v.Avancar(kQuadro, kCentro);
    CHECK(fim == Fim::Fechou);
    CHECK_FALSE(v.Ativo());
    CHECK(Cerco::kTempoNoDificil < Cerco::kTempo);
}

TEST_CASE("Cerco: as pecas fazem a roda, a 4 embaixo e a 12 em cima") {
    const Estado e = Valendo();
    CHECK(e.Peca(4).y > kCentro.y + e.Raio() - 1.0f);
    CHECK(e.Peca(12).y < kCentro.y - e.Raio() + 1.0f);
    CHECK(e.Peca(0).x > kCentro.x + e.Raio() - 1.0f);
    for (int i = 0; i < Cerco::kPecas; ++i) {
        CHECK((e.Peca(i) - kCentro).Length() == doctest::Approx(e.Raio()));
        CHECK(e.Inteira(i));
    }
    CHECK(e.Quebradas() == 0);
}

TEST_CASE("Cerco: e parede para o visado e para as questoes, menos na brecha") {
    Estado e = Valendo();
    // O aviso acabou um quadro antes: o cerco ja fechou um pouco.
    const float limite = e.Raio() - Cerco::kRaioDoCorpo;
    // Sem brecha, o visado nao passa da parede, para lado nenhum.
    for (int i = 0; i < Cerco::kPecas; ++i) {
        const Vector2 rumo = (e.Peca(i) - kCentro) * (1.0f / e.Raio());
        const Vector2 preso = e.Prender(kCentro + rumo * (e.Raio() + 20.0f), Cerco::kRaioDoCorpo);
        CHECK((preso - kCentro).Length() == doctest::Approx(limite));
    }
    // Dentro, ele anda solto.
    CHECK(e.Prender(kCentro + Vector2(30.0f, 0.0f), Cerco::kRaioDoCorpo).x == doctest::Approx(kCentro.x + 30.0f));

    // A questao do professor que encosta na roda, ou ja esta dentro, para no cerco.
    CHECK(e.Barra(e.Peca(12) + Vector2(0.0f, -15.0f), 8.0f));
    CHECK(e.Barra(kCentro + Vector2(10.0f, 10.0f), 8.0f));
    CHECK_FALSE(e.Barra(e.Peca(12) + Vector2(0.0f, -60.0f), 8.0f));

    // Quebrada a de baixo, por ela se sai, e por ela as questoes entram; pelas outras, nao.
    CHECK(e.Quebrar(4));
    CHECK_FALSE(e.Quebrar(4));
    CHECK(e.Quebradas() == 1);
    const Vector2 porBaixo = kCentro + Vector2(0.0f, e.Raio() + 5.0f);
    CHECK(e.NaBrecha(porBaixo));
    CHECK(e.Prender(porBaixo, Cerco::kRaioDoCorpo).y == doctest::Approx(porBaixo.y));
    CHECK_FALSE(e.Barra(porBaixo, 8.0f));
    const Vector2 porCima = kCentro + Vector2(0.0f, -(e.Raio() + 5.0f));
    CHECK_FALSE(e.NaBrecha(porCima));
    CHECK(e.Prender(porCima, Cerco::kRaioDoCorpo).y == doctest::Approx(kCentro.y - limite));
    CHECK(e.Barra(porCima, 8.0f));
}

TEST_CASE("Cerco: sair pela brecha passa na oral; parar fora sem brecha so desfaz") {
    Estado e = Valendo();
    CHECK(e.Quebrar(4));
    // Ainda na roda: nada.
    CHECK(e.Avancar(kQuadro, kCentro + Vector2(0.0f, e.Raio())) == Fim::Nao);
    // Passou dela.
    const Vector2 fora = kCentro + Vector2(0.0f, e.Raio() + Cerco::kRaioDaPeca + 2.0f);
    CHECK(e.Avancar(kQuadro, fora) == Fim::Saiu);
    CHECK_FALSE(e.Ativo());

    // A troca de lugar do intercambio poe o visado fora sem brecha nenhuma: sem premio nem castigo.
    Estado t = Valendo();
    CHECK(t.Avancar(kQuadro, kCentro + Vector2(400.0f, 0.0f)) == Fim::Desfeito);
    CHECK_FALSE(t.Ativo());

    // No aviso nada se quebra, e depois de acabar tambem nao.
    Estado a;
    a.Comecar(kCentro, Cerco::kTempo);
    CHECK_FALSE(a.Quebrar(4));
    a.Cancelar();
    CHECK_FALSE(a.Quebrar(4));
    CHECK_FALSE(a.Barra(kCentro, 8.0f));
    CHECK(a.Avancar(kQuadro, kCentro) == Fim::Nao);
}

TEST_CASE("Cerco: a roda inteira cabe no campo, mesmo com o visado no fundo dele") {
    const Cerco::Campo campo{0.0f, 0.0f, 1200.0f, 746.0f};
    const float margem = Cerco::kRaioInicial + Cerco::kRaioDaPeca;
    // O aluno vive no fundo: a roda sobe, e ele continua dentro dela.
    const Vector2 noFundo(600.0f, 690.0f);
    const Vector2 c = Cerco::CentroNoCampo(noFundo, campo);
    CHECK(c.y == doctest::Approx(746.0f - margem));
    CHECK(c.x == doctest::Approx(600.0f));
    CHECK((noFundo - c).Length() < Cerco::kRaioInicial - Cerco::kRaioDoCorpo);
    // No canto tambem, e no meio do campo nada muda.
    const Vector2 canto = Cerco::CentroNoCampo(Vector2(10.0f, 10.0f), campo);
    CHECK(canto.x == doctest::Approx(margem));
    CHECK(canto.y == doctest::Approx(margem));
    CHECK(Cerco::CentroNoCampo(Vector2(600.0f, 400.0f), campo).y == doctest::Approx(400.0f));
    // Sem campo, o centro e o do visado.
    CHECK(Cerco::CentroNoCampo(noFundo, Cerco::Campo{}).y == doctest::Approx(690.0f));

    // E o cerco usa isso, no comeco e no aviso, em que acompanha o visado.
    Estado e;
    e.Comecar(noFundo, Cerco::kTempo, campo);
    CHECK(e.Centro().y == doctest::Approx(746.0f - margem));
    CHECK(e.Avancar(kQuadro, Vector2(1190.0f, 700.0f)) == Fim::Nao);
    CHECK(e.Centro().x == doctest::Approx(1200.0f - margem));
    for (int i = 0; i < Cerco::kPecas; ++i) {
        CHECK(e.Peca(i).y + Cerco::kRaioDaPeca <= 746.0f + 0.01f);
        CHECK(e.Peca(i).x + Cerco::kRaioDaPeca <= 1200.0f + 0.01f);
    }
}

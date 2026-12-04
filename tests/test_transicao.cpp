// A troca de tela em blocos: quais cobrem, e o andamento da troca.

#include "doctest.h"

#include "../Source/Interface/Transicao.h"

namespace {
    int Cobertos(const float cobertura) {
        int n = 0;
        for (int l = 0; l < 20; ++l)
            for (int c = 0; c < 30; ++c) n += Transicao::Coberto(c, l, 30, 20, cobertura) ? 1 : 0;
        return n;
    }
}

TEST_CASE("Transicao: com 0 nenhum bloco cobre, com 1 todos, e no meio cada vez mais") {
    CHECK(Cobertos(0.0f) == 0);
    CHECK(Cobertos(1.0f) == 600);
    int antes = 0;
    for (int passo = 1; passo <= 20; ++passo) {
        const int agora = Cobertos(static_cast<float>(passo) / 20.0f);
        CHECK(agora >= antes);
        antes = agora;
    }
    // Um bloco coberto continua coberto com mais cobertura.
    for (int l = 0; l < 20; ++l)
        for (int c = 0; c < 30; ++c)
            for (float k = 0.05f; k < 1.0f; k += 0.05f)
                if (Transicao::Coberto(c, l, 30, 20, k)) CHECK(Transicao::Coberto(c, l, 30, 20, k + 0.05f));
    // Pela metade, a tela esta mais ou menos meio coberta, e o canto de cima a esquerda antes do de baixo.
    CHECK(Cobertos(0.5f) > 200);
    CHECK(Cobertos(0.5f) < 400);
    int esquerda = 0, direita = 0;
    for (int l = 0; l < 20; ++l)
        for (int c = 0; c < 15; ++c) {
            esquerda += Transicao::Coberto(c, l, 30, 20, 0.4f) ? 1 : 0;
            direita += Transicao::Coberto(c + 15, l, 30, 20, 0.4f) ? 1 : 0;
        }
    CHECK(esquerda > direita);
}

TEST_CASE("Transicao: cobre, troca quando a tela fecha, e revela ate parar") {
    Transicao::Andamento a;
    CHECK(a.Agora() == Transicao::Andamento::Fase::Parada);
    CHECK_FALSE(a.Cobrindo());
    a.Cobrir();
    CHECK(a.Cobrindo());
    CHECK_FALSE(a.Coberta());
    float t = 0.0f;
    while (!a.Coberta() && t < 2.0f) { a.Atualizar(0.016f); t += 0.016f; }
    CHECK(a.Coberta());
    CHECK(t == doctest::Approx(Transicao::kParaCobrir).epsilon(0.15));
    a.Revelar();
    CHECK_FALSE(a.Cobrindo());
    CHECK(a.Cobertura() == doctest::Approx(1.0f));
    t = 0.0f;
    while (a.Agora() != Transicao::Andamento::Fase::Parada && t < 2.0f) { a.Atualizar(0.016f); t += 0.016f; }
    CHECK(a.Cobertura() == doctest::Approx(0.0f));
    CHECK(t == doctest::Approx(Transicao::kParaRevelar).epsilon(0.15));
}

TEST_CASE("Transicao: uma troca pedida no meio da revelacao cobre de onde estava") {
    Transicao::Andamento a;
    a.Cobrir();
    for (int i = 0; i < 30; ++i) a.Atualizar(0.016f);
    a.Revelar();
    for (int i = 0; i < 8; ++i) a.Atualizar(0.016f);
    const float meio = a.Cobertura();
    CHECK(meio > 0.0f);
    CHECK(meio < 1.0f);
    a.Cobrir();
    a.Atualizar(0.0f);
    CHECK(a.Cobertura() == doctest::Approx(meio));
    a.Atualizar(0.016f);
    CHECK(a.Cobertura() > meio);
}

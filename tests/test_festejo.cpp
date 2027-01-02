// Os enfeites das datas do ano: o que cai, voa, pula e conta em binario.

#include "doctest.h"

#include <algorithm>
#include <set>

#include "../Source/Interface/Festejo.h"

using namespace Festejo;

TEST_CASE("Festejo: a sorte fica entre 0 e 1, e nao se repete entre vizinhos") {
    std::set<float> vistos;
    for (int i = -50; i < 200; ++i) {
        const float s = Sorte(i, 3);
        CHECK(s >= 0.0f);
        CHECK(s < 1.0f);
        CHECK(s == Sorte(i, 3));
        vistos.insert(s);
    }
    CHECK(vistos.size() == 250);
}

TEST_CASE("Festejo: o que cai desce sempre, e volta por cima sem sumir no meio da tela") {
    const Queda q{30.0f, 90.0f, 4.0f, 8.0f, 14.0f, 40.0f};
    for (int i = 0; i < 30; ++i) {
        CAPTURE(i);
        float antes = Caindo(q, 1200.0f, 800.0f, i, 0.0).y;
        for (int k = 1; k < 2000; ++k) {
            const Pedaco p = Caindo(q, 1200.0f, 800.0f, i, k * 0.016);
            CHECK(p.y >= -40.0f);
            CHECK(p.y <= 840.0f);
            CHECK(p.lado >= 4.0f);
            CHECK(p.lado <= 8.0f);
            // So volta quem ja saiu por baixo.
            if (p.y < antes) CHECK(antes > 835.0f);
            antes = p.y;
        }
    }
}

TEST_CASE("Festejo: o que cai nao trava depois de uma semana com a tela aberta") {
    const Queda q{};
    const double semana = 7.0 * 24.0 * 3600.0;
    const Pedaco a = Caindo(q, 1200.0f, 800.0f, 5, semana);
    const Pedaco b = Caindo(q, 1200.0f, 800.0f, 5, semana + 0.016);
    CHECK(b.y > a.y);
    CHECK(b.y - a.y < 2.0f);
}

TEST_CASE("Festejo: os fogos estouram dos lados, e a luz fica entre 0 e 1") {
    bool estourou = false;
    for (int k = 0; k < 600; ++k) {
        const auto fogos = Fogos(1200.0f, 800.0f, k * 0.05);
        CHECK(fogos.size() <= static_cast<size_t>(kRojoes * kFaiscasPorFogo * kRastroDaFaisca));
        estourou = estourou || fogos.size() >= static_cast<size_t>(kFaiscasPorFogo);
        for (const Faisca& f : fogos) {
            CHECK(f.luz >= 0.0f);
            CHECK(f.luz <= 1.0f);
            CHECK(f.cor >= 0);
            CHECK(f.cor < kCoresDosFogos);
            // O meio da tela, onde esta o titulo, fica livre.
            CHECK((f.x < 490.0f || f.x > 710.0f));
        }
    }
    CHECK(estourou);
}

TEST_CASE("Festejo: o varal fica preso nas pontas e cai no meio") {
    const Ponto de{0.0f, 10.0f}, ate{1000.0f, 30.0f};
    for (const double t : {0.0, 1.7, 90.0}) {
        CHECK(NoVaral(de, ate, 80.0f, 0.0f, t).y == doctest::Approx(10.0f));
        CHECK(NoVaral(de, ate, 80.0f, 1.0f, t).y == doctest::Approx(30.0f));
        CHECK(NoVaral(de, ate, 80.0f, 1.0f, t).x == doctest::Approx(1000.0f));
        CHECK(NoVaral(de, ate, 80.0f, 0.5f, t).y > 90.0f);
    }
}

TEST_CASE("Festejo: o coelho atravessa a tela, some e volta pelo outro lado") {
    const float largura = 1200.0f;
    REQUIRE(Coelho(largura, 0.0).aparece);
    CHECK(Coelho(largura, 0.0).x < 0.0f);
    CHECK_FALSE(Coelho(largura, 0.0).paraEsquerda);
    bool sumiu = false, voltou = false;
    float antes = -1000.0f;
    for (double t = 0.0; t < 60.0; t += 0.02) {
        const Salto s = Coelho(largura, t);
        if (!s.aparece) { sumiu = true; antes = 1.0e6f; continue; }
        CHECK(s.alto >= 0.0f);
        // Sentado, ele esta no chao.
        if (s.pose == 0) CHECK(s.alto == doctest::Approx(0.0f));
        if (!sumiu) CHECK(s.x >= antes);
        if (sumiu && !voltou) {
            voltou = true;
            CHECK(s.paraEsquerda);
            CHECK(s.x > largura);
        }
        antes = s.x;
    }
    CHECK(voltou);
}

TEST_CASE("Festejo: os morcegos voam para o lado que olham") {
    for (int i = 0; i < 8; ++i) {
        const Voo a = Morcego(1200.0f, 800.0f, i, 10.0);
        const Voo b = Morcego(1200.0f, 800.0f, i, 10.05);
        CAPTURE(i);
        CHECK(a.quadro >= 0);
        CHECK(a.quadro <= 2);
        if (std::abs(b.x - a.x) < 100.0f) CHECK((b.x < a.x) == a.paraEsquerda);
    }
}

TEST_CASE("Festejo: a chuva de bits cabe na grade, com uma ponta por coluna") {
    for (const double t : {0.0, 3.3, 1000.0}) {
        std::vector<int> pontas(40, 0);
        for (const Bit& b : ChuvaDeBits(40, 25, t)) {
            CHECK(b.coluna >= 0);
            CHECK(b.coluna < 40);
            CHECK(b.linha >= 0);
            CHECK(b.linha < 25);
            CHECK((b.valor == 0 || b.valor == 1));
            CHECK(b.luz > 0.0f);
            CHECK(b.luz <= 1.0f);
            if (b.ponta) ++pontas[static_cast<size_t>(b.coluna)];
        }
        CHECK(*std::max_element(pontas.begin(), pontas.end()) <= 1);
    }
}

// ---- O 1o de abril ----

TEST_CASE("Festejo: o menu abre certo, e o defeito so vem depois") {
    CHECK_FALSE(Bugado(0.0));
    CHECK_FALSE(Bugado(kEntreBugues - 0.01));
    CHECK(Bugado(kEntreBugues + 0.01));
    CHECK_FALSE(Bugado(kEntreBugues + kUmBugue + 0.01));
    CHECK(LugaresDoDpi(0.0) == std::array<std::size_t, 3>{0, 1, 2});
    CHECK(LugaresDoDpi(kEntreBugues) == std::array<std::size_t, 3>{0, 1, 2});
}

TEST_CASE("Festejo: as letras do DPI trocam a cada defeito, e duas nunca ficam no mesmo lugar") {
    auto antes = LugaresDoDpi(0.0);
    for (int k = 1; k <= 12; ++k) {
        CAPTURE(k);
        const auto agora = LugaresDoDpi(k * kEntreBugues + kUmBugue);
        CHECK(agora != antes);
        CHECK(std::set<std::size_t>(agora.begin(), agora.end()) == std::set<std::size_t>{0, 1, 2});
        // A troca acontece escondida no meio do defeito.
        CHECK(Bugado(k * kEntreBugues + kUmBugue / 2.0));
        antes = agora;
    }
}

// ---- A maquina de Turing ----

TEST_CASE("Festejo: a maquina de Turing conta em binario") {
    MaquinaDeTuring m;
    CHECK(m.Fita() == "0");
    const auto seguinte = [&m] {
        // Um numero novo: a soma comeca e termina.
        int passos = 0;
        while (m.Agora() == MaquinaDeTuring::Estado::AcharOFim && ++passos < 100) m.Passo();
        while (m.Agora() == MaquinaDeTuring::Estado::Somar && ++passos < 100) m.Passo();
        return m.Fita();
    };
    for (const char* numero : {"1", "10", "11", "100", "101", "110", "111", "1000"}) CHECK(seguinte() == numero);
}

TEST_CASE("Festejo: a cabeca da maquina anda no maximo uma casa por passo") {
    MaquinaDeTuring m;
    for (int k = 0; k < 500; ++k) {
        const int antes = m.Cabeca();
        m.Passo();
        CHECK(std::abs(m.Cabeca() - antes) == 1);
    }
}

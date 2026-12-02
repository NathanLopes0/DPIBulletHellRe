// O Natal: quando liga, onde vai o gorro e a neve.

#include "doctest.h"

#include <cmath>

#include "../Source/Regras/Natal.h"

namespace {
    /// Um quadro transparente com retangulos cheios.
    struct Ret {
        int x, y, w, h;
    };
    Natal::Alfa Quadro(const int largura, const int altura, const std::vector<Ret>& cheios) {
        Natal::Alfa a;
        a.largura = largura;
        a.altura = altura;
        a.valores.assign(static_cast<size_t>(largura * altura), 0);
        for (const Ret& r : cheios) {
            for (int y = r.y; y < r.y + r.h; ++y) {
                for (int x = r.x; x < r.x + r.w; ++x) a.valores[static_cast<size_t>(y * largura + x)] = 255;
            }
        }
        return a;
    }
}

// ---- Quando liga ----

TEST_CASE("Natal: liga so em dezembro") {
    CHECK(Natal::Ativo(12, std::nullopt, false));
    for (int mes = 1; mes <= 11; ++mes) {
        CAPTURE(mes);
        CHECK_FALSE(Natal::Ativo(mes, std::nullopt, false));
    }
}

TEST_CASE("Natal: a simulacao fica sem enfeite, a nao ser que peca") {
    CHECK_FALSE(Natal::Ativo(12, std::nullopt, true));
    CHECK(Natal::Ativo(7, true, true));
    CHECK_FALSE(Natal::Ativo(12, false, false));
}

TEST_CASE("Natal: so a folha do professor ganha gorro") {
    CHECK(Natal::FolhaDeProfessor("Assets/Teachers/DPIBHSalles.png"));
    CHECK(Natal::FolhaDeProfessor("C:\\jogo\\Assets\\Teachers\\DPIBHRicardo.png"));
    CHECK_FALSE(Natal::FolhaDeProfessor("Assets/Teachers/Projectiles/DPIBHSallesBloco.png"));
    CHECK_FALSE(Natal::FolhaDeProfessor("Assets/Teachers/DPIBHSalles.json"));
    CHECK_FALSE(Natal::FolhaDeProfessor("Assets/Player/DPIBHPlayer.png"));
    CHECK_FALSE(Natal::FolhaDeProfessor("Assets/DPIBHTitleMainMenu.png"));
}

// ---- Onde o gorro vai ----

TEST_CASE("Natal: o gorro vai na cabeca, centrado e um pouco mais largo que ela") {
    // Uma cabeca de 30 px no alto de um corpo de 128.
    const auto g = Natal::NaCabeca(Quadro(128, 128, {{49, 10, 30, 30}, {39, 40, 50, 80}}));
    REQUIRE(g);
    CHECK(g->centroX == doctest::Approx(64.0f));
    CHECK(g->largura > 30.0f);
    CHECK(g->largura < 40.0f);
    // A aba desce sobre o alto da cabeca, mas nao passa da metade dela.
    CHECK(g->baseY > 10.0f);
    CHECK(g->baseY < 25.0f);
}

TEST_CASE("Natal: o corpo largo embaixo nao alarga o gorro") {
    const auto so = Natal::NaCabeca(Quadro(128, 128, {{49, 10, 30, 30}}));
    const auto comCorpo = Natal::NaCabeca(Quadro(128, 128, {{49, 10, 30, 30}, {0, 40, 128, 88}}));
    REQUIRE(so);
    REQUIRE(comCorpo);
    CHECK(comCorpo->largura == doctest::Approx(so->largura));
    CHECK(comCorpo->centroX == doctest::Approx(so->centroX));
}

TEST_CASE("Natal: no cartao provisorio, o gorro vai no canto, torto") {
    // O cartao ocupa quase a largura inteira.
    const auto g = Natal::NaCabeca(Quadro(128, 128, {{8, 8, 112, 112}}));
    REQUIRE(g);
    CHECK(g->centroX < 64.0f);
    CHECK(g->angulo < -10.0f);
    CHECK(g->largura < 64.0f);
}

TEST_CASE("Natal: sem espaco acima da letra, o gorro desce ate caber inteiro") {
    const auto alfa = Quadro(600, 400, {{100, 20, 100, 150}});
    const auto comEspaco = Natal::NaPrimeiraLetra(alfa);
    const auto semEspaco = Natal::NaPrimeiraLetra(alfa, 15.0f);
    REQUIRE(comEspaco);
    REQUIRE(semEspaco);
    CHECK(semEspaco->baseY > comEspaco->baseY);
    // A ponta do gorro fica abaixo da primeira linha que aparece.
    const float altura = semEspaco->largura * Natal::kAlturaDaImagem / (Natal::kAbaAte - Natal::kAbaDe);
    CHECK(semEspaco->baseY - altura >= 15.0f);
    // E o resto nao muda.
    CHECK(semEspaco->centroX == doctest::Approx(comEspaco->centroX));
    CHECK(semEspaco->largura == doctest::Approx(comEspaco->largura));
}

TEST_CASE("Natal: um quadro vazio nao tem gorro") {
    CHECK_FALSE(Natal::NaCabeca(Quadro(64, 64, {})));
    CHECK_FALSE(Natal::NaPrimeiraLetra(Quadro(64, 64, {})));
}

TEST_CASE("Natal: no titulo, o gorro vai na primeira letra, e nao na de baixo") {
    // O "D" de 100 px, o "P" depois de uma coluna vazia, e embaixo uma linha mais a esquerda.
    const auto g = Natal::NaPrimeiraLetra(Quadro(600, 400, {{100, 20, 100, 150}, {230, 20, 100, 150}, {40, 260, 400, 40}}));
    REQUIRE(g);
    CHECK(g->centroX > 100.0f);
    CHECK(g->centroX < 200.0f);
    CHECK(g->largura < 100.0f);
    CHECK(g->baseY > 20.0f);
    CHECK(g->baseY < 100.0f);
}

// ---- O gorro na tela ----

TEST_CASE("Natal: na tela, o pe da aba fica onde o gorro manda, na escala do desenho") {
    Natal::Gorro g{64.0f, 20.0f, 25.0f, 0.0f};
    Natal::Desenho d;
    d.x = 100.0f;
    d.y = 50.0f;
    d.w = 256.0f;    // o quadro de 128 desenhado no dobro
    d.h = 256.0f;
    d.larguraDoQuadro = 128.0f;
    const auto r = Natal::NaTela(g, d, 32, 27);
    // O pivo e o pe da aba: na tela, em (100 + 64*2, 50 + 20*2).
    CHECK(r.x + r.pivoX == 228);
    CHECK(r.y + r.pivoY == 90);
    // A aba de 25 px vira 50 px: a imagem de 32 fica com 64.
    CHECK(r.w == 64);
    CHECK(r.angulo == doctest::Approx(0.0));
}

TEST_CASE("Natal: o gorro gira com o desenho e vira com o espelho") {
    Natal::Gorro g{64.0f, 20.0f, 25.0f, -6.0f};
    Natal::Desenho d;
    d.w = 128.0f;
    d.h = 128.0f;
    d.larguraDoQuadro = 128.0f;

    // De cabeca para baixo: o pe da aba vai para o outro lado do meio.
    d.angulo = 180.0;
    const auto girado = Natal::NaTela(g, d, 32, 27);
    CHECK(girado.x + girado.pivoX == 64);
    CHECK(girado.y + girado.pivoY == 108);
    CHECK(girado.angulo == doctest::Approx(174.0));

    // Espelhado: o meio vira do outro lado, e a inclinacao tambem.
    d.angulo = 0.0;
    d.espelhado = true;
    g.centroX = 40.0f;
    const auto espelho = Natal::NaTela(g, d, 32, 27);
    CHECK(espelho.x + espelho.pivoX == 88);
    CHECK(espelho.angulo == doctest::Approx(6.0));
}

// ---- A neve ----

TEST_CASE("Natal: a neve cai, balanca e volta por cima, sem sair da tela") {
    Natal::Neve neve(1200.0f, 800.0f, Natal::FlocosPara(1200.0f, 800.0f), 7u);
    REQUIRE(neve.Flocos().size() == 160);
    const float antes = neve.Flocos()[0].y;
    neve.Atualizar(0.1f);
    CHECK(neve.Flocos()[0].y > antes);
    for (int i = 0; i < 3000; ++i) neve.Atualizar(0.05f);
    CHECK(neve.Flocos().size() == 160);
    for (const auto& f : neve.Flocos()) {
        CHECK(f.y >= -f.lado - 40.0f);
        CHECK(f.y <= 800.0f + f.lado + Natal::Neve::kQuedaDoMaior);
        CHECK(f.lado >= Natal::Neve::kMenorLado);
        CHECK(f.lado <= Natal::Neve::kMaiorLado);
        CHECK(f.X() >= f.x - f.balanco - 0.01f);
        CHECK(f.X() <= f.x + f.balanco + 0.01f);
    }
}

TEST_CASE("Natal: a mesma semente da a mesma neve") {
    Natal::Neve a(1200.0f, 800.0f, 30, 11u), b(1200.0f, 800.0f, 30, 11u);
    for (int i = 0; i < 500; ++i) {
        a.Atualizar(0.016f);
        b.Atualizar(0.016f);
    }
    for (size_t i = 0; i < a.Flocos().size(); ++i) {
        CHECK(a.Flocos()[i].X() == b.Flocos()[i].X());
        CHECK(a.Flocos()[i].y == b.Flocos()[i].y);
    }
}

TEST_CASE("Natal: o floco maior cai mais rapido") {
    Natal::Neve neve(1200.0f, 800.0f, 400, 3u);
    float lentoDoGrande = 1e9f, rapidoDoPequeno = 0.0f;
    for (const auto& f : neve.Flocos()) {
        if (f.lado > 5.5f) lentoDoGrande = std::min(lentoDoGrande, f.queda);
        if (f.lado < 3.5f) rapidoDoPequeno = std::max(rapidoDoPequeno, f.queda);
    }
    CHECK(lentoDoGrande > rapidoDoPequeno);
}

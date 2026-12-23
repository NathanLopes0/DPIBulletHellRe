//
// Os sinais dos poderes na luta: quem agiu, quem ficou pronto, e a onda que mostra isso.
//

#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "../Source/Curso/Aprendizados/Sinais.h"

namespace S = Aprendizados::Sinais;
using Aprendizados::Ritmo;
using Aprendizados::Tipo;
using S::Sinal;

namespace {
    /// A leitura de um poder com estas vezes e esta barra.
    S::Leitura Lido(const int vezes, const bool agindo, const float cheia) { return {vezes, {agindo, cheia}}; }
}

TEST_CASE("Sinais: o poder de ritmo avisa quando age, e so entao") {
    constexpr Ritmo kRitmo{8.0f, 12.0f, 3.0f};
    S::Vigia vigia;
    int agiu = 0, pronto = 0;
    constexpr float kQuadro = 1.0f / 60.0f;
    for (int q = 0; q <= 60 * 60; ++q) {
        const float t = static_cast<float>(q) * kQuadro;
        const Sinal s = vigia.Ler({kRitmo.Vezes(t), kRitmo.EmT(t)}, kQuadro);
        if (s == Sinal::Agiu) ++agiu;
        if (s == Sinal::Pronto) ++pronto;
    }
    // Aos 8, 20, 32, 44 e 56 s; ele nunca espera pronto.
    CHECK(agiu == 5);
    CHECK(pronto == 0);
}

TEST_CASE("Sinais: o que guarda a vez avisa que ficou pronto, e depois que agiu") {
    CHECK(S::Entre(Lido(0, false, 0.99f), Lido(0, false, 1.0f)) == Sinal::Pronto);
    CHECK(S::Entre(Lido(0, false, 1.0f), Lido(0, false, 1.0f)) == Sinal::Nenhum);
    // Agiu: contou mais uma vez; ou, quem nao conta, gastou a barra cheia ou comecou a vez com ela.
    CHECK(S::Entre(Lido(0, false, 1.0f), Lido(1, false, 0.0f)) == Sinal::Agiu);
    CHECK(S::Entre(Lido(0, false, 1.0f), Lido(0, false, 0.0f)) == Sinal::Agiu);
    CHECK(S::Entre(Lido(0, false, 1.0f), Lido(0, true, 1.0f)) == Sinal::Agiu);
    // Armado assim que enche (a VM com o snapshot): pronto, e nao agiu.
    CHECK(S::Entre(Lido(0, false, 0.98f), Lido(0, true, 1.0f)) == Sinal::Pronto);
    // A vez que acaba e a barra que recomeca nao sao sinal de nada.
    CHECK(S::Entre(Lido(1, true, 0.02f), Lido(1, false, 0.0f)) == Sinal::Nenhum);
    CHECK(S::Entre(Lido(1, false, 0.3f), Lido(1, false, 0.31f)) == Sinal::Nenhum);
}

TEST_CASE("Sinais: o primeiro quadro so le, sem avisar do que ja estava pronto") {
    S::Vigia vigia;
    CHECK(vigia.Ler(Lido(3, false, 1.0f), 0.016f) == Sinal::Nenhum);
    CHECK(vigia.Ler(Lido(4, false, 0.0f), 0.016f) == Sinal::Agiu);
}

TEST_CASE("Sinais: o que age sem parar aparece na primeira e cala ate descansar") {
    S::Vigia vigia;
    vigia.Ler(Lido(0, false, 0.0f), 0.016f);
    int vistos = 0;
    // Uma vez a cada 0,6 s, por 12 s.
    for (int k = 1; k <= 20; ++k) {
        if (vigia.Ler(Lido(k, false, 0.0f), 0.6f) == Sinal::Agiu) ++vistos;
    }
    CHECK(vistos == 1);
    vigia.Ler(Lido(20, false, 0.0f), S::Vigia::kDescanso);
    CHECK(vigia.Ler(Lido(21, false, 0.0f), 0.016f) == Sinal::Agiu);
    // Ficar pronto e agir logo em seguida sao dois avisos: um nao cala o outro.
    S::Vigia outro;
    outro.Ler(Lido(0, false, 0.9f), 0.016f);
    CHECK(outro.Ler(Lido(0, false, 1.0f), 0.016f) == Sinal::Pronto);
    CHECK(outro.Ler(Lido(1, false, 0.0f), 0.016f) == Sinal::Agiu);
}

TEST_CASE("Sinais: a onda de quem agiu abre e some; a de quem ficou pronto fecha no aluno") {
    const S::Onda comeco = S::OndaDe(Sinal::Agiu, 0.0f), meio = S::OndaDe(Sinal::Agiu, 0.2f);
    CHECK(meio.raio > comeco.raio);
    CHECK(meio.opacidade < comeco.opacidade);
    CHECK(S::OndaDe(Sinal::Agiu, S::Vida(Sinal::Agiu, false)).opacidade == doctest::Approx(0.0f));

    const S::Onda longe = S::OndaDe(Sinal::Pronto, 0.02f), perto = S::OndaDe(Sinal::Pronto, 0.28f);
    CHECK(perto.raio < longe.raio);
    CHECK(perto.opacidade > longe.opacidade);
    CHECK(S::OndaDe(Sinal::Pronto, S::Vida(Sinal::Pronto, false)).opacidade == doctest::Approx(0.0f));
    CHECK(S::OndaDe(Sinal::Nenhum, 0.1f).opacidade == doctest::Approx(0.0f));
}

TEST_CASE("Sinais: o combo e a conexao soltam tres ondas maiores; os outros, uma") {
    CHECK(S::OndaDe(Sinal::Agiu, 0.3f, 1, false).opacidade == doctest::Approx(0.0f));
    CHECK(S::OndaDe(Sinal::Agiu, 0.05f, 1, true).opacidade == doctest::Approx(0.0f));   // a segunda ainda nao saiu
    const S::Onda primeira = S::OndaDe(Sinal::Agiu, 0.3f, 0, true), segunda = S::OndaDe(Sinal::Agiu, 0.3f, 1, true);
    CHECK(primeira.raio > segunda.raio);
    CHECK(primeira.raio > S::OndaDe(Sinal::Agiu, 0.3f).raio);
    CHECK(S::Vida(Sinal::Agiu, true) > S::Vida(Sinal::Agiu, false));
    CHECK(S::OndaDe(Sinal::Agiu, S::Vida(Sinal::Agiu, true) - 0.01f, S::kOndasDoGrande - 1, true).opacidade > 0.0f);
}

TEST_CASE("Sinais: cada classe tem a forma dela, dentro do circulo da onda") {
    const std::vector<Tipo> classes{Tipo::Tiro, Tipo::Movimento, Tipo::Defesa, Tipo::Campo, Tipo::PontoExtra};
    const auto iguais = [](const std::vector<S::Risco>& a, const std::vector<S::Risco>& b) {
        return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](const S::Risco& r, const S::Risco& s) {
            return std::hypot(r.x0 - s.x0, r.y0 - s.y0) + std::hypot(r.x1 - s.x1, r.y1 - s.y1) < 0.001f;
        });
    };
    for (size_t k = 0; k < classes.size(); ++k) {
        const std::vector<S::Risco>& forma = S::Forma(classes[k]);
        REQUIRE_FALSE(forma.empty());
        for (const S::Risco& r : forma) {
            CHECK(std::hypot(r.x0, r.y0) <= 1.001f);
            CHECK(std::hypot(r.x1, r.y1) <= 1.001f);
        }
        for (size_t j = 0; j < k; ++j) CHECK_FALSE(iguais(forma, S::Forma(classes[j])));
    }
}

TEST_CASE("Sinais: os riscos da pressa ficam para tras, revezados, e somem") {
    for (int k = 0; k < S::kRiscos; ++k) {
        S::RiscoDaPressa antes = S::Pressa(0.0f, k);
        int recomecos = 0;
        for (float t = 0.01f; t < 1.2f; t += 0.01f) {
            const S::RiscoDaPressa r = S::Pressa(t, k);
            CHECK(r.de > 0.0f);          // sempre atras do aluno
            CHECK(r.ate > r.de);
            CHECK(r.opacidade >= 0.0f);
            CHECK(r.opacidade <= 1.0f);
            if (r.de < antes.de) ++recomecos;
            else CHECK(r.opacidade < antes.opacidade);   // mais longe, mais apagado
            antes = r;
        }
        CHECK(recomecos >= 3);
    }
    // No mesmo instante, cada um num ponto do caminho: nunca somem todos juntos.
    float maisForte = 0.0f;
    for (int k = 0; k < S::kRiscos; ++k) maisForte = std::max(maisForte, S::Pressa(0.42f, k).opacidade);
    CHECK(maisForte > 0.6f);
    CHECK(S::Pressa(0.42f, 0).de != doctest::Approx(S::Pressa(0.42f, 1).de));
}

TEST_CASE("Sinais: o rastro e das Duvidas que sairam do rumo, e apaga para tras") {
    CHECK_FALSE(S::ForaDoRumo(0.0f, -1600.0f));
    CHECK_FALSE(S::ForaDoRumo(0.0f, -400.0f));   // so mais devagar
    CHECK_FALSE(S::ForaDoRumo(0.0f, 0.0f));      // parada
    CHECK(S::ForaDoRumo(200.0f, -1580.0f));
    CHECK(S::ForaDoRumo(0.0f, 500.0f));          // voltando
    for (int k = 0; k + 1 < S::kRastro; ++k) CHECK(S::OpacidadeDoRastro(k) > S::OpacidadeDoRastro(k + 1));
    CHECK(S::OpacidadeDoRastro(S::kRastro - 1) > 0.0f);
    CHECK(S::OpacidadeDoRastro(S::kRastro) == doctest::Approx(0.0f));
}

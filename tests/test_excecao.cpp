//
// Os sequenciadores da final do Luizinho: as excecoes.
//

#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <set>
#include <vector>

#include "../Source/Attacks/Excecao.h"

using namespace Excecao;

namespace {
    int Contar(const std::vector<Passo>& passos, const Acontece o) {
        return static_cast<int>(std::count_if(passos.begin(), passos.end(), [o](const Passo& p) { return p.o == o; }));
    }
}

TEST_CASE("Excecao: a hierarquia - o except do tipo de cima trata o de baixo") {
    CHECK(EhUm(Tipo::EAccessViolation, Tipo::EExternal));
    CHECK(EhUm(Tipo::EAccessViolation, Tipo::Exception));
    CHECK(EhUm(Tipo::EInOutError, Tipo::Exception));
    CHECK(EhUm(Tipo::EReprovado, Tipo::Exception));
    CHECK(EhUm(Tipo::EInOutError, Tipo::EInOutError));
    CHECK(EhUm(Tipo::EDivByZero, Tipo::EExternal));
    CHECK_FALSE(EhUm(Tipo::EDivByZero, Tipo::EAccessViolation));
    CHECK_FALSE(EhUm(Tipo::EInOutError, Tipo::EExternal));
    CHECK_FALSE(EhUm(Tipo::EAccessViolation, Tipo::EInOutError));
    CHECK_FALSE(EhUm(Tipo::Exception, Tipo::EInOutError));
    CHECK(Pai(Tipo::Exception) == Tipo::Exception);
}

TEST_CASE("Excecao: a excecao sobe ate quem a trata, e cada faixa sem tratamento cai") {
    // Rodada 0: o except de F trata a EInOutError; o finally de g roda no caminho.
    auto p = Propagar(RodadaDaVez(0));
    REQUIRE(p.size() == 4u);
    CHECK(p[0].quadro == 3);
    CHECK(p[0].o == Acontece::Desempilha);   // h, quem lancou
    CHECK(p[1].o == Acontece::Finally);      // g
    CHECK(p[2].o == Acontece::Desempilha);   // g
    CHECK(p[2].quadro == 2);
    CHECK(p[3].o == Acontece::Captura);      // f
    CHECK(p[3].quadro == 1);
    CHECK(QuemCaptura(RodadaDaVez(0)) == 1);

    // A mesma pilha com outra excecao vai ate o programa.
    CHECK(QuemCaptura(RodadaDaVez(1)) == 0);
    CHECK(Contar(Propagar(RodadaDaVez(1)), Acontece::Desempilha) == 3);

    // A hierarquia: o except de F trata a EAccessViolation.
    CHECK(QuemCaptura(RodadaDaVez(2)) == 1);
    CHECK(Contar(Propagar(RodadaDaVez(2)), Acontece::Desempilha) == 1);

    // Ninguem trata: a pilha inteira cai, e a excecao escapa do programa.
    const auto tudo = Propagar(RodadaDaVez(3));
    CHECK(QuemCaptura(RodadaDaVez(3)) == -1);
    CHECK(Contar(tudo, Acontece::Desempilha) == 4);
    CHECK(Contar(tudo, Acontece::Finally) == 1);
    CHECK(tudo.back().o == Acontece::Escapa);

    // A repescagem e um except.
    CHECK(RodadaDaVez(4).lancada == Tipo::EReprovado);
    CHECK(QuemCaptura(RodadaDaVez(4)) == 0);
    CHECK(PlacarDoDesfecho(RodadaDaVez(4)).find("repescagem;") != std::string::npos);
}

TEST_CASE("Excecao: a excecao sobe uma faixa a cada kPorQuadro, e a rodada cabe no relogio") {
    CHECK(kPrimeiro + static_cast<float>(kRodadas) * kPorRodada == doctest::Approx(Fase::kDuracao));
    for (int k = 0; k < kRodadas; ++k) {
        CAPTURE(k);
        const Rodada r = RodadaDaVez(k);
        REQUIRE(!r.pilha.empty());
        CHECK(static_cast<int>(r.pilha.size()) <= kMaiorPilha);
        CHECK(r.pilha.front().funcao == "programa");
        // As chamadas empilham antes do lancamento.
        CHECK(static_cast<float>(r.pilha.size() - 1) * kEntreChamadas < kLancamento);
        const auto passos = Propagar(r);
        const int ultimo = static_cast<int>(r.pilha.size()) - 1;
        for (const Passo& p : passos) {
            if (p.quadro >= 0) CHECK(p.quando == doctest::Approx(static_cast<float>(ultimo - p.quadro) * kPorQuadro));
        }
        // O desfecho e o retorno de quem sobrou acontecem antes da rodada seguinte.
        CHECK(kLancamento + passos.back().quando + kRetorno < kPorRodada);
    }
    CHECK(RodadaDaVez(kRodadas).lancada == RodadaDaVez(0).lancada);
}

TEST_CASE("Excecao: as faixas da pilha ficam no alto, uma embaixo da outra, longe do aluno") {
    for (int k = 0; k < kMaiorPilha; ++k) {
        const Retangulo f = Faixa(k, 1200.0f);
        CHECK(f.x == doctest::Approx(kMargem));
        CHECK(f.x + f.w == doctest::Approx(1200.0f - kMargem));
        // Abaixo do placar (Battle: 16 + 46), com folga.
        CHECK(f.y >= 132.0f);

        if (k > 0) {
            const Retangulo cima = Faixa(k - 1, 1200.0f);
            CHECK(f.y >= cima.y + cima.h);
        }
    }
    // A mais funda para bem acima do aluno (Player: y ate 698).
    const Retangulo funda = Faixa(kMaiorPilha - 1, 1200.0f);
    CHECK(funda.y + funda.h < 400.0f);
}

TEST_CASE("Excecao: a cortina poe um destroco em cima do aluno, de borda a borda") {
    for (const float x : {600.0f, 21.0f, 1179.0f, 333.3f, 0.0f, 1200.0f}) {
        CAPTURE(x);
        const auto xs = Cortina(x, 1200.0f);
        REQUIRE(xs.size() >= 2u);
        const float alvo = std::clamp(x, kMargem, 1200.0f - kMargem);
        bool emCima = false;
        for (const float c : xs) emCima = emCima || std::fabs(c - alvo) < 0.01f;
        CHECK(emCima);
        CHECK(xs.front() >= kMargem - 0.01f);
        CHECK(xs.front() < kMargem + kEntreDestrocos);
        CHECK(xs.back() <= 1200.0f - kMargem + 0.01f);
        CHECK(xs.back() > 1200.0f - kMargem - kEntreDestrocos);
        for (size_t i = 1; i < xs.size(); ++i) CHECK(xs[i] - xs[i - 1] == doctest::Approx(kEntreDestrocos));
    }
}

TEST_CASE("Excecao: a excecao sobe sem cobrir o canto de nenhuma faixa") {
    // O canto fica na esquerda da faixa (Luizinho.
    float maiorCanto = 0.0f;
    for (int k = 0; k < kRodadas; ++k) {
        for (const Quadro& q : RodadaDaVez(k).pilha) {
            const float w = static_cast<float>(Rotulo(q).size()) * 9.5f + 18.0f;
            maiorCanto = std::max(maiorCanto, kMargem + 10.0f + w);
        }
    }
    CHECK(kXMinimo - kAEsquerda - 168.0f / 2.0f > maiorCanto);
    CHECK(kXMaximo - kAEsquerda + 168.0f / 2.0f < 1200.0f - kMargem);
}

TEST_CASE("Excecao: os textos") {
    CHECK(Rotulo(Quadro{"F", Tipo::EInOutError, false}) == "F · except on EInOutError");
    CHECK(Rotulo(Quadro{"G", std::nullopt, true}) == "G · finally");
    CHECK(Rotulo(Quadro{"H", std::nullopt, false}) == "H");
    CHECK(PlacarDasChamadas(RodadaDaVez(0)) == "programa → F → G → H");
    CHECK(PlacarDoLancamento(RodadaDaVez(0)).find("H: reset(prova);  { sem o arquivo }") != std::string::npos);
    CHECK(PlacarDoDesfecho(RodadaDaVez(0)) == "reset(prova);  { sem o arquivo }\nEInOutError capturada em F");
    CHECK(PlacarDoDesfecho(RodadaDaVez(3)) == "p^ := 60;  { p = nil }\nAn unhandled exception occurred: EAccessViolation");
    CHECK(PlacarDoDesfecho(RodadaDaVez(1)) == "p^ := 60;  { p = nil }\nEAccessViolation capturada no programa");
    CHECK(CaraDaExcecao(Tipo::EInOutError) == "EInOutError");
}

TEST_CASE("Excecao: a cortina do Dificil e mais fechada, e ainda tem um destroco em cima do aluno") {
    const Degrau n = DegrauDo(Dificuldade::Nivel::Normal);
    CHECK(n.entreDestrocos == kEntreDestrocos);
    CHECK(n.rapidez == 1.0f);
    const Degrau d = DegrauDo(Dificuldade::Nivel::Dificil);
    CHECK(d.entreDestrocos < n.entreDestrocos);
    CHECK(d.rapidez > 1.0f);
    for (float x = 0.0f; x <= 1200.0f; x += 37.0f) {
        CAPTURE(x);
        CHECK(Cortina(x, 1200.0f) == Cortina(x, 1200.0f, kEntreDestrocos));
        const auto xs = Cortina(x, 1200.0f, d.entreDestrocos);
        CHECK(xs.size() > Cortina(x, 1200.0f).size());
        const float meio = std::clamp(x, kMargem, 1200.0f - kMargem);
        CHECK(std::any_of(xs.begin(), xs.end(), [meio](const float c) { return std::fabs(c - meio) < 0.01f; }));
        for (size_t k = 1; k < xs.size(); ++k) CHECK(xs[k] - xs[k - 1] == doctest::Approx(d.entreDestrocos));
    }
}

TEST_CASE("Excecao: as rodadas sao geradas, e todo desfecho acontece") {
    using T = Excecao::Tipo;
    bool exata = false, hierarquia = false, escapa = false, finally = false;
    std::set<size_t> alturas;
    std::set<int> lancadas;
    for (std::uint32_t semente = 0; semente < 400; ++semente) {
        Variacao::Sorteio s = Variacao::SorteioDa(semente, "StateFinal");
        const Excecao::Rodada r = Excecao::Gerar(s);
        REQUIRE(r.pilha.size() >= 3u);
        REQUIRE(r.pilha.size() <= static_cast<size_t>(Excecao::kMaiorPilha));
        CHECK(r.pilha.front().funcao == "programa");
        CHECK_FALSE(r.pilha.back().captura.has_value());   // quem lanca nao trata a propria
        CHECK(r.lancada != T::EReprovado);
        CHECK(r.lancada != T::Exception);
        alturas.insert(r.pilha.size());
        lancadas.insert(static_cast<int>(r.lancada));
        for (const auto& q : r.pilha) finally = finally || q.finally;
        const int k = Excecao::QuemCaptura(r);
        if (k < 0) { escapa = true; continue; }
        const auto& q = r.pilha[static_cast<size_t>(k)];
        REQUIRE(q.captura.has_value());
        CHECK(Excecao::EhUm(r.lancada, *q.captura));
        if (*q.captura == r.lancada) exata = true; else hierarquia = true;
    }
    CHECK(exata);
    CHECK(hierarquia);
    CHECK(escapa);
    CHECK(finally);
    CHECK(alturas.size() == 2u);
    // A excecao lancada tambem e sorteada: as tres concretas aparecem.
    CHECK(lancadas.size() == 3u);

}

TEST_CASE("Excecao: a ultima rodada de cada volta da luta e sempre o except da repescagem") {
    Variacao::Sorteio s = Variacao::SorteioDa(3u, "StateFinal");
    for (int k = 0; k < 2 * Excecao::kRodadas; ++k) {
        const Excecao::Rodada r = Excecao::RodadaDaLuta(s, k);
        CHECK((r.lancada == Excecao::Tipo::EReprovado) == (k % Excecao::kRodadas == Excecao::kRodadas - 1));
    }
}

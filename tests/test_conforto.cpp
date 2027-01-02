//
// Testa o conforto visual: desligado, nada muda; ligado, nada treme nem pisca depressa.
//

#include <cmath>

#include "doctest.h"

#include "../Source/Curso/Revelacao.h"
#include "../Source/Interface/Conforto.h"
#include "../Source/Interface/Confirmacao.h"
#include "../Source/Motor/Configuracao.h"

namespace {
    /// Liga a opcao so dentro do teste: ela e uma so, e os outros testes contam com ela desligada.
    struct Ligado {
        Ligado() { Conforto::Definir(true); }
        ~Ligado() { Conforto::Definir(false); }
    };

    /// Quantas vezes 'aceso' acende em 'segundos', de milesimo em milesimo.
    template <typename F>
    int Acendidas(const float segundos, F aceso) {
        int n = 0;
        bool antes = false;
        for (int k = 0; k < static_cast<int>(segundos * 1000.0f); ++k) {
            const bool agora = aceso(static_cast<float>(k) / 1000.0f);
            if (agora && !antes) ++n;
            antes = agora;
        }
        return n;
    }
}

TEST_CASE("Conforto: desligado, cada conta devolve o que recebeu") {
    CHECK_FALSE(Conforto::Reduzido());
    CHECK(Conforto::Tremor(12.0f) == 12.0f);
    CHECK(Conforto::Clarao(210.0f) == 210.0f);
    CHECK(Conforto::Metade(0.05f) == 0.05f);
    CHECK(Conforto::TrocasPorSegundo(9.0f) == 9.0f);
    CHECK(Conforto::Pulso(26.0f) == 26.0f);
    CHECK(Conforto::Firme(true));
    CHECK_FALSE(Conforto::Firme(false));
    for (int k = 0; k < 500; ++k) {
        const float t = static_cast<float>(k) * 0.016f;
        CHECK(Conforto::Pisca(t, 0.2f, 0.12f) == (std::fmod(t, 0.2f) < 0.12f));
    }
}

TEST_CASE("Conforto: ligado, a tela nao treme e o clarao enfraquece sem sumir") {
    const Ligado ligado;
    CHECK(Conforto::Tremor(12.0f) == 0.0f);
    CHECK(Conforto::Clarao(210.0f) > 0.0f);
    CHECK(Conforto::Clarao(210.0f) <= 60.0f);
    CHECK(Revelacao::Sacudida(Revelacao::kEstouro + 0.05f).Length() == 0.0f);
}

TEST_CASE("Conforto: ligado, nada pisca mais de duas vezes por segundo, e tudo ainda acende e apaga") {
    const auto rapido = [](const float t) { return Conforto::Pisca(t, 0.16f, 0.08f); };
    CHECK(Acendidas(5.0f, rapido) > 20);
    const Ligado ligado;
    CHECK(Acendidas(5.0f, rapido) == 10);
    // A parte acesa estica na mesma proporcao.
    CHECK(Conforto::Pisca(0.24f, 0.16f, 0.08f));
    CHECK_FALSE(Conforto::Pisca(0.26f, 0.16f, 0.08f));
    // O que ja era lento fica como era.
    CHECK(Conforto::Pisca(0.7f, 1.0f, 0.75f));
    CHECK_FALSE(Conforto::Pisca(0.8f, 1.0f, 0.75f));
    CHECK(Conforto::Metade(0.05f) * 2.0f == doctest::Approx(Conforto::kCicloMinimo));
    CHECK(Conforto::Metade(0.4f) == 0.4f);
    CHECK(Conforto::TrocasPorSegundo(9.0f) == doctest::Approx(4.0f));
    CHECK(Conforto::Pulso(26.0f) == doctest::Approx(12.566f).epsilon(0.001));
    CHECK(Conforto::Pulso(3.0f) == 3.0f);
}

TEST_CASE("Conforto: ligado, o aviso curto e a escolha ficam acesos, e terminam na mesma hora") {
    const auto escolha = [](const float t) { return Confirmacao::ClaraoEm(t); };
    CHECK(Acendidas(1.0f, escolha) > 1);
    const Ligado ligado;
    CHECK(Conforto::Firme(false));
    CHECK(Acendidas(1.0f, escolha) == 1);
    CHECK_FALSE(Confirmacao::ClaraoEm(Confirmacao::kDuracao));
}

TEST_CASE("Configuracao: o conforto nasce desligado, e vai e volta do arquivo") {
    CHECK_FALSE(Configuracao::Dados{}.menosFlashes);
    CHECK_FALSE(Configuracao::Ler("tela_cheia=sim\n").dados.menosFlashes);
    Configuracao::Dados d;
    d.menosFlashes = true;
    const auto lida = Configuracao::Ler(Configuracao::Serializar(d));
    CHECK(lida.problemas.empty());
    CHECK(lida.dados.menosFlashes);
    CHECK_FALSE(lida.dados.telaCheia);
    const auto estragada = Configuracao::Ler("menos_flashes=talvez\n");
    CHECK_FALSE(estragada.dados.menosFlashes);
    CHECK(estragada.problemas.size() == 1u);
}

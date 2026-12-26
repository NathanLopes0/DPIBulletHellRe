//
// Onde cada imagem de botao e cada palavra do rodape ficam.
//

#include "doctest.h"

#include <string>
#include <vector>

#include "../Source/Entrada/Painel.h"
#include "../Source/Interface/Rodape.h"

namespace {
    /// Uma fonte de mentira: cada letra tem metade da altura dela.
    float Medir(const std::string& texto, const int letra) {
        return static_cast<float>(texto.size()) * static_cast<float>(letra) * 0.5f;
    }

    /// O rodape mais cheio do jogo: o da selecao de fases.
    std::vector<Painel::Acao> DaSelecao() {
        using namespace Painel;
        return {{Jogador::Um, Botao::Um, "jogar"},
                {Jogador::Um, Botao::Dois, "dificuldade"},
                {Jogador::Um, Botao::Tres, "boletim"},
                BotaoQuatro(Jogador::Um, "trocar quem joga"),
                BotaoDeSistema(Jogador::Um, Sistema::Start, "menu")};
    }
}

TEST_CASE("Rodape: os pedacos vao em ordem, sem um em cima do outro, e a linha fica centrada") {
    for (const Painel::Jeito jeito : {Painel::Jeito::SoOPainel, Painel::Jeito::ComATecla}) {
        const Rodape::Montagem m = Rodape::Montar(DaSelecao(), jeito, "J1", Rodape::kLetra, 1168.0f, Medir);
        REQUIRE(m.pedacos.size() == 11);   // o "J1", e a imagem e o texto de cada um
        CHECK(m.pedacos.front().eRotulo);
        for (std::size_t k = 1; k < m.pedacos.size(); ++k) {
            CHECK(m.pedacos[k].x > m.pedacos[k - 1].x + m.pedacos[k - 1].largura);
            CHECK(m.pedacos[k].eFigura == (k % 2 == 1));
        }
        CHECK(m.pedacos.front().x == doctest::Approx(-m.largura / 2.0f));
        CHECK(m.pedacos.back().x + m.pedacos.back().largura == doctest::Approx(m.largura / 2.0f));
    }
}

TEST_CASE("Rodape: a letra so encolhe quando a linha nao cabe, e ai cabe") {
    const auto larga = Rodape::Montar(DaSelecao(), Painel::Jeito::ComATecla, "", Rodape::kLetra, 5000.0f, Medir);
    CHECK(larga.letra == Rodape::kLetra);
    const float cabe = larga.largura * 0.8f;
    const auto apertada = Rodape::Montar(DaSelecao(), Painel::Jeito::ComATecla, "", Rodape::kLetra, cabe, Medir);
    CHECK(apertada.letra < Rodape::kLetra);
    CHECK(apertada.largura <= cabe);
}

TEST_CASE("Rodape: toda imagem cabe na faixa, e a tecla e tao larga quanto o nome dela") {
    using namespace Painel;
    const Lados lados[] = {kTodosOsLados, kCimaEBaixo, kParaOsLados, kSoParaCima};
    for (const Jeito jeito : {Jeito::SoOPainel, Jeito::ComATecla}) {
        std::vector<Acao> acoes = DaSelecao();
        for (const Lados l : lados) acoes.push_back(Manche(Jogador::Dois, "x", l));
        for (const Acao& a : acoes) {
            for (const Figura& f : Figuras(a, jeito)) {
                const Rodape::Tamanho t = Rodape::DaFigura(f, Rodape::kLetra, Medir);
                CAPTURE(f.texto);
                CHECK(t.altura <= static_cast<float>(Rodape::kAltura - 6));
                CHECK(t.altura > 0.0f);
                if (f.forma == Figura::Forma::Tecla) {
                    CHECK(t.largura > Medir(f.texto, Rodape::LetraDaFigura(f, Rodape::kLetra)));
                }
            }
        }
    }
}

TEST_CASE("Rodape: sem nada para apertar, nada para desenhar") {
    CHECK(Rodape::Montar({}, Painel::Jeito::SoOPainel, "", Rodape::kLetra, 1000.0f, Medir).pedacos.empty());
}

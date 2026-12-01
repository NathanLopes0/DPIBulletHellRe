//
// O branco da dupla: quem erra demais em pouco tempo fica sem perguntar, ate passar ou ate o
// parceiro explicar.
//

#include "doctest.h"

#include "../Source/Regras/Branco.h"

using Branco::Estado;
using Branco::Fim;

namespace {

    constexpr float kQuadro = 0.016f;

    /// Anda 'segundos' em quadros, a partir de 'agora', com quem explica em 'tempo' (0: ninguem).
    /// Devolve o primeiro fim que nao foi Fim::Nao, e o instante em 'agora'.
    Fim Andar(Estado& e, float& agora, const float segundos, const float tempo) {
        const int quadros = static_cast<int>(segundos / kQuadro + 0.5f);
        for (int q = 0; q < quadros; ++q) {
            agora += kQuadro;
            const Fim f = e.Avancar(agora, kQuadro, tempo);
            if (f != Fim::Nao) return f;
        }
        return Fim::Nao;
    }

    /// Da branco em 'e', a partir de 'agora': tres erros, um por segundo.
    void DarBranco(Estado& e, float& agora) {
        CHECK_FALSE(e.Errou(agora));
        CHECK_FALSE(e.Errou(agora + 1.0f));
        CHECK(e.Errou(agora + 2.0f));
        agora += 2.0f;
    }
}

TEST_CASE("Branco: tres erros dentro de seis segundos dao branco; espalhados, nao") {
    Estado e;
    CHECK_FALSE(e.Errou(10.0f));
    CHECK_FALSE(e.Errou(14.0f));
    // O terceiro, mas o primeiro ja esta a mais de kJanela: nao.
    CHECK_FALSE(e.Errou(10.0f + Branco::kJanela + 0.5f));
    CHECK_FALSE(e.DeBranco());
    // O quarto conta com os dois de antes, que estao dentro da janela.
    CHECK(e.Errou(10.0f + Branco::kJanela + 1.0f));
    CHECK(e.DeBranco());
    CHECK(e.Resto() == doctest::Approx(1.0f));
}

TEST_CASE("Branco: passa sozinho em kDuracao, e na calma depois dele os erros nao dao outro") {
    Estado e;
    float agora = 0.0f;
    DarBranco(e, agora);
    CHECK(Andar(e, agora, Branco::kDuracao / 2.0f, 0.0f) == Fim::Nao);
    CHECK(e.Resto() == doctest::Approx(0.5f).epsilon(0.02));
    CHECK(Andar(e, agora, Branco::kDuracao, 0.0f) == Fim::Sozinho);
    CHECK_FALSE(e.DeBranco());
    // De branco ou na calma, errar nao conta: tres erros logo depois nao dao branco.
    CHECK_FALSE(e.Errou(agora + 0.5f));
    CHECK_FALSE(e.Errou(agora + 1.0f));
    CHECK_FALSE(e.Errou(agora + 1.5f));
    // Passada a calma, os erros voltam a contar - do zero.
    const float depois = agora + Branco::kCalma + 0.5f;
    CHECK_FALSE(e.Errou(depois));
    CHECK_FALSE(e.Errou(depois + 1.0f));
    CHECK(e.Errou(depois + 2.0f));
}

TEST_CASE("Branco: o parceiro perto explica em kExplicar, e se ele se afasta a explicacao recomeca") {
    Estado e;
    float agora = 0.0f;
    DarBranco(e, agora);
    CHECK(Andar(e, agora, 0.5f, Branco::kExplicar) == Fim::Nao);
    CHECK(e.Explicado() == doctest::Approx(0.5f / Branco::kExplicar).epsilon(0.05));
    // Um quadro longe: o anel de quem explica se esvazia de uma vez.
    agora += kQuadro;
    CHECK(e.Avancar(agora, kQuadro, 0.0f) == Fim::Nao);
    CHECK(e.Explicado() == doctest::Approx(0.0f));
    // De volta, e agora sem sair de perto: explicado antes de o branco passar sozinho.
    CHECK(Andar(e, agora, Branco::kExplicar + 0.05f, Branco::kExplicar) == Fim::Explicado);
    CHECK_FALSE(e.DeBranco());
    CHECK(Branco::kExplicar < Branco::kDuracao);
}

TEST_CASE("Branco: os dois de branco, juntos, se lembram devagar, e Acabar tira o outro no mesmo quadro") {
    Estado a, b;
    float agoraA = 0.0f, agoraB = 0.0f;
    DarBranco(a, agoraA);
    DarBranco(b, agoraB);
    // Mais devagar que com quem esta de cabeca fresca, e ainda antes de passar sozinho.
    CHECK(Branco::kLembrarJuntos > Branco::kExplicar);
    CHECK(Branco::kLembrarJuntos < Branco::kDuracao);
    CHECK(Andar(a, agoraA, Branco::kLembrarJuntos - 0.1f, Branco::kLembrarJuntos) == Fim::Nao);
    CHECK(Andar(a, agoraA, 0.2f, Branco::kLembrarJuntos) == Fim::Explicado);
    b.Acabar(agoraA);
    CHECK_FALSE(b.DeBranco());
    // Acabar sem branco nao faz nada.
    b.Acabar(agoraA + 1.0f);
    CHECK_FALSE(b.DeBranco());
}

TEST_CASE("Branco: o tutorial forca o branco, mesmo na calma, e quem ja esta de branco continua") {
    Estado e;
    CHECK(e.Forcar());
    CHECK(e.DeBranco());
    CHECK(e.Resto() == doctest::Approx(1.0f));
    CHECK_FALSE(e.Forcar());
    e.Acabar(2.0f);
    CHECK_FALSE(e.DeBranco());
    // Na calma, os erros nao dao branco, mas o tutorial da.
    CHECK_FALSE(e.Errou(2.5f));
    CHECK(e.Forcar());
    CHECK(e.DeBranco());
}

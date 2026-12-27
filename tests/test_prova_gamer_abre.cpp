//
// A prova final do semestre se abrindo (Interface/ProvaGamerAbre.h): os tempos, os cacos e o quadro.
//

#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <string>

#include "../Source/Interface/ProvaGamerAbre.h"

using namespace ProvaGamerAbre;

namespace {
    constexpr float kQuadro = 1.0f / 60.0f;
    const Vector2 kMeio(100.0f, 230.0f);
    const Vector2 kDestino(600.0f, 380.0f);
    constexpr float kLargura = 130.0f;
    constexpr float kAltura = 250.0f;
    constexpr float kChao = 740.0f;

    float Longe(const Vector2& a, const Vector2& b) { return (a - b).Length(); }

    Caco Um(const float t, const int i, const float quebra = kQuebras[0]) {
        return Pedaco(t, 0, i, kMeio, kLargura, kAltura, quebra, kChao, kDestino);
    }
}

TEST_CASE("ProvaGamerAbre: a tela falha, os cartoes quebram cada vez mais depressa, e o escuro vem depois") {
    CHECK(kSegundaFalha > kFalha + kDuracaoDaFalha);
    CHECK(kQuebras[0] - kAntesDeQuebrar > kSegundaFalha + kDuracaoDaFalha);
    for (std::size_t k = 2; k < kQuebras.size(); ++k) CHECK(kQuebras[k] - kQuebras[k - 1] < kQuebras[k - 1] - kQuebras[k - 2]);
    CHECK(kEscuro > kQuebras.back());
    CHECK(kSobe > kEscuro);
    CHECK(kImpacto > kSobe);
    // Quem vinha apertando do resultado nao pula sem ver nada.
    CHECK(kPodePular >= kFalha);
    CHECK_FALSE(Falhando(kFalha - 0.01f));
    CHECK(Falhando(kFalha + 0.01f));
    CHECK_FALSE(Falhando(kFalha + kDuracaoDaFalha + 0.01f));
    CHECK(Falhando(kSegundaFalha + 0.01f));
}

TEST_CASE("ProvaGamerAbre: o que chega no quadro cai nas semicolcheias da musica, e ela comeca num compasso") {
    for (const float quando : {kNome, kLinhas, kEntreLinhas + kImpacto, kRevela, kEstrelas, kFim, kMusica}) {
        const float passos = (quando - kImpacto) / kSemicolcheia;
        CAPTURE(quando);
        CHECK(passos == doctest::Approx(std::round(passos)).epsilon(0.001));
    }
    CHECK((kMusica - kImpacto) / (16.0f * kSemicolcheia) == doctest::Approx(2.0f));
    // A abertura inteira, na ordem, e as estrelas todas antes do ultimo acorde.
    CHECK(kNome < kLinhas);
    CHECK(kLinhas + 2.0f * kEntreLinhas < kRevela);
    CHECK(kRevela < kEstrelas);
    CHECK(Estrela(kFim, kQuantasEstrelas - 1) == doctest::Approx(1.0f));
    CHECK(kFim < kMusica);
}

TEST_CASE("ProvaGamerAbre: os cartoes quebram de fora para dentro, um de cada lado, e cada um na sua vez") {
    CHECK(VezDe(0, 8) == 0);
    CHECK(VezDe(7, 8) == 1);
    CHECK(VezDe(1, 8) == 2);
    CHECK(VezDe(4, 8) == 7);
    for (const int quantos : {1, 2, 5, 8}) {
        std::set<int> vezes;
        float ultimo = 0.0f;
        for (int k = 0; k < quantos; ++k) {
            vezes.insert(VezDe(k, quantos));
            ultimo = std::max(ultimo, QuandoQuebra(k, quantos));
        }
        CAPTURE(quantos);
        CHECK(vezes.size() == static_cast<std::size_t>(quantos));
        CHECK(*vezes.rbegin() == quantos - 1);
        // Seja qual for o tamanho do semestre, o ultimo e sempre no mesmo instante.
        CHECK(ultimo == doctest::Approx(kQuebras.back()));
    }
}

TEST_CASE("ProvaGamerAbre: o caco sai do cartao, cai no chao e espera la; depois e engolido no impacto") {
    for (int i = 0; i < kCacos; ++i) {
        CAPTURE(i);
        CHECK(Um(kQuebras[0] - 0.01f, i).lado == 0.0f);
        const Caco sai = Um(kQuebras[0], i);
        CHECK(sai.lado > 0.0f);
        CHECK(std::fabs(sai.onde.x - kMeio.x) < kLargura / 2.0f);
        CHECK(std::fabs(sai.onde.y - kMeio.y) < kAltura / 2.0f);
        CHECK(sai.neon == 0.0f);
        // Tambem o do ultimo cartao ja esta parado no chao quando tudo comeca a subir.
        const Caco noChao = Um(kSobe, i, kQuebras.back());
        CHECK(noChao.onde.y <= kChao);
        CHECK(noChao.onde.y >= kChao - 34.0f);
        CHECK(noChao.onde.y == doctest::Approx(Um(kSobe - 0.1f, i, kQuebras.back()).onde.y));
        // No impacto ele chegou ao meio do quadro, em neon, e some.
        const Caco noFim = Um(kImpacto - 0.001f, i);
        CHECK(Longe(noFim.onde, kDestino) < 12.0f);
        CHECK(noFim.neon == 1.0f);
        CHECK(noFim.lado < noChao.lado);
        CHECK(Um(kImpacto, i).lado == 0.0f);
    }
    // E nenhum deles pula de um lugar para outro no caminho.
    for (int i = 0; i < kCacos; i += 7) {
        for (float t = kQuebras[0]; t < kImpacto - 2.0f * kQuadro; t += kQuadro) {
            CAPTURE(t);
            CHECK(Longe(Um(t, i).onde, Um(t + kQuadro, i).onde) < 75.0f);
        }
    }
}

TEST_CASE("ProvaGamerAbre: o terminal escreve letra por letra, acaba antes de os cacos subirem e some no impacto") {
    for (const std::string linha : {kFaltouUma, kOutraVida}) {
        CAPTURE(linha);
        CHECK(Terminal(kEscuro - 0.01f, linha).empty());
        CHECK(Terminal(kEscuro + 3.5f * kPorLetra, linha) == linha.substr(0, 3));
        CHECK(Terminal(kSobe, linha) == linha);
        CHECK(Terminal(kImpacto, linha).empty());
    }
}

TEST_CASE("ProvaGamerAbre: o fundo escurece ate o preto no impacto, e clareia um pouco com o quadro") {
    CHECK(Veu(0.0f) == 0.0f);
    float antes = 0.0f;
    for (float t = 0.0f; t < kImpacto; t += kQuadro) {
        CHECK(Veu(t) >= antes);
        antes = Veu(t);
    }
    CHECK(antes == doctest::Approx(1.0f));
    CHECK(Veu(kFim) < 1.0f);
    CHECK(Veu(kFim) > 0.6f);
}

TEST_CASE("ProvaGamerAbre: um clarao so, e a tela treme com cada cartao, mais no impacto, e para") {
    int claroes = 0;
    for (float t = kQuadro; t < kMusica; t += kQuadro) claroes += Clarao(t) > 0.0f && Clarao(t - kQuadro) == 0.0f ? 1 : 0;
    CHECK(claroes == 1);
    const auto maior = [](const float de) {
        float m = 0.0f;
        for (float t = de; t < de + 0.15f; t += 0.01f) m = std::max(m, Tremor(t).Length());
        return m;
    };
    CHECK(maior(kQuebras[0]) > 1.0f);
    CHECK(maior(kImpacto) > 2.0f * maior(kQuebras[0]));
    CHECK(Tremor(1.0f).Length() == 0.0f);
    CHECK(Tremor(kFim).Length() == 0.0f);
}

TEST_CASE("ProvaGamerAbre: o quadro abre de uma linha de luz ate o tamanho dele, e fica") {
    CHECK(Aberto(kImpacto - 0.01f).x == 0.0f);
    const Vector2 linha = Aberto(kImpacto + 0.05f);
    CHECK(linha.x > 0.6f);
    CHECK(linha.y < 0.1f);
    CHECK(Aberto(kImpacto + 0.33f).y > 1.0f);
    CHECK(Aberto(kNome + 0.5f).x == doctest::Approx(1.0f));
    CHECK(Aberto(kNome + 0.5f).y == doctest::Approx(1.0f));

    CHECK(Aberracao(kNome - 0.01f) == 0.0f);
    CHECK(Aberracao(kNome) > 40.0f);
    CHECK(Aberracao(kFim) < 6.0f);

    // Uma estrela de cada vez, maior no instante em que ela pousa.
    CHECK(Estrela(kEstrelas - 0.01f, 0) == 0.0f);
    CHECK(Estrela(kEstrelas, 0) > 1.5f);
    CHECK(Estrela(kEstrelas, 1) == 0.0f);
    CHECK(Estrela(kEstrelas + kEntreEstrelas + 0.001f, 1) > 1.5f);
}

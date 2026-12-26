//
// O Ponto Extra do co-op: o escudo do parceiro e o feixe ate ele.
//

#include "doctest.h"

#include <algorithm>
#include <cmath>

#include "../Source/Regras/PontoExtra.h"

TEST_CASE("PontoExtra: o escudo pega o projetil que encosta no anel, e nao o de fora") {
    const Vector2 aluno(400.0f, 600.0f);
    const float r = 8.0f;
    CHECK(PontoExtra::NoEscudo(aluno, aluno, r));
    CHECK(PontoExtra::NoEscudo(aluno, aluno + Vector2(PontoExtra::kRaioDoEscudo + r - 0.5f, 0.0f), r));
    CHECK_FALSE(PontoExtra::NoEscudo(aluno, aluno + Vector2(PontoExtra::kRaioDoEscudo + r + 0.5f, 0.0f), r));
    // O raio do projetil conta: um maior e pego mais longe.
    const Vector2 longe = aluno + Vector2(0.0f, PontoExtra::kRaioDoEscudo + 20.0f);
    CHECK_FALSE(PontoExtra::NoEscudo(aluno, longe, 8.0f));
    CHECK(PontoExtra::NoEscudo(aluno, longe, 24.0f));
}

TEST_CASE("PontoExtra: o anel do escudo fecha em volta do aluno, com todos os pontos no raio") {
    const Vector2 c(100.0f, 200.0f);
    const auto anel = PontoExtra::Anel(c, 50.0f, 24);
    REQUIRE(anel.size() == 24u);
    for (size_t k = 0; k < anel.size(); ++k) {
        CHECK((anel[k].first - c).Length() == doctest::Approx(50.0f).epsilon(0.001));
        // Cada lado comeca onde o anterior acabou, e o ultimo fecha no primeiro.
        const auto& proximo = anel[(k + 1) % anel.size()];
        CHECK((anel[k].second - proximo.first).Length() < 0.01f);
    }
    CHECK(PontoExtra::Anel(c, 50.0f, 1).size() == 3u);
}

TEST_CASE("PontoExtra: o feixe sai de quem gastou, chega no parceiro e o rastro se apaga") {
    const Vector2 de(100.0f, 600.0f), ate(500.0f, 600.0f);

    const auto inicio = PontoExtra::FeixeEm(de, ate, 0.0f);
    CHECK(inicio.cabeca);
    CHECK((inicio.cabecaAte - de).Length() < 0.01f);

    // A cabeca anda so para a frente, e e um traco curto.
    float antes = -1.0f;
    for (float t = 0.02f; t < PontoExtra::kViagemDoFeixe; t += 0.05f) {
        const auto f = PontoExtra::FeixeEm(de, ate, t);
        REQUIRE(f.cabeca);
        CHECK(f.cabecaAte.x > antes);
        antes = f.cabecaAte.x;
        CHECK((f.cabecaAte - f.cabecaDe).Length() <= PontoExtra::kTamanhoDoFeixe * 400.0f + 0.01f);
    }

    // Chegou: a cabeca some no parceiro, e o rastro vai de aceso a apagado.
    const auto chegou = PontoExtra::FeixeEm(de, ate, PontoExtra::kViagemDoFeixe);
    CHECK_FALSE(chegou.cabeca);
    CHECK(chegou.rastro == doctest::Approx(1.0f));
    const auto meio = PontoExtra::FeixeEm(de, ate, PontoExtra::kViagemDoFeixe + PontoExtra::kRastroDoFeixe / 2.0f);
    CHECK(meio.rastro == doctest::Approx(0.5f));
    const float fim = PontoExtra::kViagemDoFeixe + PontoExtra::kRastroDoFeixe;
    CHECK_FALSE(PontoExtra::FeixeAceso(fim));
    CHECK(PontoExtra::FeixeEm(de, ate, fim).rastro == 0.0f);
    CHECK_FALSE(PontoExtra::FeixeEm(de, ate, fim).cabeca);
}

TEST_CASE("PontoExtra: de solo, paga o que o aluno ganharia acertando todos os tiros da sobrecarga") {
    // 1,5 s de sobrecarga com um tiro a cada 0,12 s: doze tiros.
    CHECK(PontoExtra::TirosNaSobrecarga() == 12);
    CHECK(PontoExtra::TirosNaSobrecarga(0.0f) == 0);
    CHECK(PontoExtra::kSobrecarga < 3.0f);   // ficou mais curta

    // Abaixo de 60 cada acerto vale o mesmo: doze acertos, doze ganhos.
    const float g = Nota::kGanhoPorAcerto;
    CHECK(PontoExtra::NotaDepois(40.0f, 0, g, 12) == doctest::Approx(40.0f + 12.0f * g));
    // Acima de 60 vale menos, como o tiro vale.
    const float abaixo = PontoExtra::NotaDepois(40.0f, 0, g, 12) - 40.0f;
    const float acima = PontoExtra::NotaDepois(80.0f, 0, g, 12) - 80.0f;
    CHECK(acima < abaixo);
    CHECK(acima > 0.0f);
    // O mesmo que somar acerto por acerto.
    float n = 75.0f;
    for (int i = 0; i < 12; ++i) n = Nota::Somar(n, g, 1);
    CHECK(PontoExtra::NotaDepois(75.0f, 1, g, 12) == doctest::Approx(n));
    // E o teto por dano vale: com tres acertos sofridos, nunca 100.
    CHECK(PontoExtra::NotaDepois(99.5f, 3, g, 12) < 100.0f);
    // A onda cresce com o tempo.
    CHECK(PontoExtra::RaioDaOnda(0.5f) > PontoExtra::RaioDaOnda(0.1f));
}

TEST_CASE("PontoExtra: o bolso de sempre comeca com um e cabe tres; o cheio e o fechado nao ganham nenhum") {
    const PontoExtra::Bolso deSempre;
    CHECK(deSempre.comeca == 1);
    CHECK(deSempre.cabem == 3);
    CHECK(deSempre.menor == 0);
    CHECK(PontoExtra::MaisUm(deSempre, 0) == 1);
    CHECK(PontoExtra::MaisUm(deSempre, 2) == 3);
    CHECK(PontoExtra::MaisUm(deSempre, 3) == 3);
    CHECK(PontoExtra::MaisUm({0, 0, 0}, 0) == 0);
    // A divida se paga com o primeiro que entra.
    CHECK(PontoExtra::MaisUm({1, 3, -1}, -1) == 0);
}

TEST_CASE("PontoExtra: a onda curta para no alcance e se apaga; a de sempre cobre a tela") {
    using PontoExtra::RaioDaOnda;
    using PontoExtra::DuracaoDaOnda;
    using PontoExtra::BrilhoDaOnda;
    using PontoExtra::kTelaToda;
    // A de sempre, do mesmo jeito.
    for (float t = 0.0f; t < 1.0f; t += 0.1f) CHECK(RaioDaOnda(t, kTelaToda) == RaioDaOnda(t));
    CHECK(DuracaoDaOnda(kTelaToda) == PontoExtra::kDuracaoDaOnda);
    CHECK(BrilhoDaOnda(0.0f, kTelaToda) == doctest::Approx(1.0f));
    CHECK(BrilhoDaOnda(PontoExtra::kDuracaoDaOnda, kTelaToda) == doctest::Approx(0.0f));

    constexpr float kAlcance = 200.0f;
    const float dura = DuracaoDaOnda(kAlcance);
    CHECK(dura < 0.5f);
    float antes = -1.0f;
    for (float t = 0.0f; t < dura; t += 0.01f) {
        const float raio = RaioDaOnda(t, kAlcance);
        CHECK(raio >= antes);
        CHECK(raio <= kAlcance);
        // Acesa ate chegar; so entao ela se apaga.
        if (raio < kAlcance) CHECK(BrilhoDaOnda(t, kAlcance) == doctest::Approx(1.0f));
        antes = raio;
    }
    CHECK(antes == doctest::Approx(kAlcance));
    CHECK(BrilhoDaOnda(dura, kAlcance) == doctest::Approx(0.0f));
}

TEST_CASE("PontoExtra: os dois gastando juntos, dentro da janela, e a sincronia") {
    // O parceiro gastou em 10 s.
    CHECK(PontoExtra::EmSincronia(10.0f, 10.0f));                          // no mesmo quadro
    CHECK(PontoExtra::EmSincronia(10.0f + PontoExtra::kJanelaDaSincronia, 10.0f));
    CHECK_FALSE(PontoExtra::EmSincronia(10.0f + PontoExtra::kJanelaDaSincronia + 0.01f, 10.0f));
    // Quem ainda nao gastou nenhum nao sincroniza com ninguem - nem no comeco da luta.
    CHECK_FALSE(PontoExtra::EmSincronia(0.0f, PontoExtra::kNuncaGastou));
    CHECK_FALSE(PontoExtra::EmSincronia(0.2f, PontoExtra::kNuncaGastou));
    // A janela cabe um "Agora!" falado, e e bem menor que a espera entre dois gastos do mesmo aluno.
    CHECK(PontoExtra::kJanelaDaSincronia >= 0.3f);
    CHECK(PontoExtra::kJanelaDaSincronia < PontoExtra::kImunidadeDoPresente);
}

TEST_CASE("PontoExtra: com o convite, a sincronia e responder dentro do anel, que e maior que a combinada") {
    using PontoExtra::kJanelaDaResposta;
    // Quem responde dentro do anel sincroniza; o que passou dele, nao. E a mesma conta, com a janela da
    // resposta: sem o convite, a mesma diferenca nao seria sincronia.
    CHECK(PontoExtra::EmSincronia(10.0f + kJanelaDaResposta, 10.0f, kJanelaDaResposta));
    CHECK_FALSE(PontoExtra::EmSincronia(10.0f + kJanelaDaResposta + 0.01f, 10.0f, kJanelaDaResposta));
    CHECK_FALSE(PontoExtra::EmSincronia(10.0f + 1.0f, 10.0f));
    CHECK(PontoExtra::EmSincronia(10.0f + 1.0f, 10.0f, kJanelaDaResposta));
    // Responder e mais facil que combinar, mas o anel fecha antes do escudo do presente e da espera de
    // quem gastou: cada gasto vale uma sincronia so.
    CHECK(kJanelaDaResposta > PontoExtra::kJanelaDaSincronia);
    CHECK(kJanelaDaResposta < PontoExtra::kImunidadeDoPresente);
}

TEST_CASE("PontoExtra: o anel do convite comeca cheio e se fecha na janela, e quem nunca gastou nao convida") {
    using PontoExtra::RestoDoConvite;
    using PontoExtra::kJanelaDaResposta;
    CHECK(RestoDoConvite(5.0f, 5.0f) == doctest::Approx(1.0f));
    CHECK(RestoDoConvite(5.0f + kJanelaDaResposta / 2.0f, 5.0f) == doctest::Approx(0.5f));
    CHECK(RestoDoConvite(5.0f + kJanelaDaResposta, 5.0f) == doctest::Approx(0.0f));
    CHECK(RestoDoConvite(5.0f + 3.0f, 5.0f) == doctest::Approx(0.0f));
    CHECK(RestoDoConvite(5.0f, PontoExtra::kNuncaGastou) == doctest::Approx(0.0f));
    // Fecha no ritmo da janela que se passa: a combinada fecha antes.
    CHECK(RestoDoConvite(5.25f, 5.0f, PontoExtra::kJanelaDaSincronia) == doctest::Approx(0.5f));
}

namespace {

    /// Os quatro lados da gravidade do jogo de plataforma (Plataforma::Direcao).
    const Vector2 kGravidades[4] = {Vector2(0.0f, 1.0f), Vector2(-1.0f, 0.0f), Vector2(0.0f, -1.0f), Vector2(1.0f, 0.0f)};
    constexpr float kQuadro = 0.016f;

    /// Um quadro da estrela como o jogo o faz: o corpo a move com a velocidade de agora, e a queda
    /// decide a do quadro seguinte (ExtraPointItem::CairNoChao).
    PontoExtra::Estrela Quadro(PontoExtra::Estrela e, const Vector2 g, const float chao, const float dt = kQuadro) {
        e.posicao = e.posicao + e.velocidade * dt;
        return PontoExtra::CairAteOChao(e, g, chao, dt);
    }
}

TEST_CASE("PontoExtra: no jogo de plataforma a estrela cai para o lado da gravidade e para no chao, nos quatro lados") {
    constexpr float kChao = 300.0f;
    for (const Vector2 g : kGravidades) {
        CAPTURE(g.x);
        CAPTURE(g.y);
        const Vector2 lado(-g.y, g.x);
        // Nasce longe do chao, a 123 px ao longo dele, com o pulinho para longe do chao.
        PontoExtra::Estrela e{g * -200.0f + lado * 123.0f, g * -PontoExtra::kPuloDaEstrela};
        float maisLonge = 0.0f, maisPerto = -1.0e9f;
        int quadros = 0;
        while (quadros < 2000 && !(e.velocidade.Length() == 0.0f && Vector2::Dot(e.posicao, g) > kChao - 1.0f)) {
            e = Quadro(e, g, kChao);
            maisLonge = std::min(maisLonge, Vector2::Dot(e.posicao, g) + 200.0f);
            maisPerto = std::max(maisPerto, Vector2::Dot(e.posicao, g));
            // Nunca mais rapida que a queda maxima, e nunca de lado.
            CHECK(Vector2::Dot(e.velocidade, g) <= PontoExtra::kQuedaDaEstrela + PontoExtra::kGravidadeDaEstrela * kQuadro + 1e-3f);
            CHECK(Vector2::Dot(e.velocidade, lado) == doctest::Approx(0.0f));
            ++quadros;
        }
        // O pulinho a afasta do chao antes de cair; ela chega, nao passa dele, e fica onde nasceu ao
        // longo dele - e la que o aluno anda.
        CHECK(maisLonge < -10.0f);
        CHECK(quadros < 2000);
        CHECK(maisPerto <= kChao + 1e-3f);
        CHECK(Vector2::Dot(e.posicao, g) == doctest::Approx(kChao));
        CHECK(Vector2::Dot(e.posicao, lado) == doctest::Approx(123.0f));
        CHECK(e.velocidade.Length() == doctest::Approx(0.0f));
    }
}

TEST_CASE("PontoExtra: a estrela no chao fica nele, e a que passa dele num quadro longo volta, parada") {
    const Vector2 g(-1.0f, 0.0f);   // a parede esquerda, a 40 px da origem
    constexpr float kChao = -40.0f;
    PontoExtra::Estrela e{Vector2(40.0f, 250.0f), Vector2::Zero};
    for (int q = 0; q < 300; ++q) e = Quadro(e, g, kChao);
    CHECK(e.posicao.x == doctest::Approx(40.0f));
    CHECK(e.posicao.y == doctest::Approx(250.0f));
    CHECK(e.velocidade.Length() == doctest::Approx(0.0f));
    // Um quadro de meio segundo, a 10 px do chao e na queda maxima: andaria 50, e para no chao.
    PontoExtra::Estrela longo{Vector2(50.0f, 250.0f), g * PontoExtra::kQuedaDaEstrela};
    longo = Quadro(longo, g, kChao, 0.5f);
    CHECK(longo.posicao.x == doctest::Approx(40.0f));
    CHECK(longo.velocidade.Length() == doctest::Approx(0.0f));
}

TEST_CASE("PontoExtra: com o chao embaixo, a queda e a conta de sempre da estrela") {
    // Longe do chao, um quadro com a gravidade de Baixo faz o mesmo que a queda fora do jogo de
    // plataforma (ExtraPointItem::OnUpdate): acelera ate a queda maxima.
    const Vector2 baixo(0.0f, 1.0f);
    const auto subindo = PontoExtra::CairAteOChao({Vector2(0.0f, 0.0f), Vector2(0.0f, -PontoExtra::kPuloDaEstrela)}, baixo, 1.0e6f, kQuadro);
    CHECK(subindo.velocidade.y == doctest::Approx(-PontoExtra::kPuloDaEstrela + PontoExtra::kGravidadeDaEstrela * kQuadro));
    const auto noMaximo = PontoExtra::CairAteOChao({Vector2(0.0f, 0.0f), Vector2(0.0f, PontoExtra::kQuedaDaEstrela)}, baixo, 1.0e6f, kQuadro);
    CHECK(noMaximo.velocidade.y == doctest::Approx(PontoExtra::kQuedaDaEstrela));
}

TEST_CASE("PontoExtra: a estrela so e puxada de perto, cada vez mais depressa, sem passar do aluno") {
    using PontoExtra::Puxao;
    const Vector2 aluno(400.0f, 600.0f);
    const auto a = [&](const float px) { return aluno - Vector2(px, 0.0f); };
    CHECK(Puxao(a(PontoExtra::kPuxaDe), aluno, kQuadro).Length() == 0.0f);
    CHECK(Puxao(a(500.0f), aluno, kQuadro).Length() == 0.0f);
    CHECK(Puxao(aluno, aluno, kQuadro).Length() == 0.0f);

    const Vector2 longe = Puxao(a(140.0f), aluno, kQuadro), perto = Puxao(a(40.0f), aluno, kQuadro);
    CHECK(longe.x > 0.0f);
    CHECK(longe.y == doctest::Approx(0.0f));
    CHECK(perto.x > longe.x);
    // O aluno corre mais que ela (300 px/s): da para fugir, e e preciso chegar perto.
    CHECK(perto.x < 300.0f * kQuadro);
    // Um quadro longo para nele.
    CHECK((a(40.0f) + Puxao(a(40.0f), aluno, 1.0f)).x == doctest::Approx(aluno.x));
}

//
// As correntes do Vitor: saem dos quatro cantos do campo e prendem o aluno.
//

#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <set>

#include "../Source/Attacks/Correntes.h"
#include "../Source/Attacks/Fase.h"

using namespace Correntes;

namespace {
    const Campo kCampo{40.0f, 30.0f, 1200.0f, 746.0f};
    constexpr float kQuadro = 1.0f / 60.0f;

    float Distancia(const Ponto a, const Ponto b) { return std::hypot(b.x - a.x, b.y - a.y); }

    /// Quanto 'p' se afasta da reta de 'a' a 'b'.
    float ForaDaReta(const Ponto a, const Ponto b, const Ponto p) {
        const float d = Distancia(a, b);
        return std::fabs((b.x - a.x) * (a.y - p.y) - (a.x - p.x) * (b.y - a.y)) / d;
    }

    bool DentroDoCampo(const Ponto p) {
        return p.x >= kCampo.x + kRecuoDoCanto - 0.01f && p.x <= kCampo.x + kCampo.w - kRecuoDoCanto + 0.01f &&
               p.y >= kCampo.y + kRecuoDoCanto - 0.01f && p.y <= kCampo.y + kCampo.h - kRecuoDoCanto + 0.01f;
    }

    /// Uma rajada de saidas fixas, para os testes de uma corrente so.
    Rajada RajadaDe(const Canto c, const float saida) {
        Rajada r;
        r.ordem = {c, Canto::CimaDireita, Canto::BaixoDireita, Canto::BaixoEsquerda};
        r.saida = {saida, saida + 0.5f, saida + 1.0f, saida + 1.5f};
        return r;
    }
}

TEST_CASE("Correntes: os nomes e as fases") {
    CHECK(std::string(kGatilhoDaCorrente) == "corrente");
    CHECK(std::string(kCaraDaCorrente) == "Algema");
    CHECK(FaseDasCorrentes("StateOne"));
    CHECK(FaseDasCorrentes("StateTwo"));
    CHECK_FALSE(FaseDasCorrentes("StateThree"));
    CHECK_FALSE(FaseDasCorrentes("StateFinal"));
    CHECK_FALSE(FaseDasCorrentes(""));
}

TEST_CASE("Correntes: uma em cada canto, por dentro do campo") {
    const Ponto ce = NoCanto(Canto::CimaEsquerda, kCampo);
    const Ponto cd = NoCanto(Canto::CimaDireita, kCampo);
    const Ponto bd = NoCanto(Canto::BaixoDireita, kCampo);
    const Ponto be = NoCanto(Canto::BaixoEsquerda, kCampo);
    CHECK(ce.x == doctest::Approx(kCampo.x + kRecuoDoCanto));
    CHECK(ce.y == doctest::Approx(kCampo.y + kRecuoDoCanto));
    CHECK(cd.x == doctest::Approx(kCampo.x + kCampo.w - kRecuoDoCanto));
    CHECK(cd.y == doctest::Approx(ce.y));
    CHECK(bd.x == doctest::Approx(cd.x));
    CHECK(bd.y == doctest::Approx(kCampo.y + kCampo.h - kRecuoDoCanto));
    CHECK(be.x == doctest::Approx(ce.x));
    CHECK(be.y == doctest::Approx(bd.y));
}

TEST_CASE("Correntes: a rajada - os quatro cantos numa ordem sorteada, uma saindo depois da outra") {
    for (const auto nivel : Dificuldade::kNiveis) {
        const Degrau d = DegrauDo(nivel);
        std::set<std::vector<int>> ordens;
        for (std::uint32_t semente = 1; semente <= 60; ++semente) {
            CAPTURE(semente);
            Variacao::Sorteio s(semente);
            const Rajada r = SortearRajada(s, d);
            std::set<int> cantos;
            std::vector<int> ordem;
            for (const Canto c : r.ordem) {
                cantos.insert(static_cast<int>(c));
                ordem.push_back(static_cast<int>(c));
            }
            CHECK(cantos.size() == 4u);
            ordens.insert(ordem);
            // A primeira avisa desde o comeco; as outras saem no passo sorteado.
            CHECK(r.saida[0] == doctest::Approx(d.aviso));
            for (size_t k = 1; k < r.saida.size(); ++k) {
                const float passo = r.saida[k] - r.saida[k - 1];
                CHECK(passo >= d.entreCorrentesMenor - 0.001f);
                CHECK(passo <= d.entreCorrentesMaior + 0.001f);
            }
            const float entre = EntreRajadas(s, d);
            CHECK(entre >= d.entreRajadasMenor);
            CHECK(entre <= d.entreRajadasMaior);
        }
        // Nao e deterministica: a ordem muda de uma luta para outra.
        CHECK(ordens.size() > 8u);
    }
}

TEST_CASE("Correntes: o Dificil avisa menos e corre mais") {
    const Degrau n = DegrauDo(Dificuldade::Nivel::Normal);
    const Degrau d = DegrauDo(Dificuldade::Nivel::Dificil);
    CHECK(d.aviso < n.aviso);
    CHECK(d.velocidade > n.velocidade);
    CHECK(d.entreRajadasMaior < n.entreRajadasMaior);
    CHECK(d.entreCorrentesMaior < n.entreCorrentesMaior);
    CHECK(d.primeira <= n.primeira);
    // Bem rapido: varias vezes o passo do aluno (300 px/s).
    CHECK(n.velocidade >= 3.5f * 300.0f);
    // Mas sempre com tempo de ver: o aviso e mais que meio segundo.
    CHECK(d.aviso > 0.5f);
}

TEST_CASE("Correntes: em 20 segundos cabem duas rajadas, e nenhuma sai em cima do fim da fase") {
    for (const auto nivel : Dificuldade::kNiveis) {
        const Degrau d = DegrauDo(nivel);
        for (std::uint32_t semente = 1; semente <= 40; ++semente) {
            CAPTURE(semente);
            Variacao::Sorteio s(semente);
            float agora = d.primeira + s.Real(0.0f, kFolgaDaPrimeira);
            int rajadas = 0;
            while (true) {
                const Rajada r = SortearRajada(s, d);
                if (!CabeNaFase(r, agora, Fase::kDuracao)) break;
                CHECK(agora + r.saida.back() <= Fase::kDuracao - kFimDasRajadas);
                ++rajadas;
                agora += r.saida.back() + EntreRajadas(s, d);
            }
            CHECK(rajadas >= 2);
            CHECK(rajadas <= 3);
        }
    }
}

TEST_CASE("Correntes: espera a vez, avisa apontada para o aluno e sai travando a mira") {
    const Degrau d = DegrauDo(Dificuldade::Nivel::Normal);
    Corrente c = Nova(RajadaDe(Canto::CimaEsquerda, 1.5f), 0, d, kCampo);
    CHECK(c.estado == Estado::Esperando);
    CHECK_FALSE(Aparece(c));
    CHECK_FALSE(Saiu(c));
    CHECK(c.espera == doctest::Approx(1.5f - d.aviso));

    Ponto aluno{640.0f, 600.0f};
    int saidas = 0;
    float tempo = 0.0f;
    // Ate sair: espera, depois avisa com a mira no aluno - que anda.
    while (c.estado == Estado::Esperando || c.estado == Estado::Avisando) {
        aluno.x += 2.0f;
        if (Avancar(c, kQuadro, aluno, d, kCampo)) ++saidas;
        tempo += kQuadro;
        if (c.estado == Estado::Avisando) {
            CHECK(Aparece(c));
            CHECK_FALSE(Machuca(c));
            CHECK(c.mira.x == doctest::Approx(aluno.x));
            // Armada perto do canto, tremendo.
            CHECK(Distancia(c.ponta, c.de) <= kArmado + kTremor * 1.5f);
        }
        REQUIRE(tempo < 3.0f);
    }
    CHECK(saidas == 1);
    CHECK(tempo == doctest::Approx(1.5f).epsilon(0.02));
    CHECK(c.estado == Estado::Avancando);
    CHECK(Machuca(c));
    CHECK(Saiu(c));

    // Travada: o aluno foge e o alvo nao muda.
    const Ponto mira = c.mira;
    const Ponto alvo = c.alvo;
    CHECK(mira.x == doctest::Approx(aluno.x));
    for (int q = 0; q < 10 && c.estado == Estado::Avancando; ++q) {
        aluno.x -= 30.0f;
        Avancar(c, kQuadro, aluno, d, kCampo);
        CHECK(c.alvo.x == doctest::Approx(alvo.x));
        CHECK(c.alvo.y == doctest::Approx(alvo.y));
        CHECK(c.mira.x == doctest::Approx(mira.x));
        // Reto: a ponta fica na reta do canto ao alvo.
        CHECK(ForaDaReta(c.de, alvo, c.ponta) < 0.01f);
    }
}

TEST_CASE("Correntes: avanca reto e rapido ate um pouco alem da mira, fica esticada e recua") {
    const Degrau d = DegrauDo(Dificuldade::Nivel::Normal);
    Corrente c = Nova(RajadaDe(Canto::CimaDireita, d.aviso), 0, d, kCampo);
    CHECK(c.estado == Estado::Esperando);
    CHECK(c.espera == doctest::Approx(0.0f));
    const Ponto aluno{500.0f, 500.0f};

    // Avisa ate sair.
    float tempo = 0.0f;
    while (!Avancar(c, kQuadro, aluno, d, kCampo)) {
        tempo += kQuadro;
        REQUIRE(tempo < 2.0f);
    }
    const float dist = Distancia(c.de, c.alvo);
    CHECK(Distancia(c.mira, c.alvo) == doctest::Approx(kAlem).epsilon(0.01));
    CHECK(dist == doctest::Approx(Distancia(c.de, aluno) + kAlem).epsilon(0.01));

    // Ate o alvo na velocidade do degrau.
    float corrida = kQuadro;
    while (c.estado == Estado::Avancando) {
        const Ponto antes = c.ponta;
        Avancar(c, kQuadro, aluno, d, kCampo);
        corrida += kQuadro;
        if (c.estado == Estado::Avancando) {
            CHECK(Distancia(antes, c.ponta) == doctest::Approx(d.velocidade * kQuadro).epsilon(0.02));
        }
        REQUIRE(corrida < 3.0f);
    }
    CHECK(corrida == doctest::Approx(dist / d.velocidade).epsilon(0.05));
    CHECK(c.estado == Estado::NaPonta);
    CHECK_FALSE(Machuca(c));
    CHECK(c.ponta.x == doctest::Approx(c.alvo.x));

    // Esticada um instante, e depois volta.
    float parada = 0.0f;
    while (c.estado == Estado::NaPonta) {
        Avancar(c, kQuadro, aluno, d, kCampo);
        parada += kQuadro;
    }
    CHECK(parada == doctest::Approx(kNaPonta).epsilon(0.15));
    CHECK(c.estado == Estado::Recuando);
    CHECK(Aparece(c));

    float volta = 0.0f;
    while (c.estado == Estado::Recuando) {
        Avancar(c, kQuadro, aluno, d, kCampo);
        volta += kQuadro;
        REQUIRE(volta < 4.0f);
    }
    CHECK(volta == doctest::Approx(dist / d.recuo).epsilon(0.05));
    CHECK(c.estado == Estado::Acabou);
    CHECK_FALSE(Aparece(c));
    CHECK(c.ponta.x == doctest::Approx(c.de.x));
    CHECK(c.ponta.y == doctest::Approx(c.de.y));
    CHECK_FALSE(Avancar(c, kQuadro, aluno, d, kCampo));
}

TEST_CASE("Correntes: o alvo nunca passa da borda, e fica na reta da mira") {
    for (const Canto canto : {Canto::CimaEsquerda, Canto::CimaDireita, Canto::BaixoDireita, Canto::BaixoEsquerda}) {
        const Ponto de = NoCanto(canto, kCampo);
        for (const Ponto mira : {Ponto{640.0f, 400.0f}, Ponto{70.0f, 740.0f}, Ponto{1210.0f, 60.0f},
                                 Ponto{1200.0f, 740.0f}, Ponto{70.0f, 60.0f}, Ponto{640.0f, 750.0f}}) {
            CAPTURE(mira.x);
            CAPTURE(mira.y);
            const Ponto alvo = AlvoDoAvanco(de, mira, kCampo);
            CHECK(DentroDoCampo(alvo));
            if (Distancia(de, mira) > 1.0f && Distancia(de, alvo) > 1.0f) {
                CHECK(ForaDaReta(de, mira, alvo) < 0.05f);
                // Para o mesmo lado da mira, nunca para tras.
                CHECK(((alvo.x - de.x) * (mira.x - de.x) + (alvo.y - de.y) * (mira.y - de.y)) > 0.0f);
            }
        }
    }
    // No meio do campo, kAlem alem da mira.
    const Ponto de = NoCanto(Canto::CimaEsquerda, kCampo);
    const Ponto mira{500.0f, 400.0f};
    CHECK(Distancia(mira, AlvoDoAvanco(de, mira, kCampo)) == doctest::Approx(kAlem).epsilon(0.01));

    // O aluno colado na parede do canto: a corrente chega ate ele, e nao fica no canto.
    for (const Ponto colado : {Ponto{45.0f, 600.0f}, Ponto{640.0f, 34.0f}, Ponto{41.0f, 40.0f}}) {
        CAPTURE(colado.x);
        CAPTURE(colado.y);
        const Ponto alvo = AlvoDoAvanco(de, colado, kCampo);
        CHECK(Distancia(de, alvo) >= Distancia(de, colado) - 0.01f);
    }
}

TEST_CASE("Correntes: presa acompanha o aluno, e solta volta para o canto") {
    const Degrau d = DegrauDo(Dificuldade::Nivel::Normal);
    Corrente c = Nova(RajadaDe(Canto::BaixoEsquerda, d.aviso), 0, d, kCampo);
    const Ponto aluno{700.0f, 500.0f};
    while (!Avancar(c, kQuadro, aluno, d, kCampo)) {}
    Avancar(c, kQuadro, aluno, d, kCampo);
    REQUIRE(c.estado == Estado::Avancando);

    Prender(c, 1, Ponto{690.0f, 505.0f});
    CHECK(c.estado == Estado::Presa);
    CHECK(c.aluno == 1);
    CHECK_FALSE(Machuca(c));
    for (int q = 0; q < 120; ++q) {
        Puxar(c, Ponto{690.0f + static_cast<float>(q) * 0.5f, 505.0f});
        Avancar(c, kQuadro, aluno, d, kCampo);
        CHECK(c.estado == Estado::Presa);
    }
    CHECK(c.ponta.x == doctest::Approx(690.0f + 119.0f * 0.5f));

    Recolher(c);
    CHECK(c.estado == Estado::Recuando);
    CHECK(c.recuaDe.x == doctest::Approx(c.ponta.x));
    int quadros = 0;
    while (c.estado != Estado::Acabou && quadros < 600) {
        Avancar(c, kQuadro, aluno, d, kCampo);
        ++quadros;
    }
    CHECK(c.estado == Estado::Acabou);
    // Puxar fora de Presa nao mexe em nada.
    Puxar(c, Ponto{0.0f, 0.0f});
    CHECK(c.ponta.x == doctest::Approx(c.de.x));
}

TEST_CASE("Correntes: desistir - a que nem apareceu some, a que avisava volta") {
    const Degrau d = DegrauDo(Dificuldade::Nivel::Normal);
    Corrente espera = Nova(RajadaDe(Canto::CimaEsquerda, 3.0f), 0, d, kCampo);
    Recolher(espera);
    CHECK(espera.estado == Estado::Acabou);
    CHECK(Saiu(espera));

    Corrente aviso = Nova(RajadaDe(Canto::CimaEsquerda, d.aviso), 0, d, kCampo);
    Avancar(aviso, kQuadro, Ponto{600.0f, 600.0f}, d, kCampo);
    REQUIRE(aviso.estado == Estado::Avisando);
    Recolher(aviso);
    CHECK(aviso.estado == Estado::Recuando);
    CHECK(Saiu(aviso));
    // Recolher de novo nao recomeca o recuo.
    Avancar(aviso, kQuadro, Ponto{600.0f, 600.0f}, d, kCampo);
    const float t = aviso.t;
    Recolher(aviso);
    CHECK(aviso.t == doctest::Approx(t));
}

TEST_CASE("Correntes: um quadro longo nao pula a saida") {
    const Degrau d = DegrauDo(Dificuldade::Nivel::Dificil);
    Corrente c = Nova(RajadaDe(Canto::CimaEsquerda, 0.9f), 0, d, kCampo);
    // Um quadro so cobre a espera e o aviso inteiro: ela sai nele, uma vez.
    CHECK(Avancar(c, 1.0f, Ponto{600.0f, 500.0f}, d, kCampo));
    CHECK((c.estado == Estado::Avancando || c.estado == Estado::NaPonta));
    CHECK_FALSE(Avancar(c, kQuadro, Ponto{600.0f, 500.0f}, d, kCampo));
}

TEST_CASE("Correntes: a mira pisca mais depressa no fim, e acesa na hora de sair") {
    const float aviso = 0.85f;
    int trocasNoComeco = 0;
    int trocasNoFim = 0;
    bool antes = MiraAcesa(0.0f, aviso);
    for (float t = 0.0f; t < aviso; t += 0.002f) {
        const bool agora = MiraAcesa(t, aviso);
        if (agora != antes) (t < aviso * 0.4f ? trocasNoComeco : trocasNoFim) += 1;
        antes = agora;
    }
    CHECK(trocasNoComeco > 0);
    CHECK(trocasNoFim > trocasNoComeco);
    CHECK(MiraAcesa(aviso * 0.95f, aviso));
    CHECK(MiraAcesa(aviso, aviso));
}

TEST_CASE("Correntes: o tremor e pequeno") {
    for (float t = 0.0f; t < 1.0f; t += 0.01f) {
        const Ponto p = Tremor(t);
        CHECK(std::fabs(p.x) <= kTremor + 0.001f);
        CHECK(std::fabs(p.y) <= kTremor + 0.001f);
    }
}

TEST_CASE("Correntes: o desenho - elos na reta, alternando de frente e de lado") {
    const Ponto de{100.0f, 100.0f};
    const Ponto ate{400.0f, 500.0f};
    const auto elos = Elos(de, ate);
    REQUIRE(elos.size() == static_cast<size_t>(500.0f / kPassoDoElo) + 1);
    CHECK(elos.front().x == doctest::Approx(de.x));
    for (size_t i = 1; i < elos.size(); ++i) {
        CHECK(Distancia(elos[i - 1], elos[i]) == doctest::Approx(kPassoDoElo).epsilon(0.001));
        CHECK(ForaDaReta(de, ate, elos[i]) < 0.01f);
    }
    CHECK(Elos(de, de).size() == 1u);

    const auto tracos = Tracos(de, ate);
    const size_t deFrente = (elos.size() + 1) / 2;
    const size_t deLado = elos.size() / 2;
    CHECK(tracos.size() == deFrente * 16 + deLado * 3);
    for (const Traco& t : tracos) {
        // Nada passa da largura de um elo para fora da reta.
        CHECK(ForaDaReta(de, ate, t.de) <= kMeiaLargura + 0.01f);
        CHECK(ForaDaReta(de, ate, t.ate) <= kMeiaLargura + 0.01f);
    }
    // Os elos se encaixam: cada um e mais comprido que o passo.
    CHECK(2.0f * kMeioElo > kPassoDoElo);
}

TEST_CASE("Correntes: a algema no tornozelo do aluno e o tracejado da mira") {
    const Ponto aluno{300.0f, 300.0f};
    const Ponto centro = Tornozelo(aluno);
    CHECK(centro.x == doctest::Approx(aluno.x));
    CHECK(centro.y == doctest::Approx(aluno.y + kNoTornozelo));
    const auto algema = Algema(centro);
    CHECK(algema.size() == 16u + 16u + 5u);
    // O aro: os pontos dele estao na elipse.
    for (size_t i = 0; i < 16; ++i) {
        const float dx = (algema[i].de.x - centro.x) / kMeiaLarguraDaAlgema;
        const float dy = (algema[i].de.y - centro.y) / kMeiaAlturaDaAlgema;
        CHECK(dx * dx + dy * dy == doctest::Approx(1.0f));
    }
    // O cadeado pendura na frente, embaixo do aro.
    for (size_t i = 32; i < algema.size(); ++i) CHECK(algema[i].de.y > centro.y);

    const auto tracejado = Tracejado(Ponto{0.0f, 0.0f}, Ponto{180.0f, 0.0f});
    CHECK(tracejado.size() == 10u);
    for (const Traco& t : tracejado) {
        CHECK(t.ate.x - t.de.x <= kTraco + 0.01f);
        CHECK(t.ate.x <= 180.0f + 0.01f);
    }
    CHECK(Tracejado(centro, centro).empty());
}

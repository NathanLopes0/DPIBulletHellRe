//
// O Mauro (INF 281 - Pesquisa Operacional 2): a camada pura das provas - o Simplex, o fluxo em rede, o
// branch and bound, a descida e as balas de caramelo.
//

#include "doctest.h"

#include <algorithm>
#include <cstdint>
#include <set>
#include <vector>

#include "../Source/Attacks/BranchAndBound.h"
#include "../Source/Attacks/Caramelo.h"
#include "../Source/Attacks/Descida.h"
#include "../Source/Attacks/FluxoEmRede.h"
#include "../Source/Attacks/Simplex.h"
#include "../Source/Regras/ContaDaNota.h"

namespace {
    constexpr auto kNormal = Dificuldade::Nivel::Normal;
    constexpr auto kDificil = Dificuldade::Nivel::Dificil;
    /// O campo de verdade, e o centro da regiao viavel nele (Mauro.cpp).
    constexpr float kLargura = 1200.0f;
    constexpr float kAltura = 746.0f;
}

// ---- O Simplex ----

TEST_CASE("Simplex: os vertices de um quadrado, o otimo e o inviavel") {
    using namespace Simplex;
    const std::vector<Restricao> quadrado = {{Vector2(1, 0), 10}, {Vector2(0, 1), 10}, {Vector2(-1, 0), 10}, {Vector2(0, -1), 10}};
    const auto v = Vertices(quadrado);
    REQUIRE(v.size() == 4);
    const int o = Otimo(v, Vector2(1.0f, 0.5f));
    REQUIRE(o >= 0);
    CHECK(v[static_cast<std::size_t>(o)].x == doctest::Approx(10.0f));
    CHECK(v[static_cast<std::size_t>(o)].y == doctest::Approx(10.0f));
    CHECK(Viavel(quadrado, Vector2(3, -9)));
    CHECK_FALSE(Viavel(quadrado, Vector2(11, 0)));
    // Uma restricao a mais que ninguem cumpre junto com as outras.
    auto inviavel = quadrado;
    inviavel.push_back({Vector2(1, 0), -20});
    CHECK(Vertices(inviavel).empty());
    CHECK(Otimo({}, Vector2(1, 0)) == -1);
    CHECK(Caminho({}, 0, Vector2(1, 0)).empty());
}

TEST_CASE("Simplex: o caminho so anda para vizinhos, sempre melhora e acaba no otimo") {
    using namespace Simplex;
    for (std::uint32_t semente = 1; semente <= 200; ++semente) {
        CAPTURE(semente);
        Variacao::Sorteio s(semente);
        const auto v = Vertices(Regiao(s));
        REQUIRE(v.size() >= 4);
        const int n = static_cast<int>(v.size());
        for (int de = 0; de < n; ++de) {
            const Vector2 c = Objetivo(v[static_cast<std::size_t>(de)], s);
            const auto caminho = Caminho(v, de, c);
            REQUIRE(caminho.size() >= 2);   // o objetivo novo sempre tem o que andar
            CHECK(caminho.front() == de);
            for (std::size_t k = 1; k < caminho.size(); ++k) {
                const int salto = (caminho[k] - caminho[k - 1] + n) % n;
                CHECK((salto == 1 || salto == n - 1));
                CHECK(Vector2::Dot(c, v[static_cast<std::size_t>(caminho[k])]) >
                      Vector2::Dot(c, v[static_cast<std::size_t>(caminho[k - 1])]));
            }
            CHECK(Vector2::Dot(c, v[static_cast<std::size_t>(caminho.back())]) ==
                  doctest::Approx(Vector2::Dot(c, v[static_cast<std::size_t>(Otimo(v, c))])).epsilon(0.001));
        }
    }
}

TEST_CASE("Simplex: a sensibilidade aperta sem deixar a regiao vazia nem pequena demais") {
    using namespace Simplex;
    CHECK(Apertado(kSensibilidadeDesde - 0.1f, kSensibilidadeDesde) == 0.0f);
    CHECK(Apertado(kSensibilidadeDesde + kDuracaoDoAperto, kSensibilidadeDesde) == doctest::Approx(kAperto));
    for (std::uint32_t semente = 1; semente <= 200; ++semente) {
        Variacao::Sorteio s(semente);
        const auto rs = Regiao(s);
        for (std::size_t k = 0; k < rs.size(); ++k) {
            auto apertada = rs;
            apertada[k].b -= kAperto;
            CHECK(Vertices(apertada).size() >= 3);
            // O centro, com folga para o aluno, continua viavel.
            CHECK(apertada[k].b >= 110.0f);
        }
    }
}

// ---- O fluxo em rede ----

TEST_CASE("FluxoEmRede: o fluxo maximo e o corte minimo, e o corte sao os arcos finos") {
    using namespace FluxoEmRede;
    for (int vez = 0; vez < 6; ++vez) {
        for (const bool espelhada : {false, true}) {
            CAPTURE(vez);
            CAPTURE(espelhada);
            const auto arcos = DaVez(vez, espelhada);
            const Fluxo f = Maximo(arcos);
            CHECK(f.total > 0);
            // Nenhum arco passa do que cabe, e em cada no do meio sai o que entrou.
            std::vector<int> saldo(kNos, 0);
            for (std::size_t i = 0; i < arcos.size(); ++i) {
                CHECK(f.porArco[i] >= 0);
                CHECK(f.porArco[i] <= arcos[i].capacidade);
                saldo[static_cast<std::size_t>(arcos[i].de)] -= f.porArco[i];
                saldo[static_cast<std::size_t>(arcos[i].para)] += f.porArco[i];
            }
            for (const int no : {kA1, kA2, kB1, kB2}) CHECK(saldo[static_cast<std::size_t>(no)] == 0);
            CHECK(saldo[kDestino] == f.total);

            const auto corte = CorteMinimo(arcos);
            int capacidade = 0;
            std::set<std::size_t> finos;
            for (std::size_t i = 0; i < arcos.size(); ++i) if (arcos[i].capacidade == kGargalo) finos.insert(i);
            for (const std::size_t i : corte) capacidade += arcos[i].capacidade;
            CHECK(capacidade == f.total);
            CHECK(std::set<std::size_t>(corte.begin(), corte.end()) == finos);

            // Cortar so um deixa passar; cortar todos, nada - nem ha o que cortar mais.
            auto cortada = arcos;
            cortada[corte.front()].capacidade = 0;
            CHECK(Maximo(cortada).total == f.total - kGargalo);
            for (const std::size_t i : corte) cortada[i].capacidade = 0;
            CHECK(Maximo(cortada).total == 0);
            CHECK(CorteMinimo(cortada).empty());
        }
    }
}

// ---- O branch and bound ----

TEST_CASE("BranchAndBound: poda o pior limite, os limites nunca melhoram, e o que sobra cabe o aluno") {
    using namespace BranchAndBound;
    CHECK(Pior(true, 10, 12) == 0);
    CHECK(Pior(false, 10, 12) == 1);
    const Ret campo{0.0f, 130.0f, kLargura, kAltura - 130.0f};
    for (std::uint32_t semente = 1; semente <= 200; ++semente) {
        for (const bool maximizar : {true, false}) {
            CAPTURE(semente);
            CAPTURE(maximizar);
            Variacao::Sorteio s(semente);
            const Arvore a = Sortear(maximizar, 3, s);
            REQUIRE(a.divisoes.size() == 3);
            int pai = maximizar ? 1000 : -1000;
            std::size_t tiros = 0;
            for (int k = 0; k < 3; ++k) {
                const Divisao& d = a.divisoes[static_cast<std::size_t>(k)];
                CHECK(d.podado == Pior(maximizar, d.z[0], d.z[1]));
                for (const int z : d.z) CHECK((maximizar ? z <= pai : z >= pai));
                CHECK(std::abs(d.z[0] - d.z[1]) >= 3);
                pai = d.z[1 - d.podado];
                // Os dois lados refazem o pedaco, e a grade da poda fica toda no lado podado.
                const Ret r = Sobra(campo, a, k);
                const Ret l0 = Lado(r, d, 0), l1 = Lado(r, d, 1);
                CHECK(l0.w * l0.h + l1.w * l1.h == doctest::Approx(r.w * r.h));
                const Ret podado = Lado(r, d, d.podado);
                for (const Vector2& p : Grade(podado)) CHECK(podado.Contem(p));
                tiros += Grade(podado).size();
            }
            // A reserva do projetil no pool e de 300.
            CHECK(tiros < 280);
            const Ret fim = Sobra(campo, a, 3);
            CHECK(fim.w > 200.0f);
            CHECK(fim.h > 200.0f);
        }
    }
    // A bala jogada na fase cai no que ainda esta aberto, longe da borda.
    const Ret aberto{100.0f, 200.0f, 300.0f, 400.0f};
    for (const Vector2 quer : {Vector2(0, 0), Vector2(250, 300), Vector2(900, 900), Vector2(110, 590)}) {
        const Vector2 p = aberto.MaisPerto(quer, 40.0f);
        CHECK((p.x >= 140.0f && p.x <= 360.0f));
        CHECK((p.y >= 240.0f && p.y <= 560.0f));
    }
    CHECK((aberto.MaisPerto(Vector2(250, 300), 40.0f) - Vector2(250, 300)).Length() < 1e-3f);
    CHECK((aberto.MaisPerto(Vector2(0, 0), 1000.0f) - aberto.Centro()).Length() < 1e-3f);
    Divisao d;
    d.corte = 3;
    CHECK(Texto(d, 0) == "x ≤ 3");
    CHECK(Texto(d, 1) == "x ≥ 4");
}

// ---- A descida ----

TEST_CASE("Descida: um so minimo global, e quem desce acaba no fundo de um vale, nem sempre no global") {
    using namespace Descida;
    int noGlobal = 0, noLocal = 0;
    for (std::uint32_t semente = 1; semente <= 60; ++semente) {
        CAPTURE(semente);
        Variacao::Sorteio s(semente);
        const auto vales = Terreno(Vector2(0, 0), kLargura, kAltura, s);
        REQUIRE(vales.size() == static_cast<std::size_t>(kVales));
        CHECK(std::count_if(vales.begin(), vales.end(), [](const Vale& v) { return v.fundo == kFundoDoGlobal; }) == 1);
        const int global = Global(vales);
        for (const Vector2 de : {Vector2(20, 300), Vector2(1180, 300), Vector2(300, 60), Vector2(900, 60)}) {
            Vector2 p = de;
            int fundo = -1;
            for (int k = 0; k < 1200 && fundo < 0; ++k) {
                const Vector2 r = Rumo(vales, p);
                CHECK(r.Length() == doctest::Approx(1.0f).epsilon(0.01));
                p = p + r * 2.0f;
                fundo = NoFundoDe(vales, p);
            }
            REQUIRE(fundo >= 0);
            CHECK(Altura(vales, p) < Altura(vales, de));
            (fundo == global ? noGlobal : noLocal) += 1;
        }
    }
    CHECK(noGlobal > 0);
    CHECK(noLocal > 0);
    CHECK(Global({}) == -1);
}

// ---- As balas de caramelo e os degraus ----

TEST_CASE("Caramelo: a bala sai da mao, sobe num arco, cai no lugar e pisca antes de sumir") {
    using namespace Caramelo;
    const Vector2 de(100, 100), para(300, 500);
    CHECK((NoAr(de, para, 0.0f) - de).Length() < 1e-3f);
    CHECK((NoAr(de, para, kVoo) - para).Length() < 1e-3f);
    CHECK((NoAr(de, para, kVoo + 3.0f) - para).Length() < 1e-3f);
    CHECK(NoAr(de, para, kVoo / 2.0f).y == doctest::Approx(300.0f - kArco));
    CHECK(Aparece(0.0f, kEspera));
    CHECK(Aparece(kEspera - kPisca - 0.1f, kEspera));
    CHECK_FALSE(Aparece(kEspera, kEspera));
    bool apagou = false;
    for (float t = kEspera - kPisca; t < kEspera; t += 0.02f) apagou = apagou || !Aparece(t, kEspera);
    CHECK(apagou);
}

TEST_CASE("Caramelo: a bala jogada cai longe de quem joga, e o anel enche com as Duvidas ouvidas") {
    using namespace Caramelo;
    const std::vector<Vector2> candidatos = {Vector2(110, 100), Vector2(600, 500), Vector2(900, 500)};
    // O primeiro que esta longe de todos.
    CHECK((Lugar(candidatos, {Vector2(100, 100)}) - candidatos[1]).Length() < 1e-3f);
    CHECK((Lugar(candidatos, {Vector2(100, 100), Vector2(620, 500)}) - candidatos[2]).Length() < 1e-3f);
    CHECK((Lugar(candidatos, {}) - candidatos[0]).Length() < 1e-3f);
    // Ninguem longe o bastante: o que fica mais longe do aluno mais perto.
    CHECK((Lugar({Vector2(110, 100), Vector2(200, 100)}, {Vector2(100, 100)}) - Vector2(200, 100)).Length() < 1e-3f);

    CHECK(Quanto(0.0f) == 0.0f);
    CHECK(Vale(kCusto * 0.9f) == 0);
    CHECK(Vale(kCusto * 1.1f) == 1);
    CHECK(Vale(kCusto * 9.0f) == kRecheada);
    CHECK(Quanto(kCusto / 2.0f) == doctest::Approx(0.5f));
    CHECK(Quanto(kCusto * 5.0f) == 1.0f);

    // kPerguntas Duvidas de longe rendem uma bala, e as outras coisas que dariam nota contam junto.
    Nota::Conta conta(40.0f);
    conta.GuardarOsGanhos();
    for (int k = 0; k < kPerguntas - 1; ++k) conta.Subir(Nota::kGanhoPorAcerto);
    CHECK_FALSE(conta.Resgatar(kCusto));
    conta.Subir(Nota::kGanhoPorAcerto * 1.1f);
    CHECK(conta.Resgatar(kCusto));
}

TEST_CASE("Caramelo: a bala das fases extras fica fora das faixas que a etapa atinge") {
    using namespace Caramelo;
    // As de fases-semestre.json: as colunas (de quatro) de cada rota; e as linhas ou colunas (de cinco) da dualidade.
    const std::vector<std::set<int>> rotas = {{0, 2, 3}, {0, 1, 3}, {0, 1, 2}, {0, 1, 3}, {0, 2, 3}};
    const std::vector<std::set<int>> linhas = {{0, 2, 4}, {}, {1, 3}, {}, {2}};
    const std::vector<std::set<int>> colunas = {{}, {1, 3}, {}, {0, 2, 4}, {2}};
    for (int k = 0; k < 5; ++k) {
        CAPTURE(k);
        const auto t = DaExtra(kFaseDoTransporte, k), d = DaExtra(kFaseDaDualidade, k);
        REQUIRE((t && d));
        CHECK(rotas[static_cast<std::size_t>(k)].count(static_cast<int>(t->x * 4.0f)) == 0);
        CHECK(linhas[static_cast<std::size_t>(k)].count(static_cast<int>(d->y * 5.0f)) == 0);
        CHECK(colunas[static_cast<std::size_t>(k)].count(static_cast<int>(d->x * 5.0f)) == 0);
    }
    CHECK_FALSE(DaExtra(kFaseDoTransporte, 5));
    CHECK_FALSE(DaExtra(Simplex::kFase, 0));
}

TEST_CASE("FluxoEmRede: o destino avisa antes de atirar, e um aviso nao atropela o outro") {
    using namespace FluxoEmRede;
    for (const auto nivel : {kNormal, kDificil}) {
        const Degrau g = DegrauDo(nivel);
        CHECK(kAvisoDoDestino < static_cast<float>(g.entreguesPorAnel) * g.entrePacotes);
        // Da tempo de sair de cima dele, andando (300 px/s).
        CHECK(kAvisoDoDestino * 300.0f > 150.0f);
    }
}

TEST_CASE("Mauro: no Dificil, todo degrau aperta") {
    CHECK(Simplex::DegrauDo(kDificil).tirosDoAnel > Simplex::DegrauDo(kNormal).tirosDoAnel);
    CHECK(Simplex::DegrauDo(kDificil).entreGotas < Simplex::DegrauDo(kNormal).entreGotas);
    CHECK(FluxoEmRede::DegrauDo(kDificil).entrePacotes < FluxoEmRede::DegrauDo(kNormal).entrePacotes);
    CHECK(FluxoEmRede::DegrauDo(kDificil).vidaDoGargalo > FluxoEmRede::DegrauDo(kNormal).vidaDoGargalo);
    CHECK(BranchAndBound::DegrauDo(kDificil).aviso < BranchAndBound::DegrauDo(kNormal).aviso);
    // Mesmo no Dificil, o aviso da poda deixa atravessar meio campo (300 px/s).
    CHECK(BranchAndBound::DegrauDo(kDificil).aviso * 300.0f > 0.4f * kLargura);
    CHECK(BranchAndBound::DegrauDo(kDificil).tirosDaPoda > BranchAndBound::DegrauDo(kNormal).tirosDaPoda);
    CHECK(Descida::DegrauDo(kDificil).entreBolinhas < Descida::DegrauDo(kNormal).entreBolinhas);
}

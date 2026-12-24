//
// O mapa da grade da selecao de fases (Curso/MapaDaGrade.h) e as optativas em materias.json.
//

#include "doctest.h"

#include <cmath>
#include <string>

#include "../Source/Curso/MapaDaGrade.h"
#include "../Source/Curso/Materias.h"

using namespace MapaDaGrade;

// A mesma tela esta em test_arquivos_de_dados.cpp, contra o materias.json de verdade.
namespace {
    /// A tela de verdade: 1200 x 800, com o cartao da materia embaixo a esquerda e o da prova da semana a direita.
    const Tela kTela{1200.0f, 800.0f, {{68.0f, 468.0f, 501.0f}, {910.0f, 1182.0f, 564.0f}}};

    std::vector<Coluna> Obrigatorias(const std::vector<int>& quantas) {
        std::vector<Pedido> pedidos;
        for (const int n : quantas) pedidos.push_back({n, false});
        return Montar(pedidos, kTela);
    }

    /// Nada se cobre: nem os losangos (128 x 64), nem um losango com um cartao.
    void ConferirQueNadaSeCobre(const std::vector<Coluna>& colunas) {
        std::vector<Ponto> todos;
        for (const Coluna& c : colunas) {
            for (const Ponto& p : c.lugares) {
                const float x = p.x - static_cast<float>(c.pagina) * kTela.largura;
                CHECK(x >= 100.0f);
                CHECK(x <= 1100.0f);
                for (const Cartao& cartao : kTela.cartoes) {
                    const bool embaixo = x + 64.0f > cartao.esquerda && x - 64.0f < cartao.direita;
                    if (embaixo) CHECK(p.y + 32.0f < cartao.topo);
                }
                for (const Ponto& q : todos) CHECK(std::fabs(p.x - q.x) / 128.0f + std::fabs(p.y - q.y) / 64.0f > 1.0f);
                todos.push_back(p);
            }
        }
    }
}

TEST_CASE("mapa: a grade de hoje fica exatamente onde sempre ficou") {
    std::vector<Pedido> pedidos = {{1, false}, {1, false}, {5, false}, {5, false}, {1, false},
                                   {1, true}, {1, true}, {1, true}, {1, true}};
    const auto c = Montar(pedidos, kTela);
    REQUIRE(c.size() == 9);
    // margem 100, botao 128: de 164 a 1036, passo 218; de 152 a 624, passo 118.
    const float xs[] = {164.0f, 382.0f, 600.0f, 818.0f, 1036.0f};
    for (size_t i = 0; i < 5; ++i) {
        CHECK(c[i].pagina == 0);
        CHECK(c[i].lugares.front().x == doctest::Approx(xs[i]));
    }
    CHECK(c[0].lugares[0].y == 388.0f);
    for (size_t i = 0; i < 5; ++i) CHECK(c[2].lugares[i].y == 152.0f + 118.0f * static_cast<float>(i));
    CHECK(c[4].lugares[0].y == 388.0f);
    // as optativas: a pagina seguinte, sem o lugar do cartao
    for (size_t i = 0; i < 4; ++i) {
        CHECK(c[5 + i].pagina == 1);
        CHECK(c[5 + i].lugares[0].x == doctest::Approx(1200.0f + xs[i + 1]));
        CHECK(c[5 + i].lugares[0].y == 300.0f);
    }
    CHECK(Paginas(c) == 2);
    ConferirQueNadaSeCobre(c);
}

TEST_CASE("mapa: a coluna que cresce se ajeita: primeiro centrada, depois em zigue-zague") {
    const auto duas = Obrigatorias({1, 1, 2, 1, 1});
    CHECK(duas[2].lugares[0].y == 329.0f);   // em volta do meio, 388
    CHECK(duas[2].lugares[1].y == 447.0f);
    for (int n = 1; n <= 9; ++n) {
        CAPTURE(n);
        const auto c = Obrigatorias({1, 1, n, 5, 1});
        CHECK(c[2].lugares.size() == static_cast<size_t>(n));
        CHECK(c[2].zigueZague == (n > 6));
        CHECK_FALSE(c[2].apertada);
        ConferirQueNadaSeCobre(c);
    }
    CHECK(Obrigatorias({1, 1, 12, 5, 1})[2].apertada);
}

TEST_CASE("mapa: a coluna em cima do cartao para antes dele") {
    for (int n = 1; n <= 6; ++n) {
        CAPTURE(n);
        const auto c = Obrigatorias({n, n, 5, 5, n});
        CHECK_FALSE(c[0].apertada);
        CHECK(c[0].lugares.back().y <= 437.0f);
        ConferirQueNadaSeCobre(c);
    }
}

TEST_CASE("mapa: obrigatorias demais para uma pagina continuam na seguinte, e as optativas depois delas") {
    const auto seis = Obrigatorias({1, 1, 5, 5, 5, 1});
    CHECK(Paginas(seis) == 1);
    for (const Coluna& col : seis) CHECK_FALSE(col.zigueZague);
    ConferirQueNadaSeCobre(seis);
    // a matriz inteira: 36 obrigatorias em oito periodos
    std::vector<Pedido> pedidos = {{5, false}, {5, false}, {5, false}, {5, false},
                                   {5, false}, {5, false}, {4, false}, {2, false}, {1, true}};
    const auto c = Montar(pedidos, kTela);
    ConferirQueNadaSeCobre(c);
    for (size_t i = 0; i + 1 < c.size(); ++i) CHECK(c[i].pagina <= c[i + 1].pagina);
    CHECK(c[0].pagina == 0);
    CHECK(c[7].pagina == 1);
    CHECK(c[8].pagina == 2);
    // a seta de voltar cabe a esquerda da primeira coluna da pagina nova
    for (size_t i = 0; i < 8; ++i) {
        if (c[i].pagina == 1) CHECK(c[i].lugares.front().x - 1200.0f - 64.0f > 181.0f);
    }
}

TEST_CASE("mapa: seis materias por coluna cabem em qualquer curso, de uma a nove colunas") {
    for (int colunas = 1; colunas <= 9; ++colunas) {
        for (int n = 1; n <= 6; ++n) {
            CAPTURE(colunas);
            CAPTURE(n);
            const auto c = Obrigatorias(std::vector<int>(static_cast<size_t>(colunas), n));
            for (const Coluna& col : c) CHECK_FALSE(col.apertada);
            ConferirQueNadaSeCobre(c);
        }
    }
}

TEST_CASE("mapa: a coluna sem materia a vista nao ocupa lugar") {
    // a secreta sozinha numa pagina nova: sem ela aberta, a pagina nao existe
    const std::vector<Pedido> pedidos = {{1, false}, {1, true}, {1, true}, {1, true}, {1, true}, {0, true}};
    const auto c = Montar(pedidos, kTela);
    CHECK(c[5].lugares.empty());
    CHECK(Paginas(c) == 2);
}

TEST_CASE("mapa: as optativas enchem uma linha, depois a de baixo, e so entao a pagina seguinte") {
    CHECK(ColunaDaOptativa(0) == 0);
    CHECK(ColunaDaOptativa(3) == 3);
    CHECK(ColunaDaOptativa(4) == 0);
    CHECK(ColunaDaOptativa(11) == 3);
    CHECK(ColunaDaOptativa(12) == 4);
    ConferirQueNadaSeCobre(Montar({{1, false}, {3, true}, {3, true}, {3, true}, {3, true}, {1, true}}, kTela));
}

TEST_CASE("mapa: a camera chega, e encosta no fim") {
    CHECK(DeslocamentoDa(2, 1200.0f) == doctest::Approx(-2400.0f));
    float x = 0.0f;
    for (int i = 0; i < 10; ++i) x = Aproximar(x, -1200.0f, 0.016f);
    CHECK(x < -600.0f);
    CHECK(x > -1200.0f);
    for (int i = 0; i < 200; ++i) x = Aproximar(x, -1200.0f, 0.016f);
    CHECK(x == -1200.0f);
}

TEST_CASE("materias: a optativa e lida, e conta separado") {
    const auto l = Materias::LerMaterias(R"({ "materias": [
        { "codigo": "A", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "B", "coluna": 1, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "OPT1", "coluna": 2, "optativa": true, "desbloqueio": { "tipo": "aprovadoEm", "materias": ["A"] } }
    ] })");
    CHECK(l.problemas.empty());
    REQUIRE(l.Quantas() == 3);
    CHECK(l.Por(2)->optativa);
    CHECK_FALSE(l.Por(0)->optativa);
    CHECK(l.QuantasColunasObrigatorias() == 2);
    CHECK(l.QuantasColunas() == 3);
    CHECK(l.QuantasObrigatorias() == 2);
}

TEST_CASE("materias: optativa no meio das obrigatorias e avisada") {
    const auto l = Materias::LerMaterias(R"({ "materias": [
        { "codigo": "A", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "OPT1", "coluna": 0, "optativa": true, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "B", "coluna": 1, "desbloqueio": { "tipo": "sempre" } }
    ] })");
    bool avisou = false;
    for (const auto& p : l.problemas) if (p.find("OPT1") != std::string::npos) avisou = true;
    CHECK(avisou);
}

TEST_CASE("materias: na dupla, a materia so abre se estiver aberta para os dois") {
    const auto l = Materias::LerMaterias(R"({ "materias": [
        { "codigo": "A", "coluna": 0, "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "B", "coluna": 1, "desbloqueio": { "tipo": "aprovadoEm", "materias": ["A"] } },
        { "codigo": "C", "coluna": 2, "desbloqueio": { "tipo": "aprovadoEm", "materias": ["B"] } }
    ] })");
    Progresso adiantado;
    adiantado.RegistrarNota(0, 80.0f, Dificuldade::Nivel::Normal);
    adiantado.RegistrarNota(1, 75.0f, Dificuldade::Nivel::Normal);
    Progresso atrasado;
    atrasado.RegistrarNota(0, 70.0f, Dificuldade::Nivel::Normal);

    // Sozinho, cada um ve o seu mapa.
    CHECK(l.DesbloqueadaParaTodos(2, {&adiantado}));
    CHECK_FALSE(l.DesbloqueadaParaTodos(2, {&atrasado}));
    // Juntos, vale o de quem esta mais atras, na ordem que for.
    CHECK(l.DesbloqueadaParaTodos(0, {&adiantado, &atrasado}));
    CHECK(l.DesbloqueadaParaTodos(1, {&adiantado, &atrasado}));
    CHECK_FALSE(l.DesbloqueadaParaTodos(2, {&adiantado, &atrasado}));
    CHECK_FALSE(l.DesbloqueadaParaTodos(2, {&atrasado, &adiantado}));
    CHECK_FALSE(l.DesbloqueadaParaTodos(0, {}));
}

// As ligacoes que acendem. A coluna 0 tem os botoes 0 (y 100) e 1 (y 300), a 1 tem o 2 (y 200),
// e a 2 tem o 3 (y 200): o tronco 0 liga as colunas 0 e 1, em dois pedacos (100-200 e 200-300);
// o tronco 1 liga as colunas 1 e 2, e nao tem pedaco nenhum - os dois botoes estao na mesma altura.
namespace {
    const std::vector<Trecho> kTrechos = {
        {0, -1, 100, 200}, {0, 0, 100}, {0, 1, 300}, {0, 2, 200}, {0, -1, 200, 300},   // tronco 0
        {1, 2, 200}, {1, 3, 200},                                                     // tronco 1
    };
    std::vector<size_t> Quais(const std::vector<Aceso>& a) {
        std::vector<size_t> q;
        for (const Aceso& x : a) q.push_back(x.trecho);
        return q;
    }
}

TEST_CASE("mapa: a luz corre do botao que saiu ao que chegou, so pelo pedaco do tronco entre eles") {
    const auto a = Caminho(kTrechos, 0, 2, 0.1f);
    // o ramo do 0, o pedaco 100-200 e o ramo do 2; o pedaco 200-300 fica apagado
    CHECK(Quais(a) == std::vector<size_t>{0, 1, 3});
    CHECK(a[1].atraso == doctest::Approx(0.0f));    // o ramo de quem saiu, primeiro
    CHECK(a[0].atraso == doctest::Approx(0.1f));    // o pedaco: meio caminho, 0.5 + 0.5 passo
    CHECK(a[2].atraso == doctest::Approx(0.2f));    // o ramo de quem chegou, por ultimo
}

TEST_CASE("mapa: na mesma coluna a luz passa pelos pedacos entre os dois, em ordem") {
    const auto a = Caminho(kTrechos, 0, 1, 0.1f);
    CHECK(Quais(a) == std::vector<size_t>{0, 1, 2, 4});
    CHECK(a[0].atraso < a[3].atraso);   // 100-200 antes de 200-300: a luz desce
}

TEST_CASE("mapa: na mesma altura, so os dois ramos") {
    CHECK(Quais(Caminho(kTrechos, 2, 3, 0.1f)) == std::vector<size_t>{5, 6});
}

TEST_CASE("mapa: sem tronco comum, e ao abrir a tela, nada acende") {
    CHECK(Caminho(kTrechos, 0, 3, 0.1f).empty());    // 0 e 3 nao se tocam
    CHECK(Caminho(kTrechos, -1, 2, 0.1f).empty());   // o primeiro foco
    CHECK(Caminho(kTrechos, 2, 2, 0.1f).empty());
}

TEST_CASE("mapa: a luz e efemera - sobe, fica cheia um instante e some") {
    CHECK(Luz(-0.01f) == 0.0f);
    CHECK(Luz(kSubidaDaLuz / 2.0f) == doctest::Approx(0.5f));
    CHECK(Luz(kSubidaDaLuz + kLuzCheia / 2.0f) == 1.0f);
    const float fim = kSubidaDaLuz + kLuzCheia + kDescidaDaLuz;
    CHECK(Luz(fim - kDescidaDaLuz / 2.0f) == doctest::Approx(0.25f));
    CHECK(Luz(fim) == 0.0f);
    CHECK(Luz(fim + 5.0f) == 0.0f);
}

TEST_CASE("mapa: a luz tambem corre para tras, da coluna da direita para a da esquerda") {
    const auto a = Caminho(kTrechos, 2, 1, 0.1f);
    CHECK(Quais(a) == std::vector<size_t>{2, 3, 4});
    CHECK(a[1].atraso == doctest::Approx(0.0f));    // agora quem saiu e o 2
}

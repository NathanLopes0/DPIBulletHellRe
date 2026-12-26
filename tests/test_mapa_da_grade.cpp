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

TEST_CASE("mapa: a secreta fica separada, embaixo das optativas e no meio, na mesma pagina") {
    for (int linhas = 1; linhas <= kLinhasDasOptativas; ++linhas) {
        CAPTURE(linhas);
        const auto c = Montar({{1, false}, {linhas, true}, {linhas, true}, {linhas, true}, {linhas, true}, {1, true, true}}, kTela);
        CHECK(Paginas(c) == 2);
        CHECK(c[5].pagina == 1);
        CHECK(c[5].secreta);
        CHECK(c[5].lugares[0].x == doctest::Approx((c[1].lugares[0].x + c[4].lugares[0].x) / 2.0f));
        for (size_t i = 1; i <= 4; ++i) {
            CHECK_FALSE(c[i].zigueZague);
            // o nome da optativa de baixo ainda fica acima da moldura da secreta (60 acima do centro)
            CHECK(c[i].lugares.back().y + 50.0f < c[5].lugares[0].y - 60.0f);
        }
        ConferirQueNadaSeCobre(c);
    }
    // a segunda pagina de optativas a leva junto, e sem optativa nenhuma ela ainda tem a ala
    CHECK(Montar({{1, false}, {3, true}, {3, true}, {3, true}, {3, true}, {1, true}, {1, true, true}}, kTela)[6].pagina == 2);
    CHECK(Montar({{1, false}, {1, true, true}}, kTela)[1].pagina == 1);
}

TEST_CASE("mapa: com a secreta fechada, as optativas ficam onde sempre ficaram") {
    const auto sem = Montar({{1, false}, {1, true}, {1, true}}, kTela);
    const auto fechada = Montar({{1, false}, {1, true}, {1, true}, {0, true, true}}, kTela);
    for (size_t i = 0; i < sem.size(); ++i) {
        CHECK(fechada[i].lugares[0].x == sem[i].lugares[0].x);
        CHECK(fechada[i].lugares[0].y == sem[i].lugares[0].y);
    }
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

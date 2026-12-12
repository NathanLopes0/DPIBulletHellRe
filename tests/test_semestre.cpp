//
// O Modo Semestre: quem o abre, o plano das provas e o andamento.
//

#include "doctest.h"

#include <algorithm>
#include <set>
#include <string>
#include <vector>

#include "../Source/Curso/Semestre.h"

namespace {

    Materias::Lista Curso() {
        return Materias::LerMaterias(R"({ "materias": [
            { "codigo": "A", "nome": "INF 1", "professor": "Ana", "chefe": "ana", "coluna": 0,
              "desbloqueio": { "tipo": "sempre" } },
            { "codigo": "B", "nome": "INF 2", "professor": "Bia", "chefe": "bia", "coluna": 1,
              "desbloqueio": { "tipo": "sempre" } },
            { "codigo": "C", "nome": "INF 3", "professor": "Caio", "chefe": "caio", "coluna": 1,
              "desbloqueio": { "tipo": "sempre" } },
            { "codigo": "D", "nome": "INF 4", "professor": "Davi", "chefe": "davi", "coluna": 2,
              "desbloqueio": { "tipo": "sempre" } },
            { "codigo": "E", "nome": "INF 5", "professor": "Eva", "chefe": "eva", "coluna": 2,
              "desbloqueio": { "tipo": "sempre" } },
            { "codigo": "SEM", "nome": "INF 6", "professor": "Sem Chefe", "coluna": 2,
              "desbloqueio": { "tipo": "sempre" } },
            { "codigo": "TCC", "nome": "TCC", "professor": "Tom", "chefe": "tom", "coluna": 3,
              "orientacao": true, "desbloqueio": { "tipo": "sempre" } },
            { "codigo": "SEC", "nome": "INF 7", "professor": "Fer", "chefe": "fer", "coluna": 4,
              "optativa": true, "secreta": true, "desbloqueio": { "tipo": "sempre" } },
            { "codigo": "TUT", "nome": "INF 0", "professor": "Gil", "chefe": "gil", "coluna": 0,
              "tutorial": true, "desbloqueio": { "tipo": "sempre" } }
        ] })");
    }

    /// Duas etapas do grupo das faceis e uma das dificeis, no Dificil e com o agravante 2.
    constexpr const char* kRegras = R"({
        "grupos": { "faceis": ["A", "B", "C"], "dificeis": ["D", "E"] },
        "etapas": [
            { "grupo": "faceis" },
            { "grupo": "faceis" },
            { "grupo": "dificeis", "nivel": "dificil", "agravante": 2 }
        ]
    })";

    bool Menciona(const std::vector<std::string>& problemas, const std::string& trecho) {
        return std::any_of(problemas.begin(), problemas.end(),
                           [&](const std::string& p) { return p.find(trecho) != std::string::npos; });
    }

    std::vector<int> MateriasDo(const std::vector<Semestre::Prova>& provas) {
        std::vector<int> m;
        for (const Semestre::Prova& p : provas) m.push_back(p.materia);
        return m;
    }
}

TEST_CASE("Semestre: o curso de mentira dos testes nao tem problema") {
    CHECK(Curso().problemas.empty());
}

TEST_CASE("Semestre: abre para quem passou na secreta, e so para ele") {
    const Materias::Lista c = Curso();
    Progresso p;
    CHECK_FALSE(Semestre::Liberado(c, p));

    // Passar em tudo o mais nao abre.
    p.RegistrarNota(c.IndiceDe("A"), 100.0f, Dificuldade::Nivel::Dificil);
    p.RegistrarNota(c.IndiceDe("TCC"), 100.0f, Dificuldade::Nivel::Normal);
    CHECK_FALSE(Semestre::Liberado(c, p));

    // Jogar a secreta sem passar tambem nao.
    p.RegistrarNota(c.IndiceDe("SEC"), 59.9f, Dificuldade::Nivel::Normal);
    CHECK_FALSE(Semestre::Liberado(c, p));

    // Passar, em dupla e no Dificil, abre: vale o recorde, em qualquer modo e nivel.
    p.RegistrarNotaDeDupla(c.IndiceDe("SEC"), 60.0f, Dificuldade::Nivel::Dificil, "parceiro");
    CHECK(Semestre::Liberado(c, p));

    // E reprovar depois nao fecha.
    p.RegistrarNota(c.IndiceDe("SEC"), 10.0f, Dificuldade::Nivel::Normal);
    CHECK(Semestre::Liberado(c, p));
}

TEST_CASE("Semestre: as regras lidas") {
    const Materias::Lista c = Curso();
    const Semestre::Regras r = Semestre::LerRegras(kRegras, c);
    REQUIRE(r.problemas.empty());

    REQUIRE(r.GrupoDe("faceis") != nullptr);
    CHECK(r.GrupoDe("faceis")->materias == std::vector<int>{c.IndiceDe("A"), c.IndiceDe("B"), c.IndiceDe("C")});
    CHECK(r.GrupoDe("nenhum") == nullptr);

    REQUIRE(r.etapas.size() == 3);
    CHECK(r.etapas[0].grupo == "faceis");
    CHECK(r.etapas[0].nivel == Dificuldade::Nivel::Normal);
    CHECK(r.etapas[0].agravante == 0);
    CHECK(r.etapas[2].nivel == Dificuldade::Nivel::Dificil);
    CHECK(r.etapas[2].agravante == 2);
}

TEST_CASE("Semestre: a materia que nao se joga sozinha nao entra num grupo") {
    const auto r = Semestre::LerRegras(R"({
        "grupos": { "g": ["A", "TCC", "TUT", "SEM", "NAOEXISTE", "A", 3] },
        "etapas": [ { "grupo": "g" } ]
    })", Curso());
    CHECK(Menciona(r.problemas, "\"TCC\", que pede orientador"));
    CHECK(Menciona(r.problemas, "\"TUT\", que e a fase tutorial"));
    CHECK(Menciona(r.problemas, "\"SEM\", que nao tem batalha"));
    CHECK(Menciona(r.problemas, "\"NAOEXISTE\", que nao existe"));
    CHECK(Menciona(r.problemas, "\"A\" duas vezes"));
    CHECK(Menciona(r.problemas, "nao e um codigo"));
    // Com problema, nao ha semestre.
    CHECK(Semestre::Plano(r, 1).empty());
}

TEST_CASE("Semestre: a etapa com grupo, nivel ou agravante errado") {
    const auto r = Semestre::LerRegras(R"({
        "grupos": { "g": ["A", "B", "C", "D", "E"] },
        "etapas": [
            { "grupo": "nenhum" },
            { "grupo": "g", "nivel": "medio" },
            { "grupo": "g", "agravante": 4 },
            { "grupo": "g", "agravante": 1.5 },
            "g"
        ]
    })", Curso());
    CHECK(Menciona(r.problemas, "a etapa 1 cita o grupo \"nenhum\""));
    CHECK(Menciona(r.problemas, "a etapa 2: o \"nivel\""));
    CHECK(Menciona(r.problemas, "a etapa 3: o \"agravante\""));
    CHECK(Menciona(r.problemas, "a etapa 4: o \"agravante\""));
    CHECK(Menciona(r.problemas, "a etapa 5 deveria ser um objeto"));
}

TEST_CASE("Semestre: o arquivo sem grupos, sem etapas ou quebrado") {
    const Materias::Lista c = Curso();
    CHECK(Menciona(Semestre::LerRegras("{ isto nao e json", c).problemas, "nao e JSON valido"));
    CHECK(Menciona(Semestre::LerRegras(R"({ "etapas": [ { "grupo": "g" } ] })", c).problemas, "\"grupos\""));
    CHECK(Menciona(Semestre::LerRegras(R"({ "grupos": { "g": ["A"] } })", c).problemas, "\"etapas\""));
    CHECK(Menciona(Semestre::LerRegras(R"({ "grupos": { "g": ["A"] }, "etapas": [] })", c).problemas, "\"etapas\""));
    CHECK(Menciona(Semestre::LerRegras(R"({ "grupos": { "g": [] }, "etapas": [ { "grupo": "g" } ] })", c).problemas,
                   "pelo menos um"));
}

TEST_CASE("Semestre: as etapas tem de caber sem repetir materia") {
    const Materias::Lista c = Curso();
    // Tres etapas de um grupo de duas: a terceira repetiria.
    const auto apertado = Semestre::LerRegras(R"({
        "grupos": { "g": ["A", "B"] },
        "etapas": [ { "grupo": "g" }, { "grupo": "g" }, { "grupo": "g" } ]
    })", c);
    CHECK(Menciona(apertado.problemas, "nao cabem"));
    CHECK(Semestre::Plano(apertado, 7).empty());

    // Cabe, mas so de um jeito: a primeira etapa nao pode ficar com a A, a unica da segunda. O
    // sorteio troca a da primeira quando precisa, em toda semente.
    const auto justo = Semestre::LerRegras(R"({
        "grupos": { "x": ["A", "B"], "y": ["A"] },
        "etapas": [ { "grupo": "x" }, { "grupo": "y" } ]
    })", c);
    REQUIRE(justo.problemas.empty());
    for (std::uint32_t semente = 0; semente < 50; ++semente) {
        CHECK(MateriasDo(Semestre::Plano(justo, semente)) == std::vector<int>{c.IndiceDe("B"), c.IndiceDe("A")});
    }
}

TEST_CASE("Semestre: o plano - uma materia do grupo por etapa, sem repetir, e a mais facil antes") {
    const Materias::Lista c = Curso();
    const Semestre::Regras r = Semestre::LerRegras(kRegras, c);
    REQUIRE(r.problemas.empty());
    const std::vector<int>& faceis = r.GrupoDe("faceis")->materias;
    const std::vector<int>& dificeis = r.GrupoDe("dificeis")->materias;
    const auto naOrdem = [&](const int m) { return std::find(faceis.begin(), faceis.end(), m) - faceis.begin(); };

    std::set<std::vector<int>> diferentes;
    std::set<int> sairam;
    for (std::uint32_t semente = 0; semente < 200; ++semente) {
        const std::vector<Semestre::Prova> plano = Semestre::Plano(r, semente);
        REQUIRE(plano.size() == 3);
        const std::vector<int> m = MateriasDo(plano);

        // Do grupo da etapa, e sem repetir.
        CHECK(std::find(faceis.begin(), faceis.end(), m[0]) != faceis.end());
        CHECK(std::find(faceis.begin(), faceis.end(), m[1]) != faceis.end());
        CHECK(std::find(dificeis.begin(), dificeis.end(), m[2]) != dificeis.end());
        CHECK(m[0] != m[1]);
        // As duas das faceis, da mais facil para a mais dificil.
        CHECK(naOrdem(m[0]) < naOrdem(m[1]));
        // O nivel e o agravante sao os da etapa.
        CHECK(plano[0].nivel == Dificuldade::Nivel::Normal);
        CHECK(plano[0].agravante == 0);
        CHECK(plano[2].nivel == Dificuldade::Nivel::Dificil);
        CHECK(plano[2].agravante == 2);

        // A mesma semente, o mesmo semestre.
        CHECK(MateriasDo(Semestre::Plano(r, semente)) == m);
        diferentes.insert(m);
        sairam.insert(m.begin(), m.end());
    }
    // Sorteia de verdade: todas as combinacoes saem (3 pares das faceis vezes 2 das dificeis), e
    // toda materia dos grupos aparece.
    CHECK(diferentes.size() == 6);
    CHECK(sairam.size() == 5);
}

TEST_CASE("Semestre: o andamento ate o fim, aprovado em tudo") {
    Semestre::Andamento a({{1, Dificuldade::Nivel::Normal, 0}, {2, Dificuldade::Nivel::Normal, 0},
                           {3, Dificuldade::Nivel::Dificil, 2}});
    REQUIRE(a.Atual() != nullptr);
    CHECK(a.Atual()->materia == 1);
    CHECK(a.Feitas() == 0);
    CHECK_FALSE(a.Acabou());

    a.Registrar(60.0f);
    CHECK(a.Atual()->materia == 2);
    a.Registrar(80.0f);
    REQUIRE(a.Atual() != nullptr);
    CHECK(a.Atual()->materia == 3);
    CHECK(a.Atual()->agravante == 2);
    a.Registrar(100.0f);

    CHECK(a.Atual() == nullptr);
    CHECK(a.Acabou());
    CHECK(a.Concluido());
    CHECK(a.Feitas() == 3);
    CHECK(a.Aprovadas() == 3);
    CHECK(a.CR() == doctest::Approx(80.0f));
}

TEST_CASE("Semestre: reprovar encerra o semestre") {
    Semestre::Andamento a({{1, Dificuldade::Nivel::Normal, 0}, {2, Dificuldade::Nivel::Normal, 0},
                           {3, Dificuldade::Nivel::Dificil, 2}});
    a.Registrar(70.0f);
    a.Registrar(59.99f);
    CHECK(a.Acabou());
    CHECK_FALSE(a.Concluido());
    CHECK(a.Atual() == nullptr);
    CHECK(a.Aprovadas() == 1);
    // O CR conta a reprovada.
    CHECK(a.CR() == doctest::Approx((70.0f + 59.99f) / 2.0f));

    // Depois do fim, nada muda.
    a.Registrar(100.0f);
    CHECK(a.Feitas() == 2);
    CHECK(a.Aprovadas() == 1);
}

TEST_CASE("Semestre: sem provas, o semestre ja nasce acabado") {
    Semestre::Andamento a({});
    CHECK(a.Acabou());
    CHECK_FALSE(a.Concluido());
    CHECK(a.Atual() == nullptr);
    CHECK(a.CR() == 0.0f);
    a.Registrar(90.0f);
    CHECK(a.Feitas() == 0);
}

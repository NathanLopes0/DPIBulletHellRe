//
// O Modo Semestre: quem o abre, a escolha dele, o plano das provas e o andamento.
//

#include "doctest.h"

#include <algorithm>
#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include "../Source/Curso/Semestre.h"
#include "../Source/Interface/QuadroDoSemestre.h"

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

    /// Duas etapas do grupo das faceis e uma das dificeis, no Dificil, com o agravante 2, uma fase extra e o
    /// aperto 3 e a musica dela.
    constexpr const char* kRegras = R"({
        "grupos": { "faceis": ["A", "B", "C"], "dificeis": ["D", "E"] },
        "etapas": [
            { "grupo": "faceis" },
            { "grupo": "faceis" },
            { "grupo": "dificeis", "nivel": "dificil", "agravante": 2, "fasesExtras": 1, "aperto": 3, "apertoDaDupla": 1,
              "musica": "brava.ogg", "musicaPorFase": true }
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

TEST_CASE("Semestre: na tela de dificuldade os lados trocam o nivel; o semestre fica embaixo, e as horas, embaixo dele") {
    using Dificuldade::Nivel;
    using Em = Semestre::Cursor::Em;
    const auto em = [](const Semestre::Cursor& c, const Nivel nivel, const Em onde) { return c.nivel == nivel && c.onde == onde; };
    const Semestre::Cursor normal{Nivel::Normal, Em::Niveis}, dificil{Nivel::Dificil, Em::Niveis};

    // Para os lados, so os dois niveis: nenhum toque chega ao semestre.
    CHECK(em(Semestre::Mover(normal, 1, 0), Nivel::Dificil, Em::Niveis));
    CHECK(em(Semestre::Mover(dificil, 1, 0), Nivel::Normal, Em::Niveis));
    CHECK(em(Semestre::Mover(normal, -1, 0), Nivel::Dificil, Em::Niveis));

    // Para baixo, um lugar por toque, de qualquer um dos dois niveis; para cima, de volta ao em que estava.
    for (const Semestre::Cursor& c : {normal, dificil}) {
        const Semestre::Cursor semestre = Semestre::Mover(c, 0, 1);
        CHECK(em(semestre, c.nivel, Em::Semestre));
        const Semestre::Cursor horas = Semestre::Mover(semestre, 0, 1);
        CHECK(em(horas, c.nivel, Em::Horas));
        CHECK(em(Semestre::Mover(horas, 0, 1), c.nivel, Em::Horas));
        CHECK(em(Semestre::Mover(horas, 0, -1), c.nivel, Em::Semestre));
        CHECK(em(Semestre::Mover(semestre, 0, -1), c.nivel, Em::Niveis));
        // La embaixo os lados nao fazem nada, e em cima, para cima tambem nao.
        CHECK(em(Semestre::Mover(semestre, 1, 0), c.nivel, Em::Semestre));
        CHECK(em(Semestre::Mover(horas, -1, 0), c.nivel, Em::Horas));
        CHECK(em(Semestre::Mover(c, 0, -1), c.nivel, Em::Niveis));
        // Sem as horas no semestre.json, a faixa do semestre e o ultimo lugar.
        CHECK(em(Semestre::Mover(semestre, 0, 1, false), c.nivel, Em::Semestre));
    }

    // O manche na diagonal: vale a altura, e o nivel nao troca junto.
    CHECK(em(Semestre::Mover(normal, 1, 1), Nivel::Normal, Em::Semestre));
    CHECK(em(Semestre::Mover(Semestre::Cursor{Nivel::Normal, Em::Semestre}, 1, -1), Nivel::Normal, Em::Niveis));
}

TEST_CASE("Semestre: abre para quem passou no TCC, e so para ele") {
    const Materias::Lista c = Curso();
    Progresso p;
    CHECK_FALSE(Semestre::Liberado(c, p));

    // Passar em tudo o mais, a secreta inclusive, nao abre.
    p.RegistrarNota(c.IndiceDe("A"), 100.0f, Dificuldade::Nivel::Dificil);
    p.RegistrarNota(c.IndiceDe("SEC"), 100.0f, Dificuldade::Nivel::Normal);
    CHECK_FALSE(Semestre::Liberado(c, p));

    // Jogar o TCC sem passar tambem nao.
    p.RegistrarNota(c.IndiceDe("TCC"), 59.9f, Dificuldade::Nivel::Normal);
    CHECK_FALSE(Semestre::Liberado(c, p));

    // Passar, em dupla e no Dificil, abre: vale o recorde, em qualquer modo e nivel.
    p.RegistrarNotaDeDupla(c.IndiceDe("TCC"), 60.0f, Dificuldade::Nivel::Dificil, "parceiro");
    CHECK(Semestre::Liberado(c, p));

    // E reprovar depois nao fecha.
    p.RegistrarNota(c.IndiceDe("TCC"), 10.0f, Dificuldade::Nivel::Normal);
    CHECK(Semestre::Liberado(c, p));
}

TEST_CASE("Semestre: aparece uma vez para quem o abriu, e so para ele") {
    const Materias::Lista c = Curso();
    Progresso p;
    // Sem ter aberto, nada a revelar.
    CHECK_FALSE(Semestre::FaltaRevelar(c, p));

    p.RegistrarNota(c.IndiceDe("TCC"), 59.9f, Dificuldade::Nivel::Normal);
    CHECK_FALSE(Semestre::FaltaRevelar(c, p));
    p.RegistrarNota(c.IndiceDe("TCC"), 60.0f, Dificuldade::Nivel::Normal);
    CHECK(Semestre::FaltaRevelar(c, p));

    // Visto, nao se repete, nem passando de novo.
    p.RegistrarAtividade(Semestre::kChaveDaRevelacao);
    CHECK_FALSE(Semestre::FaltaRevelar(c, p));
    p.RegistrarNota(c.IndiceDe("TCC"), 100.0f, Dificuldade::Nivel::Dificil);
    CHECK_FALSE(Semestre::FaltaRevelar(c, p));

    // Ter visto o do amigo nao conta como aberto.
    Progresso amigo;
    amigo.RegistrarAtividade(Semestre::kChaveDaRevelacao);
    CHECK_FALSE(Semestre::Liberado(c, amigo));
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
    CHECK(r.etapas[0].fasesExtras == 0);
    CHECK(r.etapas[0].aperto == 0);
    CHECK(r.etapas[0].apertoDaDupla == 0);
    CHECK(r.etapas[0].musica.arquivo.empty());
    CHECK(r.etapas[2].nivel == Dificuldade::Nivel::Dificil);
    CHECK(r.etapas[2].agravante == 2);
    CHECK(r.etapas[2].fasesExtras == 1);
    CHECK(r.etapas[2].aperto == 3);
    CHECK(r.etapas[2].apertoDaDupla == 1);
    CHECK(r.etapas[2].musica.arquivo == "brava.ogg");
    CHECK(r.etapas[2].musica.porFase);
    CHECK_FALSE(r.etapas[0].musica.porFase);
    // A etapa de cada prova, e nenhuma depois da ultima.
    CHECK(r.EtapaDe(0) == &r.etapas[0]);
    CHECK(r.EtapaDe(2) == &r.etapas[2]);
    CHECK(r.EtapaDe(3) == nullptr);
    CHECK(r.EtapaDe(-1) == nullptr);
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

TEST_CASE("Semestre: a etapa com grupo, nivel, agravante, fases extras, aperto ou musica errados") {
    const auto r = Semestre::LerRegras(R"({
        "grupos": { "g": ["A", "B", "C", "D", "E"] },
        "etapas": [
            { "grupo": "nenhum" },
            { "grupo": "g", "nivel": "medio" },
            { "grupo": "g", "agravante": 4 },
            { "grupo": "g", "agravante": 1.5 },
            "g",
            { "grupo": "g", "fasesExtras": 3 },
            { "grupo": "g", "fasesExtras": "duas" },
            { "grupo": "g", "aperto": 4 },
            { "grupo": "g", "apertoDaDupla": 2 },
            { "grupo": "g", "musica": 3 },
            { "grupo": "g", "musica": "" },
            { "grupo": "g", "musica": "a.ogg", "musicaPorFase": 1 },
            { "grupo": "g", "musicaPorFase": true }
        ]
    })", Curso());
    CHECK(Menciona(r.problemas, "a etapa 1 cita o grupo \"nenhum\""));
    CHECK(Menciona(r.problemas, "a etapa 2: o \"nivel\""));
    CHECK(Menciona(r.problemas, "a etapa 3: o \"agravante\""));
    CHECK(Menciona(r.problemas, "a etapa 4: o \"agravante\""));
    CHECK(Menciona(r.problemas, "a etapa 5 deveria ser um objeto"));
    CHECK(Menciona(r.problemas, "a etapa 6: o \"fasesExtras\" e um inteiro de 0 a 2"));
    CHECK(Menciona(r.problemas, "a etapa 7: o \"fasesExtras\""));
    CHECK(Menciona(r.problemas, "a etapa 8: o \"aperto\" e um inteiro de 0 a 3"));
    CHECK(Menciona(r.problemas, "a etapa 9: o \"apertoDaDupla\" e um inteiro de 0 a 1"));
    CHECK(Menciona(r.problemas, "a etapa 10: a \"musica\" e o nome de um arquivo de Assets/Sounds"));
    CHECK(Menciona(r.problemas, "a etapa 11: a \"musica\""));
    CHECK(Menciona(r.problemas, "a etapa 12: a \"musicaPorFase\" e true ou false"));
    CHECK(Menciona(r.problemas, "a etapa 13: a \"musicaPorFase\" pede uma \"musica\""));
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

TEST_CASE("Semestre: a sequencia de provas e um inteiro de 1 para cima, e sem ela e a primeira") {
    const Materias::Lista c = Curso();
    const auto com = [&c](const std::string& sequencia) {
        return Semestre::LerRegras("{ " + sequencia + R"("grupos": { "g": ["A"] }, "etapas": [ { "grupo": "g" } ] })", c);
    };
    CHECK(com("").sequencia == 1);
    CHECK(com("").problemas.empty());
    CHECK(com("\"sequencia\": 3, ").sequencia == 3);
    CHECK(com("\"sequencia\": 3, ").problemas.empty());
    CHECK(Menciona(com("\"sequencia\": 0, ").problemas, "\"sequencia\""));
    CHECK(Menciona(com("\"sequencia\": \"2\", ").problemas, "\"sequencia\""));
    // A da dupla, sem ela no arquivo, e a mesma; com ela, nao mexe na de quem joga sozinho.
    CHECK(com("\"sequencia\": 3, ").sequenciaDaDupla == 3);
    CHECK(com("\"sequencia\": 3, \"sequenciaDaDupla\": 4, ").sequenciaDaDupla == 4);
    CHECK(com("\"sequencia\": 3, \"sequenciaDaDupla\": 4, ").sequencia == 3);
    CHECK(Menciona(com("\"sequenciaDaDupla\": 0, ").problemas, "\"sequenciaDaDupla\""));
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
        // O nivel, o agravante, as fases extras e o aperto sao os da etapa.
        CHECK(plano[0].nivel == Dificuldade::Nivel::Normal);
        CHECK(plano[0].agravante == 0);
        CHECK(plano[0].fasesExtras == 0);
        CHECK(plano[0].aperto == 0);
        CHECK(plano[0].apertoDaDupla == 0);
        CHECK(plano[2].nivel == Dificuldade::Nivel::Dificil);
        CHECK(plano[2].agravante == 2);
        CHECK(plano[2].fasesExtras == 1);
        CHECK(plano[2].aperto == 3);
        CHECK(plano[2].apertoDaDupla == 1);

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

TEST_CASE("Semestre: trancar encerra o semestre com as notas que ele tinha") {
    Semestre::Andamento a({{1, Dificuldade::Nivel::Normal, 0}, {2, Dificuldade::Nivel::Normal, 0},
                           {3, Dificuldade::Nivel::Dificil, 2}});
    a.Registrar(72.0f);
    a.Trancar();
    CHECK(a.Trancado());
    CHECK(a.Acabou());
    CHECK_FALSE(a.Concluido());
    CHECK(a.Atual() == nullptr);
    CHECK(a.Feitas() == 1);
    CHECK(a.Aprovadas() == 1);
    CHECK(a.CR() == doctest::Approx(72.0f));

    // Depois de trancado, nada muda.
    a.Registrar(100.0f);
    CHECK(a.Feitas() == 1);
}

TEST_CASE("Semestre: o semestre que ja acabou nao se tranca") {
    Semestre::Andamento concluido({{1, Dificuldade::Nivel::Normal, 0}});
    concluido.Registrar(90.0f);
    concluido.Trancar();
    CHECK_FALSE(concluido.Trancado());
    CHECK(concluido.Concluido());

    Semestre::Andamento reprovado({{1, Dificuldade::Nivel::Normal, 0}, {2, Dificuldade::Nivel::Normal, 0}});
    reprovado.Registrar(10.0f);
    reprovado.Trancar();
    CHECK_FALSE(reprovado.Trancado());

    // E o que tranca antes da primeira prova acaba sem nota nenhuma.
    Semestre::Andamento cedo({{1, Dificuldade::Nivel::Normal, 0}});
    cedo.Trancar();
    CHECK(cedo.Trancado());
    CHECK(cedo.Acabou());
    CHECK(cedo.CR() == 0.0f);
}

TEST_CASE("Semestre: cada prova tem a sua semente, presa na do semestre") {
    std::set<std::uint32_t> sementes;
    for (int etapa = 0; etapa < 8; ++etapa) {
        sementes.insert(Semestre::SementeDaProva(1234u, etapa));
        // A mesma semente, a mesma prova.
        CHECK(Semestre::SementeDaProva(1234u, etapa) == Semestre::SementeDaProva(1234u, etapa));
        // Outro semestre, outra prova.
        CHECK(Semestre::SementeDaProva(1234u, etapa) != Semestre::SementeDaProva(1235u, etapa));
    }
    CHECK(sementes.size() == 8);
}

// ---- A tela (QuadroDoSemestre) ----

namespace {
    /// Tres provas do curso de mentira: A, B e D.
    Semestre::Andamento TresProvas(const Materias::Lista& c) {
        return Semestre::Andamento({{c.IndiceDe("A"), Dificuldade::Nivel::Normal, 0},
                                    {c.IndiceDe("B"), Dificuldade::Nivel::Normal, 0},
                                    {c.IndiceDe("D"), Dificuldade::Nivel::Dificil, 2}});
    }
}

TEST_CASE("Semestre: a tela diz a materia da vez") {
    const Materias::Lista c = Curso();
    Semestre::Andamento a = TresProvas(c);
    CHECK(QuadroDoSemestre::Titulo(a) == "SEMESTRE");
    CHECK(QuadroDoSemestre::Subtitulo(a, c).rfind("INF 1", 0) == 0);
    CHECK(QuadroDoSemestre::Subtitulo(a, c).find("matérias seguidas") == std::string::npos);
    CHECK(QuadroDoSemestre::EstadoDa(a, 0) == QuadroDoSemestre::Estado::DaVez);
    CHECK(QuadroDoSemestre::EstadoDa(a, 1) == QuadroDoSemestre::Estado::Futura);
    CHECK(QuadroDoSemestre::FimDoCartao(a, 0) == "PRÓXIMA");
    CHECK(QuadroDoSemestre::FimDoCartao(a, 2).empty());

    a.Registrar(75.5f);
    const std::string s = QuadroDoSemestre::Subtitulo(a, c);
    CHECK(s.rfind("INF 2", 0) == 0);
    CHECK(s.find("CR") == std::string::npos);
    CHECK(QuadroDoSemestre::EstadoDa(a, 0) == QuadroDoSemestre::Estado::Aprovada);
    CHECK(QuadroDoSemestre::FimDoCartao(a, 0) == "75.50");
    CHECK(QuadroDoSemestre::EstadoDa(a, 1) == QuadroDoSemestre::Estado::DaVez);
}

TEST_CASE("Semestre: a grade do canto da luta - a nota das feitas, o numero da materia da vez e das que vem") {
    const Materias::Lista c = Curso();
    Semestre::Andamento a = TresProvas(c);
    std::vector<QuadroDoSemestre::Celula> g = QuadroDoSemestre::Grade(a, c);
    REQUIRE(g.size() == 3u);
    CHECK(g[0].estado == QuadroDoSemestre::Estado::DaVez);
    // So o numero da materia: "INF 420" nao cabe numa das oito celulas.
    CHECK(g[0].texto == "1");
    CHECK_FALSE(g[0].dificil);
    CHECK(g[1].estado == QuadroDoSemestre::Estado::Futura);
    CHECK(g[1].texto == "2");
    // A etapa das dificeis e no Dificil.
    CHECK(g[2].dificil);

    a.Registrar(75.5f);
    g = QuadroDoSemestre::Grade(a, c);
    CHECK(g[0].estado == QuadroDoSemestre::Estado::Aprovada);
    CHECK(g[0].texto == "75.50");
    CHECK(g[1].estado == QuadroDoSemestre::Estado::DaVez);
    CHECK(g[1].texto == "2");

    // Embaixo, o caderno: o nome curto de cada um, na ordem em que foi aprendido, e qual e - a
    // recarga dele vem da luta.
    CHECK(QuadroDoSemestre::Anotacoes(Aprendizados::Caderno{}).empty());
    Aprendizados::Caderno caderno;
    caderno.Aprender(Aprendizados::Id::Snapshot);
    caderno.Aprender(Aprendizados::Id::ArvoreDeBusca);
    caderno.Aprender(Aprendizados::Id::ArvoreDeBusca);
    const std::vector<QuadroDoSemestre::Anotacao> anotacoes = QuadroDoSemestre::Anotacoes(caderno);
    REQUIRE(anotacoes.size() == 2u);
    CHECK(anotacoes[0].nome == "snapshot");
    CHECK(anotacoes[0].id == Aprendizados::Id::Snapshot);
    CHECK(anotacoes[1].nome == "árvore");
    CHECK(anotacoes[1].id == Aprendizados::Id::ArvoreDeBusca);
}

TEST_CASE("Semestre: a tela do fim diz como ele acabou") {
    const Materias::Lista c = Curso();

    Semestre::Andamento concluido = TresProvas(c);
    for (const float n : {80.0f, 70.0f, 90.0f}) concluido.Registrar(n);
    CHECK(QuadroDoSemestre::Titulo(concluido) == "SEMESTRE CONCLUÍDO");
    CHECK(QuadroDoSemestre::Subtitulo(concluido, c) == "3 de 3, com CR 80.00.");

    Semestre::Andamento reprovado = TresProvas(c);
    reprovado.Registrar(80.0f);
    reprovado.Registrar(40.0f);
    CHECK(QuadroDoSemestre::Titulo(reprovado) == "FIM DO SEMESTRE");
    CHECK(QuadroDoSemestre::Subtitulo(reprovado, c) ==
          "INF 2 ficou abaixo de 60, na prova 2: 1 aprovação, CR 60.00.");
    CHECK(QuadroDoSemestre::EstadoDa(reprovado, 1) == QuadroDoSemestre::Estado::Reprovada);
    CHECK(QuadroDoSemestre::EstadoDa(reprovado, 2) == QuadroDoSemestre::Estado::Fora);
    CHECK(QuadroDoSemestre::FimDoCartao(reprovado, 2) == "-");

    Semestre::Andamento trancado = TresProvas(c);
    trancado.Registrar(66.0f);
    trancado.Registrar(70.0f);
    trancado.Trancar();
    CHECK(QuadroDoSemestre::Titulo(trancado) == "SEMESTRE TRANCADO");
    CHECK(QuadroDoSemestre::Subtitulo(trancado, c) == "Trancado depois de 2 provas: 2 aprovações, CR 68.00.");

    Semestre::Andamento cedo = TresProvas(c);
    cedo.Trancar();
    CHECK(QuadroDoSemestre::Subtitulo(cedo, c) == "Trancado antes da primeira prova.");
    CHECK(QuadroDoSemestre::EstadoDa(cedo, 0) == QuadroDoSemestre::Estado::Fora);
}

TEST_CASE("Semestre: so no gabinete o tempo da escolha acaba, e a contagem o acompanha") {
    using namespace QuadroDoSemestre;
    CHECK_FALSE(EscolheSozinha(true, 0.0f));
    CHECK_FALSE(EscolheSozinha(true, kTempoDaEscolha - 0.1f));
    CHECK(EscolheSozinha(true, kTempoDaEscolha));
    CHECK_FALSE(EscolheSozinha(false, 10.0f * kTempoDaEscolha));   // no computador, nunca

    CHECK(TempoDaEscolha(0.0f) == "Tempo: 1:30");
    CHECK(TempoDaEscolha(kTempoDaEscolha - 60.0f) == "Tempo: 1:00");
    CHECK(TempoDaEscolha(kTempoDaEscolha - 8.5f) == "Tempo: 0:09");
    // O zero so com o tempo acabado, e nunca abaixo dele.
    CHECK(TempoDaEscolha(kTempoDaEscolha - 0.1f) == "Tempo: 0:01");
    CHECK(TempoDaEscolha(kTempoDaEscolha) == "Tempo: 0:00");
    CHECK(TempoDaEscolha(kTempoDaEscolha + 5.0f) == "Tempo: 0:00");

    CHECK_FALSE(TempoAcabando(0.0f));
    CHECK(TempoAcabando(kTempoDaEscolha - 1.0f));
}

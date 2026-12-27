//
// A prova final do Modo Semestre (requisitos-semestre.md, D21): quem a abre, o que ela muda no semestre que ja
// acabou, o que ela rende e o que as telas dizem dela.
//

#include "doctest.h"

#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../Source/Aluno/HorasDoSemestre.h"
#include "../Source/Curso/Semestre.h"
#include "../Source/Curso/SemestreGuardado.h"
#include "../Source/Interface/QuadroDoSemestre.h"

using HorasDoSemestre::Efeitos;

namespace {

    Materias::Lista Curso() {
        return Materias::LerMaterias(R"({ "materias": [
            { "codigo": "A", "nome": "INF 1", "professor": "Ana", "chefe": "ana", "coluna": 0,
              "desbloqueio": { "tipo": "sempre" } },
            { "codigo": "B", "nome": "INF 2", "professor": "Bia", "chefe": "bia", "coluna": 1,
              "desbloqueio": { "tipo": "sempre" } },
            { "codigo": "SEC", "nome": "INF 7", "professor": "Fer", "chefe": "fer", "coluna": 4,
              "optativa": true, "secreta": true, "desbloqueio": { "tipo": "sempre" } },
            { "codigo": "TCC", "nome": "TCC", "professor": "Tom", "chefe": "tom", "coluna": 3,
              "orientacao": true, "desbloqueio": { "tipo": "sempre" } }
        ] })");
    }

    constexpr const char* kFinal = R"({ "materia": "SEC", "nivel": "dificil", "aperto": 3, "apertoDaDupla": 1,
        "musica": "fim.ogg", "musicaPorFase": true, "horas": { "aprovada": 50 } })";
    constexpr const char* kHoras = R"({ "porProva": [2, 3], "reprovada": 1 })";
    constexpr const char* kMelhorias = R"({
        "monitoria":    [ { "preco": 5, "trocas": 1 }, { "preco": 10, "trocas": 2 }, { "preco": 20, "trocas": 3 } ],
        "substitutiva": [ { "preco": 10, "ateAProva": 1 }, { "preco": 20, "ateAProva": 1 }, { "preco": 40, "ateAProva": 2 } ],
        "bolsa":        [ { "preco": 6, "porCento": 4 }, { "preco": 12, "porCento": 8 }, { "preco": 24, "porCento": 12 } ],
        "atestado":     [ { "preco": 6, "acertos": 1 }, { "preco": 12, "acertos": 2 }, { "preco": 24, "acertos": 3 } ],
        "veterano":     [ { "preco": 8, "poderes": 1, "cartas": 2 }, { "preco": 16, "poderes": 1, "cartas": 3 },
                          { "preco": 32, "poderes": 2, "cartas": 3 } ]
    })";
    constexpr const char* kTodas = "monitoria:3,substitutiva:3,bolsa:3,atestado:3,veterano:3";

    /// As regras de um semestre de duas provas; o bloco vazio fica de fora do arquivo.
    Semestre::Regras Regras(const std::string& aFinal = kFinal, const bool comHoras = true) {
        return Semestre::LerRegras(R"({ "grupos": { "todas": ["A", "B"] }, "etapas": [ { "grupo": "todas" }, { "grupo": "todas" } ])" +
                                       (aFinal.empty() ? "" : ", \"final\": " + aFinal) +
                                       (comHoras ? std::string(", \"horas\": ") + kHoras + ", \"melhorias\": " + kMelhorias : "") + " }",
                                   Curso());
    }

    Efeitos Com(const std::string& melhorias) {
        return HorasDoSemestre::EfeitosDe(Regras().horas, HorasDoSemestre::LerChaves(melhorias));
    }

    /// O semestre de duas provas, com as 'melhorias', aprovado nas duas (80 e 90).
    Semestre::Andamento Concluido(const std::string& melhorias = "") {
        Semestre::Andamento a({{0, Dificuldade::Nivel::Normal}, {1, Dificuldade::Nivel::Dificil}},
                              std::vector<Aprendizados::Caderno>(1), {Com(melhorias)});
        CHECK(a.Registrar(80.0f));
        a.PularEscolha();
        CHECK(a.Registrar(90.0f));
        return a;
    }

    std::string Trocando(std::string texto, const std::string& de, const std::string& para) {
        const std::size_t onde = texto.find(de);
        REQUIRE(onde != std::string::npos);
        return texto.replace(onde, de.size(), para);
    }

    bool Menciona(const std::vector<std::string>& problemas, const std::string& trecho) {
        return std::any_of(problemas.begin(), problemas.end(),
                           [&](const std::string& p) { return p.find(trecho) != std::string::npos; });
    }
}

// ---- O arquivo ----

TEST_CASE("Prova final: a materia, a etapa e as horas dela saem do semestre.json, e ela vem depois da ultima") {
    const Semestre::Regras r = Regras();
    REQUIRE(r.problemas.empty());
    REQUIRE(r.aFinal.Existe());
    CHECK(r.aFinal.materia == Curso().IndiceDe("SEC"));
    // Fora das etapas: o plano do semestre nao a tem.
    CHECK(r.etapas.size() == 2);
    CHECK(Semestre::Plano(r, 1).size() == 2);
    CHECK(r.EtapaDe(1) == &r.etapas[1]);
    REQUIRE(r.EtapaDe(2) == &r.aFinal.etapa);
    CHECK(r.EtapaDe(3) == nullptr);
    CHECK(r.aFinal.etapa.musica.arquivo == "fim.ogg");
    CHECK(r.aFinal.etapa.musica.porFase);

    const Semestre::Prova p = Semestre::DaFinal(r);
    CHECK(p.materia == r.aFinal.materia);
    CHECK(p.nivel == Dificuldade::Nivel::Dificil);
    CHECK(p.aperto == 3);
    CHECK(p.apertoDaDupla == 1);
    CHECK(p.aFinal);

    // Um semestre sem ela.
    const Semestre::Regras sem = Regras("");
    CHECK(sem.problemas.empty());
    CHECK_FALSE(sem.aFinal.Existe());
    CHECK(sem.EtapaDe(2) == nullptr);
}

TEST_CASE("Prova final: a materia que nao se joga sozinha, a etapa errada e as horas que faltam sao problema") {
    CHECK(Menciona(Regras(Trocando(kFinal, "SEC", "TCC")).problemas, "a \"final\" cita \"TCC\""));
    CHECK(Menciona(Regras(Trocando(kFinal, "SEC", "ZZ")).problemas, "nao existe em materias.json"));
    CHECK(Menciona(Regras(Trocando(kFinal, "dificil", "impossivel")).problemas, "a \"final\": o \"nivel\""));
    CHECK(Menciona(Regras(Trocando(kFinal, "\"aprovada\": 50", "")).problemas, "\"horas\""));
    CHECK(Menciona(Regras(Trocando(kFinal, "\"aprovada\": 50", "\"aprovada\": 0")).problemas, "\"horas\""));
    CHECK(Menciona(Regras("[]").problemas, "deveria ser um objeto"));
    // Sem as melhorias no arquivo, ninguem a abriria.
    CHECK(Menciona(Regras(kFinal, false).problemas, "\"melhorias\""));
}

// ---- Quem a faz ----

TEST_CASE("Prova final: abre para quem passou na materia dela e jogou o semestre com todas as melhorias no ultimo nivel") {
    const Semestre::Regras r = Regras();
    Progresso passou, reprovou;
    passou.RegistrarNota(r.aFinal.materia, 60.0f, Dificuldade::Nivel::Normal);
    reprovou.RegistrarNota(r.aFinal.materia, 59.9f, Dificuldade::Nivel::Dificil);

    CHECK(Semestre::AbreAFinal(r, passou, Com(kTodas)));
    CHECK_FALSE(Semestre::AbreAFinal(r, reprovou, Com(kTodas)));
    CHECK_FALSE(Semestre::AbreAFinal(r, Progresso{}, Com(kTodas)));
    // Um nivel a menos em qualquer uma delas ja nao abre.
    for (const char* uma : {"monitoria", "substitutiva", "bolsa", "atestado", "veterano"}) {
        CAPTURE(uma);
        CHECK_FALSE(Semestre::AbreAFinal(r, passou, Com(Trocando(kTodas, std::string(uma) + ":3", std::string(uma) + ":2"))));
    }
    CHECK_FALSE(Semestre::AbreAFinal(r, passou, Com("")));
    // Nem num semestre que nao a tem.
    CHECK_FALSE(Semestre::AbreAFinal(Regras(""), passou, Com(kTodas)));
}

// ---- O semestre com ela ----

TEST_CASE("Prova final: com ela o semestre concluido volta a andar, com a escolha da ultima prova, e continua concluido") {
    Semestre::Andamento a = Concluido();
    REQUIRE(a.Concluido());
    CHECK_FALSE(a.NaFinal());
    // A escolha da ultima so existe com uma prova depois dela.
    CHECK_FALSE(a.EscolhaPendente());

    REQUIRE(a.AbrirAFinal(Semestre::DaFinal(Regras())));
    CHECK(a.NaFinal());
    CHECK(a.Regulares() == 2);
    CHECK_FALSE(a.Acabou());
    CHECK(a.Concluido());
    CHECK(a.CR() == doctest::Approx(85.0f));
    CHECK(a.EscolhaPendente());
    REQUIRE(a.Atual() != nullptr);
    CHECK(a.Atual()->aFinal);
    // Uma vez so.
    CHECK_FALSE(a.AbrirAFinal(Semestre::DaFinal(Regras())));

    // Aprovada, ela nao entra no CR.
    CHECK(a.Registrar(100.0f));
    CHECK(a.Acabou());
    CHECK(a.Concluido());
    CHECK(a.PassouNaFinal());
    CHECK_FALSE(a.NaFinal());
    CHECK(a.CR() == doctest::Approx(85.0f));
}

TEST_CASE("Prova final: reprovar ou desistir nela acaba o semestre em derrota, e recusar nao muda nada") {
    const Semestre::Prova aFinal = Semestre::DaFinal(Regras());

    Semestre::Andamento reprovou = Concluido();
    REQUIRE(reprovou.AbrirAFinal(aFinal));
    CHECK_FALSE(reprovou.PerdeuNaFinal());
    CHECK(reprovou.Registrar(12.0f));
    CHECK(reprovou.Acabou());
    CHECK(reprovou.PerdeuNaFinal());
    CHECK_FALSE(reprovou.Concluido());
    CHECK_FALSE(reprovou.PassouNaFinal());
    // As oito de antes ficam com o que foram: o CR e as aprovacoes sao delas.
    CHECK(reprovou.CR() == doctest::Approx(85.0f));
    CHECK(reprovou.Aprovadas() == 2);

    Semestre::Andamento trancou = Concluido();
    REQUIRE(trancou.AbrirAFinal(aFinal));
    trancou.Trancar();
    CHECK(trancou.Acabou());
    CHECK(trancou.PerdeuNaFinal());
    CHECK_FALSE(trancou.Concluido());

    Semestre::Andamento recusou = Concluido();
    REQUIRE(recusou.AbrirAFinal(aFinal));
    recusou.RecusarAFinal();
    CHECK(recusou.Acabou());
    CHECK(recusou.Concluido());
    CHECK_FALSE(recusou.PerdeuNaFinal());
    CHECK_FALSE(recusou.TemAFinal());
    CHECK(recusou.Provas().size() == 2);
    // So a que ainda nao foi feita se recusa.
    reprovou.RecusarAFinal();
    CHECK(reprovou.TemAFinal());

    // Quem passou nas oito e reprovou antes dela nao perdeu nela: ela nem abriu.
    Semestre::Andamento antes({{0, Dificuldade::Nivel::Normal}, {1, Dificuldade::Nivel::Normal}});
    antes.Registrar(10.0f);
    CHECK_FALSE(antes.PerdeuNaFinal());
}

TEST_CASE("Prova final: antes dela, um aprendizado qualquer, sem carta sorteada nem troca") {
    Semestre::Andamento a({{0, Dificuldade::Nivel::Normal}, {1, Dificuldade::Nivel::Normal}},
                          std::vector<Aprendizados::Caderno>(2), {Com("monitoria:3"), Com("")});
    a.Registrar(80.0f);
    // A de entre duas provas e a de sempre, com as trocas dela.
    REQUIRE(a.EscolhaPendente(0));
    CHECK_FALSE(a.EscolhaLivre(0));
    CHECK(a.Trocas(0) > 0);
    const int trocas = a.Trocas(0);
    a.PularEscolha(0);
    a.PularEscolha(1);
    a.Registrar(90.0f);
    REQUIRE(a.AbrirAFinal(Semestre::DaFinal(Regras())));
    for (const std::size_t quem : {std::size_t{0}, std::size_t{1}}) {
        CAPTURE(quem);
        CHECK(a.EscolhaLivre(quem));
        CHECK(a.Trocas(quem) == 0);
    }
    // Cada um tem a sua, uma vez so.
    a.Escolher(Aprendizados::Id::Rollback, 0);
    CHECK(a.Caderno(0).Tem(Aprendizados::Id::Rollback));
    CHECK_FALSE(a.EscolhaLivre(0));
    CHECK(a.EscolhaLivre(1));
    a.PularEscolha(1);
    CHECK_FALSE(a.EscolhaPendente());
    CHECK(trocas > 0);
}

TEST_CASE("Prova final: so se abre com o semestre concluido") {
    const Semestre::Prova aFinal = Semestre::DaFinal(Regras());
    Semestre::Andamento a({{0, Dificuldade::Nivel::Normal}, {1, Dificuldade::Nivel::Normal}});
    CHECK_FALSE(a.AbrirAFinal(aFinal));
    a.Registrar(80.0f);
    CHECK_FALSE(a.AbrirAFinal(aFinal));
    a.Registrar(20.0f);
    CHECK_FALSE(a.AbrirAFinal(aFinal));
    CHECK(a.Provas().size() == 2);
    // E o arquivo sem ela nao a abre.
    Semestre::Andamento b = Concluido();
    CHECK_FALSE(b.AbrirAFinal(Semestre::DaFinal(Regras(""))));
}

TEST_CASE("Prova final: a Prova Substitutiva que alcanca a ultima prova alcanca a final tambem") {
    Semestre::Andamento a = Concluido(kTodas);
    REQUIRE(a.AbrirAFinal(Semestre::DaFinal(Regras())));
    CHECK(a.TemSubstitutiva());
    CHECK_FALSE(a.Registrar(20.0f));
    CHECK(a.NaSubstitutiva());
    CHECK(a.NaFinal());
    // Uma escolha so: a substitutiva nao da outra.
    CHECK(a.EscolhaPendente());
    a.PularEscolha();
    CHECK_FALSE(a.EscolhaPendente());
    Semestre::Andamento desistiu = a;
    CHECK(a.Registrar(20.0f));
    CHECK(a.Acabou());
    CHECK(a.PerdeuNaFinal());

    // Quem ja reprovou nela uma vez nao a recusa mais: larga-la e perder.
    desistiu.RecusarAFinal();
    CHECK(desistiu.Acabou());
    CHECK(desistiu.PerdeuNaFinal());
    CHECK_FALSE(desistiu.Concluido());

    // A que so alcanca a primeira, nao.
    Semestre::Andamento b = Concluido("substitutiva:1");
    REQUIRE(b.AbrirAFinal(Semestre::DaFinal(Regras())));
    CHECK_FALSE(b.TemSubstitutiva());
}

TEST_CASE("Prova final: ela rende as horas dela so para quem passa, e perder leva metade das outras") {
    const HorasDoSemestre::Tabela t = Regras().horas;
    CHECK(HorasDoSemestre::DaProva(t, 2, 60.0f) == 50);
    CHECK(HorasDoSemestre::DaProva(t, 2, 100.0f) == 50);
    CHECK(HorasDoSemestre::DaProva(t, 2, 59.9f) == 0);
    CHECK(HorasDoSemestre::DaProva(t, 2, 0.0f) == 0);
    // As outras seguem com as delas.
    CHECK(HorasDoSemestre::DaProva(t, 1, 100.0f) < 50);

    // Duas e tres, cinco: a hora que nao se divide fica com quem joga.
    REQUIRE(HorasDoSemestre::DoSemestre(t, {60.0f, 60.0f}) == 5);
    CHECK(HorasDoSemestre::Perdidas(t, {60.0f, 60.0f}) == 2);
    CHECK(HorasDoSemestre::Perdidas(t, {}) == 0);
}

// ---- Guardado e na tela ----

TEST_CASE("Prova final: o semestre guardado volta com ela por fazer, e so a ultima pode ser a final") {
    Semestre::Andamento a = Concluido(kTodas);
    REQUIRE(a.AbrirAFinal(Semestre::DaFinal(Regras())));
    const Materias::Lista curso = Curso();
    const std::string texto = SemestreGuardado::Serializar({7u, 1, {"300"}, a.Tirar()}, curso);
    const auto lido = SemestreGuardado::Desserializar(texto, curso);
    REQUIRE(lido);
    const Semestre::Andamento volta = Semestre::Andamento::De(lido->retrato);
    CHECK(volta.NaFinal());
    CHECK(volta.Concluido());
    CHECK(volta.Regulares() == 2);
    CHECK(volta.Atual()->aperto == 3);

    // Na luta dela o semestre fica no disco, marcado: fechar o jogo ali e perde-la.
    CHECK_FALSE(lido->naLuta);
    SemestreGuardado::Dados naLuta{7u, 1, {"300"}, a.Tirar()};
    naLuta.naLuta = true;
    CHECK(SemestreGuardado::Desserializar(SemestreGuardado::Serializar(naLuta, curso), curso)->naLuta);
    CHECK(SemestreGuardado::NaOrdemDe(naLuta, {"300"})->naLuta);
    CHECK(QuadroDoSemestre::DaFaixa(3, 3, true, true) == "VER O FIM DO SEMESTRE");
    // A marca so vale com a final por fazer: nenhuma outra prova fica no disco enquanto se joga.
    Semestre::Andamento naPrimeira({{0, Dificuldade::Nivel::Normal}, {1, Dificuldade::Nivel::Normal}});
    SemestreGuardado::Dados outra{7u, 1, {"300"}, naPrimeira.Tirar()};
    outra.naLuta = true;
    CHECK_FALSE(SemestreGuardado::Desserializar(SemestreGuardado::Serializar(outra, curso), curso)->naLuta);

    // Quem mexeu no arquivo e marcou outra: ele nao vale.
    CHECK_FALSE(SemestreGuardado::Desserializar(Trocando(texto, "\"materia\": \"A\"", "\"final\": true, \"materia\": \"A\""), curso));
    // E um semestre sem ela nao diz nada dela.
    CHECK(SemestreGuardado::Serializar({7u, 1, {"300"}, Concluido().Tirar()}, curso).find("final") == std::string::npos);
}

TEST_CASE("Prova final: as telas a chamam pelo nome, dizem o que ela vale e o que ela custa") {
    const Materias::Lista curso = Curso();
    Semestre::Andamento a = Concluido("substitutiva:3");
    CHECK(QuadroDoSemestre::Titulo(a) == "SEMESTRE CONCLUÍDO");
    REQUIRE(a.AbrirAFinal(Semestre::DaFinal(Regras())));
    CHECK(QuadroDoSemestre::Titulo(a) == "SEMESTRE CONCLUÍDO");
    CHECK(QuadroDoSemestre::Subtitulo(a, curso) == "2 de 2, com CR 85.00.");
    CHECK(QuadroDoSemestre::EstadoDa(a, 2) == QuadroDoSemestre::Estado::DaVez);
    CHECK(QuadroDoSemestre::DaFaixa(3, 3, true) == "CONTINUAR O SEMESTRE: PROVA FINAL");
    CHECK(QuadroDoSemestre::Convite(a, 50) ==
          std::pair<std::string, std::string>("A Prova Gamer abriu, é opcional e a mais difícil do jogo.",
                                              "Passar nela rende 50h, mas reprovar encerra o semestre em derrota e tira metade das "
                                              "horas ganhas nele."));

    // A substitutiva dela so diz o que ainda custa: as horas o quadro ja mostra.
    Semestre::Andamento reprovou = a;
    REQUIRE_FALSE(reprovou.Registrar(30.0f));
    CHECK(QuadroDoSemestre::Convite(reprovou, 50).first.find("Substitutiva") != std::string::npos);
    CHECK(QuadroDoSemestre::Convite(reprovou, 50).second.find("metade das horas") != std::string::npos);
    Semestre::Andamento desistiu = reprovou;
    reprovou.Registrar(30.0f);
    CHECK(QuadroDoSemestre::Titulo(reprovou) == "GAME OVER");
    CHECK(QuadroDoSemestre::Subtitulo(reprovou, curso) ==
          "30.00 na prova final: o semestre acabou em derrota, com 2 aprovações e CR 85.00.");
    desistiu.RecusarAFinal();
    CHECK(QuadroDoSemestre::Titulo(desistiu) == "GAME OVER");
    CHECK(QuadroDoSemestre::Subtitulo(desistiu, curso) ==
          "Desistência na prova final: o semestre acabou em derrota, com 2 aprovações e CR 85.00.");
    a.Registrar(70.0f);
    CHECK(QuadroDoSemestre::Titulo(a) == "SEMESTRE 100% CONCLUÍDO");
}

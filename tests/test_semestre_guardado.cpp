//
// O semestre guardado entre as provas (SemestreGuardado.h): o que volta do arquivo e o mesmo semestre.
//

#include "doctest.h"

#include <optional>
#include <string>
#include <vector>

#include "../Source/Curso/Aprendizados/Cartas.h"
#include "../Source/Curso/SemestreGuardado.h"
#include "../Source/Interface/QuadroDoSemestre.h"

namespace {

    using Aprendizados::Id;

    Materias::Lista Curso(const bool aoContrario = false) {
        const std::string a = R"({ "codigo": "A", "nome": "INF 1", "professor": "Ana", "chefe": "ana", "coluna": 0,
            "desbloqueio": { "tipo": "sempre" } })";
        const std::string b = R"({ "codigo": "B", "nome": "INF 2", "professor": "Bia", "chefe": "bia", "coluna": 0,
            "desbloqueio": { "tipo": "sempre" } })";
        const std::string c = R"({ "codigo": "C", "nome": "INF 3", "professor": "Cid", "chefe": "cid", "coluna": 0,
            "desbloqueio": { "tipo": "sempre" } })";
        return Materias::LerMaterias("{ \"materias\": [" + (aoContrario ? c + "," + b + "," + a : a + "," + b + "," + c) + "] }");
    }

    std::vector<Semestre::Prova> Provas() {
        std::vector<Semestre::Prova> provas(3);
        for (int k = 0; k < 3; ++k) provas[static_cast<std::size_t>(k)].materia = k;
        provas[1].nivel = Dificuldade::Nivel::Dificil;
        provas[1].agravante = 2;
        provas[1].fasesExtras = 1;
        provas[1].aperto = 3;
        provas[1].apertoDaDupla = 1;
        return provas;
    }

    /// Uma dupla depois da primeira prova, em que cada um tem uma coisa diferente em cada campo.
    SemestreGuardado::Dados DaDupla() {
        std::vector<HorasDoSemestre::Efeitos> melhorias(2);
        melhorias[1].trocas = 2;
        melhorias[1].substitutivaAte = 4;
        melhorias[1].bolsa = 10;
        melhorias[1].perdoados = 1;
        Semestre::Andamento a(Provas(), std::vector<Aprendizados::Caderno>(2), melhorias);
        CHECK_FALSE(a.Registrar(12.0f));   // a substitutiva
        CHECK(a.Registrar(73.123456f));
        a.GuardarEstrelas(3, 1);
        a.Trocar(1);
        a.Trocar(1);
        a.Escolher(Id::Overclock, 0);
        a.Escolher(Id::ArvoreDeBusca, 1);
        return {4294967295u, 7, {"300", "20"}, a.Tirar()};
    }

    std::optional<SemestreGuardado::Dados> IdaEVolta(const SemestreGuardado::Dados& d) {
        const Materias::Lista curso = Curso();
        return SemestreGuardado::Desserializar(SemestreGuardado::Serializar(d, curso), curso);
    }

    std::string Trocando(std::string texto, const std::string& de, const std::string& por) {
        const std::size_t onde = texto.find(de);
        REQUIRE(onde != std::string::npos);
        return texto.replace(onde, de.size(), por);
    }
}

TEST_CASE("Semestre guardado: o que volta do arquivo e o mesmo semestre") {
    const SemestreGuardado::Dados antes = DaDupla();
    const auto lido = IdaEVolta(antes);
    REQUIRE(lido);
    CHECK(lido->semente == 4294967295u);
    CHECK(lido->sequencia == 7);
    CHECK(lido->matriculas == antes.matriculas);
    // O guardado de antes dos dados gerais nao tem o codigo deles.
    CHECK(lido->registro.empty());
    SemestreGuardado::Dados comCodigo = antes;
    comCodigo.registro = "00ff";
    CHECK(IdaEVolta(comCodigo)->registro == "00ff");

    const Semestre::Andamento a = Semestre::Andamento::De(lido->retrato);
    REQUIRE(a.Alunos() == 2);
    REQUIRE(a.Provas().size() == 3);
    CHECK(a.Provas()[1].materia == 1);
    CHECK(a.Provas()[1].nivel == Dificuldade::Nivel::Dificil);
    CHECK(a.Provas()[1].agravante == 2);
    CHECK(a.Provas()[1].fasesExtras == 1);
    CHECK(a.Provas()[1].aperto == 3);
    CHECK(a.Provas()[1].apertoDaDupla == 1);
    CHECK(a.Notas() == std::vector<float>{73.123456f});
    CHECK(a.Feitas() == 1);
    CHECK_FALSE(a.Acabou());
    CHECK_FALSE(a.EscolhaPendente());
    CHECK(a.SubstituiuAPrimeira());
    CHECK_FALSE(a.TemSubstitutiva());   // ja foi gasta: sair e voltar nao a devolve
    CHECK(a.Caderno(0).Itens() == std::vector<Id>{Id::Overclock});
    CHECK(a.Caderno(1).Itens() == std::vector<Id>{Id::ArvoreDeBusca});
    CHECK(a.TrocasDaMonitoria(1) == 1);
    CHECK(a.Melhorias(1).bolsa == 10);
    CHECK(a.Melhorias(1).perdoados == 1);
    CHECK(a.Melhorias(0).bolsa == 0);
    const Semestre::Retrato r = a.Tirar();
    CHECK(r.alunos[0].sobrouTroca);
    CHECK_FALSE(r.alunos[1].sobrouTroca);
    CHECK(r.alunos[1].estrelas == 3);
    CHECK(r.alunos[1].escolhas == 1);
}

TEST_CASE("Semestre guardado: a materia vai pelo codigo, e nao pela ordem do curso") {
    const auto lido = SemestreGuardado::Desserializar(SemestreGuardado::Serializar(DaDupla(), Curso()), Curso(true));
    REQUIRE(lido);
    CHECK(lido->retrato.provas[0].materia == 2);
    CHECK(lido->retrato.provas[2].materia == 0);
}

TEST_CASE("Semestre guardado: o de antes, que guardava a musica de cada prova, continua valendo") {
    const Materias::Lista curso = Curso();
    const std::string texto = Trocando(SemestreGuardado::Serializar(DaDupla(), curso), "\"aperto\": 3",
                                       "\"aperto\": 3, \"musica\": \"velha.ogg\"");
    const auto lido = SemestreGuardado::Desserializar(texto, curso);
    REQUIRE(lido);
    CHECK(lido->retrato.provas[1].aperto == 3);
    // Quem diz a musica e a etapa de hoje, e o arquivo novo nao a guarda.
    CHECK(SemestreGuardado::Serializar(*lido, curso).find("musica") == std::string::npos);
}

TEST_CASE("Semestre guardado: um arquivo por pessoa e por dupla, em qualquer ordem, e nenhum de visitante") {
    CHECK(SemestreGuardado::NomeDoArquivo({"123"}) == "semestre-123.json");
    CHECK(SemestreGuardado::NomeDoArquivo({"300", "20"}) == SemestreGuardado::NomeDoArquivo({"20", "300"}));
    CHECK(SemestreGuardado::NomeDoArquivo({"300", "20"}) != SemestreGuardado::NomeDoArquivo({"300"}));
    CHECK(SemestreGuardado::NomeDoArquivo({}).empty());
    CHECK(SemestreGuardado::NomeDoArquivo({"visitante"}).empty());
    CHECK(SemestreGuardado::NomeDoArquivo({"300", "../20"}).empty());
}

TEST_CASE("Semestre guardado: com os lados trocados, cada um fica com o que e dele") {
    const SemestreGuardado::Dados d = DaDupla();
    const auto trocado = SemestreGuardado::NaOrdemDe(d, {"20", "300"});
    REQUIRE(trocado);
    CHECK(trocado->matriculas == std::vector<std::string>{"20", "300"});
    CHECK(trocado->retrato.alunos[0].caderno.Tem(Id::ArvoreDeBusca));
    CHECK(trocado->retrato.alunos[0].estrelas == 3);
    CHECK(trocado->retrato.alunos[1].caderno.Tem(Id::Overclock));
    CHECK_FALSE(SemestreGuardado::NaOrdemDe(d, {"20", "301"}));
    CHECK_FALSE(SemestreGuardado::NaOrdemDe(d, {"20"}));
}

TEST_CASE("Semestre guardado: o arquivo estragado nao vira semestre") {
    const Materias::Lista curso = Curso();
    const std::string bom = SemestreGuardado::Serializar(DaDupla(), curso);
    REQUIRE(SemestreGuardado::Desserializar(bom, curso));
    CHECK_FALSE(SemestreGuardado::Desserializar("", curso));
    CHECK_FALSE(SemestreGuardado::Desserializar("[]", curso));
    CHECK_FALSE(SemestreGuardado::Desserializar(bom.substr(0, bom.size() / 2), curso));
    CHECK_FALSE(SemestreGuardado::Desserializar(Trocando(bom, "\"versao\": 1", "\"versao\": 2"), curso));
    CHECK_FALSE(SemestreGuardado::Desserializar(Trocando(bom, "\"materia\": \"B\"", "\"materia\": \"Z\""), curso));
    CHECK_FALSE(SemestreGuardado::Desserializar(Trocando(bom, "\"notas\": [", "\"notas\": [ 40,"), curso));
    CHECK_FALSE(SemestreGuardado::Desserializar(Trocando(bom, "\"notas\": [", "\"notas\": [ 70, 80,"), curso));
}

TEST_CASE("Semestre guardado: a faixa do modo diz de onde se continua") {
    CHECK(QuadroDoSemestre::DaFaixa(0, 0) == "MODO SEMESTRE");
    CHECK(QuadroDoSemestre::DaFaixa(4, 8) == "CONTINUAR O SEMESTRE: PROVA 4 DE 8");
}

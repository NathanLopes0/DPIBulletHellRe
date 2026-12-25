//
// O que a tela dos poderes do semestre diz (QuadroDosPoderes).
//

#include "doctest.h"

#include <cstddef>
#include <string>
#include <vector>

#include "../Source/Curso/Aprendizados/Combos.h"
#include "../Source/Interface/QuadroDosPoderes.h"

namespace {

    using Aprendizados::Conexao;
    using Aprendizados::Id;
    using QuadroDosPoderes::Grupo;
    using QuadroDosPoderes::Item;

    Aprendizados::Caderno Com(const std::vector<Id>& cartas) {
        Aprendizados::Caderno caderno;
        for (const Id id : cartas) Aprendizados::Combos::Aprender(caderno, id);
        return caderno;
    }

    Semestre::Andamento Andamento(const std::vector<std::vector<Id>>& alunos) {
        std::vector<Aprendizados::Caderno> cadernos;
        for (const std::vector<Id>& cartas : alunos) cadernos.push_back(Com(cartas));
        return Semestre::Andamento(std::vector<Semestre::Prova>(3), cadernos);
    }
}

TEST_CASE("Quadro dos poderes: a lista tem os poderes, os combos fechados e pela metade, e as conexoes") {
    // Tres de tiro (o combo entra no caderno no meio deles), e o par do desvio 301.
    const auto a = Andamento({{Id::Select, Id::Fork, Id::Rpc, Id::Redirecionado, Id::Guardrails}});
    const std::vector<Item> itens = QuadroDosPoderes::Itens(a, 0);
    REQUIRE(itens.size() == 10);
    // O combo que esta no caderno nao se repete entre os poderes.
    for (std::size_t k = 0; k < 5; ++k) CHECK(itens[k].grupo == Grupo::Poder);
    CHECK(itens[0].nome == "SELECT");
    CHECK(itens[4].id == Id::Guardrails);

    CHECK(itens[5].id == Id::Compilacao);
    CHECK(itens[5].ativo);
    CHECK(itens[5].nota == "3/3");
    CHECK(itens[5].pecas == std::vector<Id>{Id::Select, Id::Fork, Id::Rpc});
    CHECK(itens[6].id == Id::Redundancia);
    CHECK_FALSE(itens[6].ativo);
    CHECK(itens[6].nota == "1/3");
    CHECK(itens[7].id == Id::Interrupcao);

    CHECK(itens[8].conexao == Conexao::Desvio);
    CHECK(itens[9].conexao == Conexao::ProxyReverso);
    CHECK(itens[8].nota.empty());
}

TEST_CASE("Quadro dos poderes: em dupla, a conexao entre os dois aparece para os dois, com o nome do outro") {
    const auto a = Andamento({{Id::Redirecionado}, {Id::Guardrails}});
    const std::vector<Item> um = QuadroDosPoderes::Itens(a, 0);
    REQUIRE(um.size() == 3);
    CHECK(um[2].grupo == Grupo::Conexao);
    CHECK(um[2].nota == "J2");
    const auto d = QuadroDosPoderes::Detalhar(a, 0, um[2], {}, {});
    CHECK(d.etiqueta == "CONEXÃO COM J2");
    CHECK(d.deOnde == "301 (J1) + guardrails (J2)");
    const std::vector<Item> dois = QuadroDosPoderes::Itens(a, 1);
    CHECK(dois[2].nota == "J1");
    CHECK(QuadroDosPoderes::Detalhar(a, 1, dois[2], {}, {}).deOnde == "301 (J1) + guardrails (J2)");

    CHECK(QuadroDosPoderes::TemOQueVer(Andamento({{}, {Id::Guardrails}})));
    CHECK_FALSE(QuadroDosPoderes::TemOQueVer(Andamento({{}, {}})));
    CHECK(QuadroDosPoderes::Itens(Andamento({{}, {Id::Guardrails}}), 0).empty());
}

TEST_CASE("Quadro dos poderes: o detalhe do poder diz o combo, as conexoes que valem e as que ainda podem") {
    const auto a = Andamento({{Id::Redirecionado}});
    const Item item = QuadroDosPoderes::Itens(a, 0)[0];
    auto d = QuadroDosPoderes::Detalhar(a, 0, item, {"INF420"}, {});
    CHECK(d.etiqueta == "CAMPO");
    CHECK(d.frase == Aprendizados::Da(Id::Redirecionado).linha);
    CHECK(d.notas == std::vector<std::string>{"Combo interrupção: 1 de 3 poderes de campo.",
                                              "Pode virar conexão: desvio 301, com guardrails (INF420)."});
    // Sem a materia do par a frente, nao promete.
    CHECK(QuadroDosPoderes::Detalhar(a, 0, item, {"INF451"}, {}).notas.size() == 1);

    // Com o par, ela vale, e deixa de ser promessa.
    const auto fechada = Andamento({{Id::Redirecionado, Id::Guardrails}});
    d = QuadroDosPoderes::Detalhar(fechada, 0, item, {"INF420"}, {});
    CHECK(d.notas[1] == "Conexão desvio 301, com guardrails.");
    CHECK(d.notas.size() == 2);
    // Com o par no caderno do parceiro, tambem.
    const auto dupla = Andamento({{Id::Redirecionado}, {Id::Guardrails}});
    d = QuadroDosPoderes::Detalhar(dupla, 0, item, {"INF420"}, {});
    CHECK(d.notas[1] == "Conexão desvio 301, com guardrails de J2.");
    CHECK(d.notas.size() == 2);
}

TEST_CASE("Quadro dos poderes: o detalhe do combo diz quantos faltam") {
    const auto conta = [](const std::vector<Id>& cartas) {
        const auto a = Andamento({cartas});
        return QuadroDosPoderes::Detalhar(a, 0, QuadroDosPoderes::Itens(a, 0)[cartas.size()], {}, {});
    };
    CHECK(conta({Id::Select}).conta == "Faltam 2 poderes de tiro para fechar.");
    CHECK(conta({Id::Select, Id::Fork}).conta == "Falta 1 poder de tiro para fechar.");
    const auto fechado = conta({Id::Select, Id::Fork, Id::Rpc});
    CHECK(fechado.etiqueta == "COMBO DE TIRO 3/3");
    CHECK(fechado.deOnde == "SELECT + fork() + RPC");
    CHECK(fechado.conta == "Combo fechado: já vale nas próximas provas.");
}

TEST_CASE("Quadro dos poderes: o cursor da a volta, e a lista rola so quando ele sai dela") {
    const auto a = Andamento({{Id::Redirecionado, Id::Guardrails}});
    const auto linhas = QuadroDosPoderes::Linhas(QuadroDosPoderes::Itens(a, 0));
    // PODERES, 2, COMBOS, 2, CONEXOES, 1.
    REQUIRE(linhas.size() == 8);
    CHECK(linhas[0].titulo == "PODERES");
    CHECK(linhas[3].titulo == "COMBOS");
    CHECK(linhas[6].titulo == "CONEXÕES");
    CHECK(linhas[7].item == 4);

    CHECK(QuadroDosPoderes::Mover(4, 1, 5) == 0);
    CHECK(QuadroDosPoderes::Mover(0, -1, 5) == 4);
    CHECK(QuadroDosPoderes::Mover(0, 1, 0) == 0);

    CHECK(QuadroDosPoderes::Topo(linhas, 4, 0, 20) == 0);
    CHECK(QuadroDosPoderes::Topo(linhas, 1, 0, 4) == 0);
    CHECK(QuadroDosPoderes::Topo(linhas, 4, 0, 4) == 4);
    // Subindo, o que ainda esta na tela nao rola; o que sai traz o titulo dele junto.
    CHECK(QuadroDosPoderes::Topo(linhas, 3, 4, 4) == 4);
    CHECK(QuadroDosPoderes::Topo(linhas, 2, 4, 4) == 3);
    CHECK(QuadroDosPoderes::Topo(linhas, 0, 3, 4) == 0);
}

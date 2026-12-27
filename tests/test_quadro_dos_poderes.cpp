//
// O que a tela dos poderes do semestre diz (QuadroDosPoderes).
//

#include "doctest.h"

#include <cstddef>
#include <set>
#include <string>
#include <vector>

#include "../Source/Curso/Aprendizados/Combos.h"
#include "../Source/Curso/Aprendizados/Conexoes.h"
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
    // Na escolha da carta cada um so abre os dele.
    CHECK_FALSE(QuadroDosPoderes::TemOQueVer(Andamento({{}, {Id::Guardrails}}), 0));
    CHECK(QuadroDosPoderes::TemOQueVer(Andamento({{}, {Id::Guardrails}}), 1));
    CHECK_FALSE(QuadroDosPoderes::TemOQueVer(Andamento({{}, {}})));
    CHECK(QuadroDosPoderes::Itens(Andamento({{}, {Id::Guardrails}}), 0).empty());
}

TEST_CASE("Quadro dos poderes: o detalhe do poder diz as conexoes que valem e as que ainda podem, e nada do combo") {
    using V = std::vector<std::string>;
    const auto a = Andamento({{Id::Redirecionado}});
    const Item item = QuadroDosPoderes::Itens(a, 0)[0];
    const auto d = QuadroDosPoderes::Detalhar(a, 0, item, {"INF420"}, {});
    CHECK(d.etiqueta == "CAMPO");
    CHECK(d.frase == Aprendizados::Da(Id::Redirecionado).linha);
    CHECK(d.notas == V{"Pode virar conexão neste semestre:", "desvio 301, com guardrails (INF420)"});

    // Com o par, ela vale, e deixa de ser promessa.
    const auto fechada = Andamento({{Id::Redirecionado, Id::Guardrails}});
    CHECK(QuadroDosPoderes::Detalhar(fechada, 0, item, {"INF420"}, {}).notas == V{"Conexão desvio 301, com guardrails."});
    // Com o par no caderno do parceiro, tambem.
    const auto dupla = Andamento({{Id::Redirecionado}, {Id::Guardrails}});
    CHECK(QuadroDosPoderes::Detalhar(dupla, 0, item, {"INF420"}, {}).notas == V{"Conexão desvio 301, com guardrails de J2."});

    // Com o combo fechado, tambem nao: ele e de todos da classe, e quem o conta e a lista.
    const auto comCombo = Andamento({{Id::Select, Id::Fork, Id::Rpc}});
    for (std::size_t k = 0; k < 3; ++k) {
        CHECK(QuadroDosPoderes::Detalhar(comCombo, 0, QuadroDosPoderes::Itens(comCombo, 0)[k], {}, {}).notas.empty());
    }
}

TEST_CASE("Quadro dos poderes: so promete conexao com materia que ainda vai dar carta neste semestre") {
    using V = std::vector<std::string>;
    // O 301 se conecta com o guardrails, da INF 420, e com o RPC, da INF 310.
    const auto a = Andamento({{Id::Redirecionado}});
    const Item item = QuadroDosPoderes::Itens(a, 0)[0];
    const auto notas = [&](const V& grade, const int feita) {
        return QuadroDosPoderes::Detalhar(a, 0, item, Semestre::MateriasAFrente(grade, feita), {}).notas;
    };
    // A INF 310 nao esta na grade.
    CHECK(notas({"INF321", "INF420", "INF250", "INF451"}, 0) == V{"Pode virar conexão neste semestre:", "desvio 301, com guardrails (INF420)"});
    // A INF 420 ja foi feita, ou e a ultima, que nao da carta.
    CHECK(notas({"INF321", "INF420", "INF250", "INF451"}, 1).empty());
    CHECK(notas({"INF321", "INF250", "INF451", "INF420"}, 0).empty());
    // Com as duas, a mais proxima primeiro.
    CHECK(notas({"INF321", "INF310", "INF420", "INF451"}, 0) ==
          V{"Pode virar conexão neste semestre:", "proxy reverso, com RPC (INF310)", "desvio 301, com guardrails (INF420)"});
}

TEST_CASE("Quadro dos poderes: todas as conexoes que ainda podem aparecem, e cabem no detalhe") {
    // O neuronio tem tres, cada uma com uma materia: a que nao aparecesse passaria por impossivel.
    const auto a = Andamento({{Id::Neuronio}});
    const auto d = QuadroDosPoderes::Detalhar(a, 0, QuadroDosPoderes::Itens(a, 0)[0], {"INF331", "INF425", "INF250"}, {});
    CHECK(d.notas == std::vector<std::string>{"Pode virar conexão neste semestre:", "teste de Turing, com máquina de Turing (INF331)",
                                              "rede profunda, com regressão (INF425)", "GPU, com SIMD (INF250)"});

    for (const Aprendizados::Descricao& poder : Aprendizados::Catalogo()) {
        std::size_t dele = 0;
        for (const Aprendizados::Conexoes::Descricao& c : Aprendizados::Conexoes::Lista()) dele += c.a == poder.id || c.b == poder.id ? 1 : 0;
        CAPTURE(poder.nome);
        CHECK(1 + dele <= QuadroDosPoderes::kNotas);   // uma linha para cada, e a que apresenta as possiveis
    }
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

TEST_CASE("Quadro dos poderes: a escolha livre tem todos os que faltam, uma vez, e na frente os que fecham alguma coisa") {
    // Dois de tiro: qualquer outro deles fecha o combo. E o 301, que se conecta com o guardrails.
    const std::vector<Id> tem{Id::Select, Id::Fork, Id::Redirecionado};
    const auto a = Andamento({tem});
    const std::vector<Item> livres = QuadroDosPoderes::Livres(a, 0);
    std::set<Id> vistos;
    for (const Item& item : livres) {
        CAPTURE(item.nome);
        CHECK(vistos.insert(item.id).second);
        CHECK_FALSE(Aprendizados::Combos::E(item.id));
        CHECK_FALSE(a.Caderno(0).Tem(item.id));
    }
    std::size_t poderes = 0;
    for (const Aprendizados::Descricao& d : Aprendizados::Catalogo()) poderes += Aprendizados::Combos::E(d.id) ? 0 : 1;
    CHECK(livres.size() == poderes - tem.size());

    // As partes, cada uma num bloco so: o combo, as conexoes, e as classes com quantos ele tem.
    std::vector<std::string> titulos;
    for (const auto& linha : QuadroDosPoderes::Linhas(livres)) {
        if (linha.item < 0) titulos.push_back(linha.titulo);
    }
    CHECK(titulos == std::vector<std::string>{"FECHA O COMBO DE TIRO", "ATIVA UMA CONEXÃO", "RASPÃO 0/3", "DEFESA 0/3", "CAMPO 1/3",
                                              "PONTO EXTRA 0/3", "FOCO 0/3"});
    const auto secaoDo = [&](const Id id) {
        for (const Item& item : livres) {
            if (item.id == id) return item.secao;
        }
        return std::string();
    };
    CHECK(secaoDo(Id::Guardrails) == "ATIVA UMA CONEXÃO");
    // O RPC e de tiro e se conecta com o 301: aparece uma vez, no combo, e antes dos que so fecham o combo.
    CHECK(livres[0].id == Id::Rpc);
    CHECK(livres[0].secao == "FECHA O COMBO DE TIRO");
}

TEST_CASE("Quadro dos poderes: a escolha livre diz o que cada um fecha, e com o parceiro tambem") {
    using V = std::vector<std::string>;
    const auto a = Andamento({{Id::Select, Id::Fork}});
    const Item rpc{Grupo::Poder, "RPC", "RPC", "", true, Id::Rpc};
    const std::string doCombo = "Fecha o combo de tiro: " + Aprendizados::Da(Id::Compilacao).nome + ".";
    const auto inteiro = QuadroDosPoderes::DetalharLivre(a, 0, rpc, {}, false);
    CHECK(inteiro.etiqueta == "TIRO 2/3");
    CHECK(inteiro.frase == Aprendizados::Da(Id::Rpc).linha);
    CHECK(inteiro.notas == V{doCombo, Aprendizados::Da(Id::Compilacao).linha});
    // Em dupla o lugar e pouco: so o que fecha.
    CHECK(QuadroDosPoderes::DetalharLivre(a, 0, rpc, {}, true).notas == V{doCombo});

    // O par do 301 esta no caderno de J2.
    const auto dupla = Andamento({{}, {Id::Guardrails}});
    const std::vector<Item> livres = QuadroDosPoderes::Livres(dupla, 0);
    REQUIRE(livres[0].secao == "ATIVA UMA CONEXÃO");
    bool achou = false;
    for (const Item& item : livres) {
        if (item.id != Id::Redirecionado) continue;
        achou = true;
        CHECK(item.secao == "ATIVA UMA CONEXÃO");
        CHECK(QuadroDosPoderes::DetalharLivre(dupla, 0, item, {}, true).notas == V{"Ativa a conexão desvio 301, com guardrails de J2."});
    }
    CHECK(achou);

    // Com o caderno cheio, tudo o que um poder fecha ainda cabe no detalhe.
    for (const Aprendizados::Descricao& d : Aprendizados::Catalogo()) {
        if (Aprendizados::Combos::E(d.id)) continue;
        Aprendizados::Caderno quase;
        for (const Aprendizados::Descricao& outro : Aprendizados::Catalogo()) {
            if (outro.id != d.id && !Aprendizados::Combos::E(outro.id)) quase.Aprender(outro.id);
        }
        const Semestre::Andamento cheio(std::vector<Semestre::Prova>(3), {quase});
        const std::vector<Item> falta = QuadroDosPoderes::Livres(cheio, 0);
        CAPTURE(d.nome);
        REQUIRE(falta.size() == 1);
        CHECK(falta[0].id == d.id);
        const std::size_t conexoes = Aprendizados::Conexoes::Fecha(quase, d.id).size();
        const std::size_t combo = Aprendizados::Combos::Fecha(quase, d.id) ? 1 : 0;
        CHECK(QuadroDosPoderes::DetalharLivre(cheio, 0, falta[0], {}, true).notas.size() == conexoes + combo);
    }
}

TEST_CASE("Quadro dos poderes: os lados pulam de uma parte da lista para a outra, dando a volta") {
    std::vector<Item> itens(6);
    for (std::size_t k = 0; k < itens.size(); ++k) itens[k].secao = k < 3 ? "A" : k < 5 ? "B" : "C";
    CHECK(QuadroDosPoderes::MoverSecao(itens, 1, 1) == 3);
    CHECK(QuadroDosPoderes::MoverSecao(itens, 4, 1) == 5);
    CHECK(QuadroDosPoderes::MoverSecao(itens, 5, 1) == 0);
    CHECK(QuadroDosPoderes::MoverSecao(itens, 4, -1) == 0);
    CHECK(QuadroDosPoderes::MoverSecao(itens, 0, -1) == 5);
    CHECK(QuadroDosPoderes::MoverSecao({}, 0, 1) == 0);
}

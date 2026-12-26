//
// A dupla no Modo Semestre (requisitos-semestre.md, S11): quem o abre, os dois cadernos e a escolha de
// cada um.
//

#include "doctest.h"

#include <cstddef>
#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include "../Source/Curso/Aprendizados/Cartas.h"
#include "../Source/Curso/Aprendizados/Poderes/INF110.h"
#include "../Source/Curso/Aprendizados/Poderes/INF220.h"
#include "../Source/Curso/Aprendizados/Poderes/INF250.h"
#include "../Source/Curso/Aprendizados/Poderes/INF310.h"
#include "../Source/Curso/Aprendizados/Poderes/INF340.h"
#include "../Source/Curso/Aprendizados/Poderes/INF451.h"
#include "../Source/Curso/Aprendizados/Ritmo.h"
#include "../Source/Curso/Semestre.h"
#include "../Source/Interface/QuadroDoSemestre.h"
#include "../Source/Regras/Variacao.h"

namespace {

    using Aprendizados::Id;

    std::vector<Semestre::Prova> Provas(const std::size_t quantas) {
        std::vector<Semestre::Prova> provas(quantas);
        for (std::size_t k = 0; k < quantas; ++k) provas[k].materia = static_cast<int>(k);
        return provas;
    }

    Semestre::Andamento Dupla(const std::size_t quantas) {
        return Semestre::Andamento(Provas(quantas), std::vector<Aprendizados::Caderno>(2));
    }
}

TEST_CASE("Semestre em dupla: basta um dos dois ter passado no TCC") {
    const Materias::Lista curso = Materias::LerMaterias(R"({ "materias": [
        { "codigo": "A", "nome": "INF 1", "professor": "Ana", "chefe": "ana", "coluna": 0,
          "desbloqueio": { "tipo": "sempre" } },
        { "codigo": "TCC", "nome": "TCC", "professor": "Tom", "chefe": "tom", "coluna": 1,
          "orientacao": true, "desbloqueio": { "tipo": "sempre" } }
    ] })");
    Progresso passou;
    passou.RegistrarNota(curso.IndiceDe("TCC"), 60.0f, Dificuldade::Nivel::Normal);
    Progresso naoPassou;
    naoPassou.RegistrarNota(curso.IndiceDe("TCC"), 59.0f, Dificuldade::Nivel::Normal);
    naoPassou.RegistrarNota(curso.IndiceDe("A"), 100.0f, Dificuldade::Nivel::Normal);

    CHECK(Semestre::Liberado(curso, {&passou, &naoPassou}));
    CHECK(Semestre::Liberado(curso, {&naoPassou, &passou}));
    CHECK(Semestre::Liberado(curso, {&passou, &passou}));
    CHECK_FALSE(Semestre::Liberado(curso, {&naoPassou, &naoPassou}));
    CHECK_FALSE(Semestre::Liberado(curso, std::vector<const Progresso*>{}));
}

TEST_CASE("Semestre em dupla: as provas sao dos dois, e cada um tem o caderno e a escolha dele") {
    Semestre::Andamento a = Dupla(3);
    REQUIRE(a.Alunos() == 2u);
    CHECK_FALSE(a.EscolhaPendente());

    a.Registrar(75.0f);
    CHECK(a.EscolhaPendente(0));
    CHECK(a.EscolhaPendente(1));

    // O segundo escolhe antes: falta o primeiro, e a escolha da prova continua pendente.
    a.Escolher(Id::Snapshot, 1);
    CHECK_FALSE(a.EscolhaPendente(1));
    CHECK(a.EscolhaPendente(0));
    CHECK(a.EscolhaPendente());
    REQUIRE(a.ProvaDaEscolha() != nullptr);
    CHECK(a.ProvaDaEscolha()->materia == 0);
    CHECK(a.Caderno(1).Tem(Id::Snapshot));
    CHECK(a.Caderno(0).Vazio());

    // Quem ja escolheu nao escolhe de novo na mesma prova.
    a.Escolher(Id::Overclock, 1);
    CHECK(a.Caderno(1).Itens() == std::vector<Id>{Id::Snapshot});

    // Os dois podem aprender o mesmo.
    a.Escolher(Id::Snapshot, 0);
    CHECK_FALSE(a.EscolhaPendente());
    CHECK(a.ProvaDaEscolha() == nullptr);
    CHECK(a.Caderno(0).Itens() == std::vector<Id>{Id::Snapshot});

    // Pular a escolha de um nao pula a do outro.
    a.Registrar(80.0f);
    a.PularEscolha(0);
    CHECK_FALSE(a.EscolhaPendente(0));
    CHECK(a.EscolhaPendente(1));
    a.Escolher(Id::Heap, 1);
    CHECK_FALSE(a.EscolhaPendente());

    // A ultima prova nao deixa escolha, para nenhum dos dois.
    a.Registrar(90.0f);
    CHECK(a.Concluido());
    CHECK_FALSE(a.EscolhaPendente(0));
    CHECK_FALSE(a.EscolhaPendente(1));
    CHECK(a.Caderno(1).Itens() == std::vector<Id>{Id::Snapshot, Id::Heap});
}

TEST_CASE("Semestre em dupla: quem joga sozinho e o primeiro aluno, e so ele") {
    Semestre::Andamento a(Provas(2));
    CHECK(a.Alunos() == 1u);
    a.Registrar(75.0f);
    CHECK_FALSE(a.EscolhaPendente(1));
    a.Escolher(Id::Heap, 1);
    a.PularEscolha(1);
    CHECK(a.EscolhaPendente());
    a.Escolher(Id::Heap);
    CHECK(a.Caderno().Tem(Id::Heap));
    CHECK_FALSE(a.EscolhaPendente());
    // Sem caderno nenhum, ainda ha um aluno.
    CHECK(Semestre::Andamento(Provas(2), std::vector<Aprendizados::Caderno>{}).Alunos() == 1u);
}

TEST_CASE("Semestre em dupla: o poder que os dois tem se reveza, e a barra do segundo enche na espera dele") {
    // Os que mexem nos tiros todos ou no professor: juntas, as duas vezes valeriam por uma.
    const std::vector<Aprendizados::Ritmo> ritmos{
        Aprendizados::Hlt::kRitmo,           Aprendizados::Limit::kRitmo,    Aprendizados::RoundRobin::kRitmo,
        Aprendizados::ColetorDeLixo::kRitmo, Aprendizados::Semaforo::kRitmo,  Aprendizados::Rollback::kRitmo,
        Aprendizados::Escopo::kRitmo};
    for (size_t k = 0; k < ritmos.size(); ++k) {
        const Aprendizados::Ritmo& r = ritmos[k];
        CAPTURE(k);
        Aprendizados::RelogioDoPoder um;
        Aprendizados::RelogioDoPoder dois;
        dois.Partir(r.ComecoDoSegundo());
        CHECK(dois.NaGrade(r.EmT(dois.t), &r).cheia == doctest::Approx(0.0f));
        float barra = 0.0f;
        for (float t = 0.0f; t < 60.0f; t += 0.016f) {
            CAPTURE(t);
            CHECK_FALSE((r.Agindo(um.t) && r.Agindo(dois.t)));
            // A de quem joga sozinho, e a do primeiro, e a de sempre.
            CHECK(um.NaGrade(r.EmT(um.t), &r).cheia == r.EmT(um.t).cheia);
            const Aprendizados::Recarga dele = dois.NaGrade(r.EmT(dois.t), &r);
            if (r.Vezes(dois.t) == 0) {
                // A primeira espera, mais longa: enche sem parar e sem salto ate a vez dele.
                CHECK(dele.cheia - barra <= 0.016f / r.primeiro);
                if (t > 0.0f) CHECK(dele.cheia > barra);
                barra = dele.cheia;
            } else {
                CHECK(dele.cheia == r.EmT(dois.t).cheia);
                CHECK(dele.agindo == r.Agindo(dois.t));
            }
            um.Andar(0.016f, false);
            dois.Andar(0.016f, false);
        }
        CHECK(barra == doctest::Approx(1.0f).epsilon(0.01));
        CHECK(r.Vezes(um.t) >= 3);
        CHECK(r.Vezes(dois.t) >= r.Vezes(um.t) - 1);
    }
    // Quem nao tem ritmo nao se reveza: a barra e a dele.
    Aprendizados::RelogioDoPoder semRitmo;
    semRitmo.Partir(-3.0f);
    CHECK(semRitmo.NaGrade({true, 0.4f}, nullptr).cheia == doctest::Approx(0.4f));
}

TEST_CASE("Semestre em dupla: cada um tem o sorteio de cartas dele, e o do primeiro e o de quem joga so") {
    std::set<std::uint32_t> sementes;
    for (int etapa = 0; etapa < 7; ++etapa) {
        // O rotulo de antes da dupla: se ele mudar, mudam as cartas de quem joga sozinho.
        CHECK(Semestre::SementeDaEscolha(1234u, etapa) ==
              Variacao::Misturar(1234u, Variacao::Rotulo("semestre, escolha " + std::to_string(etapa))));
        CHECK(Semestre::SementeDaEscolha(1234u, etapa, 0) == Semestre::SementeDaEscolha(1234u, etapa));
        sementes.insert(Semestre::SementeDaEscolha(1234u, etapa, 0));
        sementes.insert(Semestre::SementeDaEscolha(1234u, etapa, 1));
    }
    CHECK(sementes.size() == 14u);

    // O caderno do piloto segue as cartas de cada um: quase sempre os dois montam cadernos diferentes.
    const std::vector<std::string> codigos{"INF213", "INF220", "INF250", "INF420", "INF451", "INF429"};
    int diferentes = 0;
    for (std::uint32_t semente = 1; semente <= 20; ++semente) {
        const auto caderno = [&](const std::size_t quem) {
            return Semestre::CadernoDoPiloto(codigos, 5, semente, Semestre::Escolha::Rodizio, quem).Itens();
        };
        CHECK(caderno(0) == Semestre::CadernoDoPiloto(codigos, 5, semente).Itens());
        if (caderno(0) != caderno(1)) ++diferentes;
        // As do segundo saem do sorteio dele.
        const std::vector<Id> cartas =
            Aprendizados::Cartas({}, "INF213", Semestre::SementeDaEscolha(semente, 0, 1),
                                 Semestre::MateriasAFrente(codigos, 0));
        REQUIRE_FALSE(cartas.empty());
        CHECK(caderno(1).front() == cartas.front());
    }
    CHECK(diferentes >= 18);
}

TEST_CASE("Semestre em dupla: as linhas das telas dizem de quem e cada caderno") {
    Aprendizados::Caderno deUm, deDois;
    deDois.Aprender(Id::Guardrails);
    deDois.Aprender(Id::Redirecionado);
    const Semestre::Andamento a(Provas(3), std::vector<Aprendizados::Caderno>{deUm, deDois});
    CHECK(QuadroDoSemestre::Caderno(a, 0) == "J1: nenhum aprendizado ainda.");
    CHECK(QuadroDoSemestre::Caderno(a, 1) == "J2: guardrails, 301.");
    // Em meia tela a conexao so diz o nome: as duas pecas ja estao na linha de cima.
    CHECK(QuadroDoSemestre::Conexoes(a, 0).empty());
    CHECK(QuadroDoSemestre::Conexoes(a, 1) == "Conexão: desvio 301.");

    // Sozinho, as linhas sao as de sempre.
    const Semestre::Andamento so(Provas(3), deDois);
    CHECK(QuadroDoSemestre::Caderno(so, 0) == QuadroDoSemestre::Caderno(deDois));
    CHECK(QuadroDoSemestre::Conexoes(so, 0) == "Conexão: desvio 301 (301 + guardrails).");
}

TEST_CASE("Semestre em dupla: as telas dizem o que se conecta entre os dois") {
    using Aprendizados::Conexao;
    Aprendizados::Caderno deUm, deDois;
    deUm.Aprender(Id::Redirecionado);
    deDois.Aprender(Id::Guardrails);
    deDois.Aprender(Id::Rejeita);
    deDois.Aprender(Id::Retropropagacao);
    const Semestre::Andamento a(Provas(3), std::vector<Aprendizados::Caderno>{deUm, deDois});
    REQUIRE(a.DoParceiro(0) != nullptr);
    CHECK(a.DoParceiro(0)->Itens() == deDois.Itens());
    CHECK(a.DoParceiro(1)->Itens() == deUm.Itens());
    CHECK(QuadroDoSemestre::Conexoes(a, 0) == "Com J2: desvio 301.");
    CHECK(QuadroDoSemestre::Conexoes(a, 1) == "Conexão: dados de treino. Com J1: desvio 301.");

    // Na escolha, quem olha a carta le o que ela faz, e o parceiro le o convite.
    const auto recados = QuadroDoSemestre::RecadosDasConexoes(Id::Redirecionado, {Conexao::ProxyReverso}, {Conexao::Desvio}, 1);
    REQUIRE(recados.size() == 2);
    CHECK(recados[0].linha == "proxy reverso: Cada 301 também acerta o professor três vezes.");
    CHECK(recados[0].lembrete == "Você já tem RPC: A Dúvida some e reaparece perto do professor.");
    CHECK(recados[1].linha ==
          "desvio 301: Cada tiro que a grade dos guardrails barra volta como Dúvida no professor.");
    CHECK(recados[1].lembrete == "J2 tem guardrails: Uma grade em volta de você barra os tiros.");
    CHECK(QuadroDoSemestre::RecadosDasConexoes(Id::Guardrails, {}, {}, 0).empty());
    CHECK(QuadroDoSemestre::Convite(Id::Guardrails, {Conexao::Desvio}, 1) ==
          "J2 pode pegar guardrails: conecta com a sua carta 301 (desvio 301).");
    CHECK(QuadroDoSemestre::Convite(Id::Guardrails, {}, 1).empty());

    // A etiqueta da carta e uma so, com as dela e as do parceiro.
    using V = std::vector<Conexao>;
    CHECK(QuadroDoSemestre::EtiquetaDasConexoes({}, {}, 1).empty());
    CHECK(QuadroDoSemestre::EtiquetaDasConexoes(V{Conexao::Desvio}, {}, 1) == "ATIVA CONEXÃO: desvio 301");
    CHECK(QuadroDoSemestre::EtiquetaDasConexoes(V{Conexao::Desvio, Conexao::Await}, {}, 1) == "ATIVA 2 CONEXÕES");
    CHECK(QuadroDoSemestre::EtiquetaDasConexoes({}, V{Conexao::Desvio}, 1) == "CONEXÃO COM J2: desvio 301");
    CHECK(QuadroDoSemestre::EtiquetaDasConexoes({}, V{Conexao::Desvio, Conexao::Await}, 0) == "2 CONEXÕES COM J1");
    CHECK(QuadroDoSemestre::EtiquetaDasConexoes(V{Conexao::Desvio}, V{Conexao::Await}, 1) == "ATIVA 2 CONEXÕES, 1 COM J2");

    // O plano chama os dois: a outra peca pode ser de qualquer um. Se o parceiro ja tem a carta, com o par a conexao
    // seria so dele, e o plano e so do aluno.
    const std::vector<std::string> aFrente{"INF310", "INF420"};
    CHECK(QuadroDoSemestre::Plano(a, 1, Id::Neuronio, {"INF425"}, {}) ==
          "Pode virar conexão: rede profunda, se você ou J1 pegar regressão (INF425).");
    CHECK(QuadroDoSemestre::Plano(a, 1, Id::Redirecionado, {"INF310"}, {}) ==
          "Pode virar conexão: proxy reverso, com RPC (INF310).");
    CHECK(QuadroDoSemestre::Plano(Semestre::Andamento(Provas(3)), 0, Id::Redirecionado, aFrente, {}) ==
          "Pode virar conexão: proxy reverso, com RPC (INF310); desvio 301, com guardrails (INF420).");

    // Sozinho, nao ha parceiro.
    CHECK(Semestre::Andamento(Provas(3), deUm).DoParceiro(0) == nullptr);
}

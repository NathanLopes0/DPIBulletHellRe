//
// As conexoes do Modo Semestre (Documento de design do Buildcraft, secao 3): a lista, quando cada uma
// vale, o sorteio que as oferece e os limites do que fazem.
//

#include "doctest.h"

#include <algorithm>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "../Source/Curso/Aprendizados/Aprendizados.h"
#include "../Source/Curso/Semestre.h"
#include "../Source/Regras/Variacao.h"

using Aprendizados::Conexao;
using Aprendizados::Id;
namespace C = Aprendizados::Conexoes;

namespace {
    Aprendizados::Caderno Com(const std::vector<Id>& ids) {
        Aprendizados::Caderno c;
        for (const Id id : ids) c.Aprender(id);
        return c;
    }

    bool Tem(const std::vector<Id>& cartas, const Id id) {
        return std::find(cartas.begin(), cartas.end(), id) != cartas.end();
    }
}

TEST_CASE("Conexoes: a lista e curada, de pares de classes diferentes e com texto") {
    const std::vector<C::Descricao>& lista = C::Lista();
    REQUIRE(lista.size() == 65u);
    std::set<std::pair<Id, Id>> pares;
    for (size_t k = 0; k < lista.size(); ++k) {
        const C::Descricao& d = lista[k];
        CAPTURE(d.nome);
        CHECK(static_cast<size_t>(d.id) == k);
        CHECK(&C::Da(d.id) == &d);
        // Duas pecas de materia, de classes diferentes, e na ordem do catalogo. A classe Foco e a excecao: a
        // barreira e o long polling ligam dois poderes dela, porque so ela tem o que fazer com o foco (D20).
        CHECK(!Aprendizados::Combos::E(d.a));
        CHECK(!Aprendizados::Combos::E(d.b));
        const bool doFoco = d.id == Conexao::Barreira || d.id == Conexao::LongPolling;
        CHECK((Aprendizados::Da(d.a).tipo == Aprendizados::Da(d.b).tipo) == doFoco);
        if (doFoco) CHECK(Aprendizados::Da(d.a).tipo == Aprendizados::Tipo::Foco);
        CHECK(static_cast<int>(d.a) < static_cast<int>(d.b));
        CHECK(pares.insert({d.a, d.b}).second);
        CHECK(!d.nome.empty());
        CHECK(!d.linha.empty());
        CHECK(std::count_if(d.linha.begin(), d.linha.end(),
                            [](const char c) { return (static_cast<unsigned char>(c) & 0xC0u) != 0x80u; }) <= Aprendizados::kLetrasDaFrase);
        CHECK(!d.conta.empty());
    }
    CHECK(C::Da(Conexao::Desvio).a == Id::Redirecionado);
    CHECK(C::Da(Conexao::Desvio).b == Id::Guardrails);
    CHECK(C::Da(Conexao::DadosDeTreino).a == Id::Rejeita);
    CHECK(C::Da(Conexao::DadosDeTreino).b == Id::Retropropagacao);
    CHECK(C::Peca(Id::Guardrails));
    CHECK(C::Peca(Id::Retropropagacao));
    // Toda carta e peca de ao menos uma: nenhuma escolha fecha a porta das conexoes.
    for (const Aprendizados::Descricao& d : Aprendizados::Catalogo()) {
        CAPTURE(d.chave);
        CHECK(C::Peca(d.id) != Aprendizados::Combos::E(d.id));
    }
    // Duas pecas nunca sao da mesma materia: o aluno escolhe uma carta por materia, e nao as teria juntas.
    for (const C::Descricao& d : lista) CHECK(Aprendizados::Da(d.a).materia != Aprendizados::Da(d.b).materia);
}

TEST_CASE("Conexoes: as regras tem gatilho, forca e limite, e nenhuma puxa quem avisa as outras") {
    int regras = 0;
    // Os que tem aviso proprio (Campo::Feito): puxados, disparariam as conexoes escritas em codigo.
    const std::set<Id> avisam{Id::Guardrails, Id::Rejeita, Id::Retropropagacao, Id::Hlt, Id::Neuronio, Id::Select,
                              Id::Particao, Id::OrderBy, Id::Pilha, Id::Malloc, Id::Outlier, Id::Breakpoint,
                              Id::Snapshot, Id::Bolha};
    for (const C::Descricao& d : C::Lista()) {
        CAPTURE(d.nome);
        const C::Regra& r = d.regra;
        if (r.quando == C::Quando::Propria) continue;
        ++regras;
        CHECK((r.gatilho == d.a || r.gatilho == d.b));
        CHECK(d.Alvo() != r.gatilho);
        CHECK((d.Alvo() == d.a || d.Alvo() == d.b));
        CHECK(r.quanto > 0.0f);
        CHECK(r.vezes >= 1);
        CHECK(r.janela >= 1.0f);
        CHECK(!r.carimbo.empty());
        const bool puxa = r.efeito == C::Efeito::Agir || r.efeito == C::Efeito::Encher;
        if (puxa) CHECK(avisam.count(d.Alvo()) == 0u);
        if (r.efeito == C::Efeito::Encher) CHECK(r.quanto <= 1.0f);
        // Os pedidos tem um poder so que os atende.
        if (r.efeito == C::Efeito::Notificar) CHECK(d.Alvo() == Id::Observer);
        if (r.efeito == C::Efeito::Retornar) CHECK(d.Alvo() == Id::Return);
        const auto extra = [](const Id id) { return Aprendizados::Da(id).tipo == Aprendizados::Tipo::PontoExtra; };
        // Quem dispara no gasto e a peca do Ponto Extra; e so quem o tem conta estrela.
        if (r.quando == C::Quando::Gastou) CHECK(extra(r.gatilho));
        if (r.efeito == C::Efeito::Estrela) CHECK((extra(d.a) || extra(d.b)));
    }
    CHECK(regras == 53);
    // As doze primeiras tem codigo so delas.
    CHECK(C::Da(Conexao::AddEventListener).regra.quando == C::Quando::Propria);
}

TEST_CASE("Conexoes: a carta diz o que ainda pode fechar") {
    using V = std::vector<std::string>;
    // O 301 fecha com os guardrails (INF 420) e com o RPC (INF 310).
    CHECK(C::Prepara({}, Id::Redirecionado, V{"INF420", "INF310"}) ==
          std::vector<Conexao>{Conexao::Desvio, Conexao::ProxyReverso});
    CHECK(C::Prepara({}, Id::Redirecionado, V{"INF420"}) == std::vector<Conexao>{Conexao::Desvio});
    CHECK(C::Prepara({}, Id::Redirecionado, V{"INF451"}).empty());
    // A que o aluno ja tem nao prepara nada; a que fecha agora e do Fecha.
    CHECK(C::Prepara(Com({Id::Redirecionado}), Id::Redirecionado, V{"INF420"}).empty());
    CHECK(C::Prepara(Com({Id::Guardrails}), Id::Redirecionado, V{"INF420"}).empty());
}

TEST_CASE("Conexoes: vale com as duas pecas, e a carta diz qual fecha") {
    CHECK(C::Ativas(Aprendizados::Caderno{}).empty());
    CHECK(C::Ativas(Com({Id::Guardrails})).empty());
    CHECK(C::Ativas(Com({Id::Guardrails, Id::Redirecionado})) == std::vector<Conexao>{Conexao::Desvio});
    CHECK(C::Ativas(Com({Id::Retropropagacao, Id::Redirecionado, Id::Rejeita, Id::Guardrails})) ==
          std::vector<Conexao>{Conexao::Desvio, Conexao::DadosDeTreino});
    // A ordem em que se aprende nao importa.
    CHECK(C::Fecha(Com({Id::Redirecionado}), Id::Guardrails) == std::vector<Conexao>{Conexao::Desvio});
    CHECK(C::Fecha(Com({Id::Guardrails}), Id::Redirecionado) == std::vector<Conexao>{Conexao::Desvio});
    CHECK(C::Fecha(Com({Id::Rejeita}), Id::Retropropagacao) == std::vector<Conexao>{Conexao::DadosDeTreino});
    // Sem a outra peca, ou ja tendo esta, nao fecha nada.
    CHECK(C::Fecha(Aprendizados::Caderno{}, Id::Guardrails).empty());
    CHECK(C::Fecha(Com({Id::Rejeita}), Id::Guardrails).empty());
    CHECK(C::Fecha(Com({Id::Redirecionado, Id::Guardrails}), Id::Guardrails).empty());
}

TEST_CASE("Conexoes: o sorteio pesa o que o aluno ja tem e o que ainda vem") {
    namespace P = Aprendizados::Pesos;
    using V = std::vector<std::string>;
    const auto peso = [](const std::vector<Id>& tem, const Id id, const V& aFrente) {
        return Aprendizados::PesoDaCarta(Com(tem), id, aFrente);
    };
    // Caderno vazio e nada a frente: todas valem o mesmo.
    for (const Id id : Aprendizados::DaMateria("INF420")) CHECK(peso({}, id, {}) == P::kBase);
    // A classe que o aluno ja tem puxa um pouco (o neuronio e o overclock sao de raspao).
    CHECK(peso({Id::Overclock}, Id::Neuronio, {}) == P::kBase + P::kDaClasse);
    CHECK(peso({Id::Overclock}, Id::Agentes, {}) == P::kBase);
    // Fechar uma conexao agora puxa muito mais: o 301 com a grade.
    CHECK(peso({Id::Redirecionado}, Id::Guardrails, {}) == P::kBase + P::kFecha);
    CHECK(peso({Id::Redirecionado}, Id::Retropropagacao, {}) == P::kBase);
    // E a peca cujo par e de uma materia que ainda vem, no meio: o malloc com o swap da INF 451.
    CHECK(peso({}, Id::Malloc, {"INF340", "INF451"}) == P::kBase + P::kPrepara);
    CHECK(peso({}, Id::Malloc, {"INF321", "INF425"}) == P::kBase);
    // As parcelas somam: o snapshot fecha com a retropropagacao, e a classe dele ja esta no caderno.
    CHECK(peso({Id::Retropropagacao, Id::Guardrails}, Id::Snapshot, {}) == P::kBase + P::kDaClasse + P::kFecha);
}

TEST_CASE("Conexoes: a carta que fecha sai quase sempre, e nunca sozinha") {
    const Aprendizados::Caderno so301 = Com({Id::Redirecionado});
    int fecham = 0;
    std::set<Id> vistas;
    constexpr int kSementes = 600;
    for (std::uint32_t semente = 0; semente < kSementes; ++semente) {
        CAPTURE(semente);
        const std::vector<Id> cartas = Aprendizados::Cartas(so301, "INF420", semente);
        REQUIRE(cartas.size() == 3u);
        fecham += Tem(cartas, Id::Guardrails) ? 1 : 0;
        vistas.insert(cartas.begin(), cartas.end());
        // Sem repetir, e na ordem do catalogo.
        CHECK(std::is_sorted(cartas.begin(), cartas.end(),
                             [](const Id x, const Id y) { return static_cast<int>(x) < static_cast<int>(y); }));
        CHECK(std::set<Id>(cartas.begin(), cartas.end()).size() == 3u);
        // A mesma semente, as mesmas cartas.
        CHECK(Aprendizados::Cartas(so301, "INF420", semente) == cartas);
    }
    // Peso, e nao garantia: sem peso ela sairia em tres de cada sete maos; com ele, em sete de cada dez.
    CHECK(fecham > kSementes * 64 / 100);
    CHECK(fecham < kSementes * 79 / 100);
    // E as sete da materia continuam saindo.
    CHECK(vistas.size() == 7u);
}

TEST_CASE("Conexoes: sem peso nenhum, as sete saem por igual") {
    std::map<Id, int> vezes;
    constexpr int kSementes = 2000;
    for (std::uint32_t semente = 0; semente < kSementes; ++semente) {
        for (const Id id : Aprendizados::Cartas({}, "INF420", semente)) ++vezes[id];
    }
    REQUIRE(vezes.size() == 7u);
    // Tres de sete: 43% das maos cada uma.
    for (const auto& [id, n] : vezes) {
        CAPTURE(static_cast<int>(id));
        CHECK(n > kSementes * 38 / 100);
        CHECK(n < kSementes * 48 / 100);
    }
    // Com tres ou menos faltando, saem todas, com peso ou sem.
    const Aprendizados::Caderno c = Com({Id::Redirecionado, Id::Agentes, Id::Neuronio, Id::Reforco, Id::Lote});
    CHECK(Aprendizados::Cartas(c, "INF420", 3u) == std::vector<Id>{Id::Retropropagacao, Id::Guardrails, Id::Alucinacao});
}

TEST_CASE("Conexoes: as materias a frente sao as que ainda dao carta") {
    using V = std::vector<std::string>;
    const V codigos{"INF220", "INF332", "INF321", "INF420", "INF451", "INF429"};
    CHECK(Semestre::MateriasAFrente(codigos, 0) == V{"INF332", "INF321", "INF420", "INF451"});
    CHECK(Semestre::MateriasAFrente(codigos, 3) == V{"INF451"});
    // A ultima prova nao deixa escolha: depois da quinta, nao vem mais nada.
    CHECK(Semestre::MateriasAFrente(codigos, 4).empty());
    CHECK(Semestre::MateriasAFrente({}, 0).empty());
}

TEST_CASE("Conexoes: na dupla, valem com uma peca em cada caderno") {
    const Aprendizados::Caderno vazio;
    const Aprendizados::Caderno so301 = Com({Id::Redirecionado});
    const Aprendizados::Caderno soGrade = Com({Id::Guardrails});
    CHECK(C::EntreOsDois(vazio, vazio).empty());
    CHECK(C::EntreOsDois(so301, so301).empty());
    // Tanto faz quem tem qual.
    CHECK(C::EntreOsDois(so301, soGrade) == std::vector<Conexao>{Conexao::Desvio});
    CHECK(C::EntreOsDois(soGrade, so301) == std::vector<Conexao>{Conexao::Desvio});
    // A que um dos dois ja tem inteira e dele, e nao vale de novo na dupla.
    const Aprendizados::Caderno osDois = Com({Id::Redirecionado, Id::Guardrails});
    CHECK(C::EntreOsDois(osDois, soGrade).empty());
    CHECK(C::EntreOsDois(so301, osDois).empty());

    // A carta que fecha com o parceiro, e a que nao.
    CHECK(C::FechaComOParceiro(vazio, so301, Id::Guardrails) == std::vector<Conexao>{Conexao::Desvio});
    CHECK(C::FechaComOParceiro(vazio, so301, Id::Retropropagacao).empty());
    CHECK(C::FechaComOParceiro(vazio, vazio, Id::Guardrails).empty());
    // Com o par no proprio caderno ela e so do aluno (Fecha); e a que o parceiro ja tem nao fecha nada com ele.
    CHECK(C::FechaComOParceiro(so301, so301, Id::Guardrails).empty());
    CHECK(C::FechaComOParceiro(vazio, osDois, Id::Guardrails).empty());
}

TEST_CASE("Conexoes: a carta que promete uma conexao com o parceiro a cumpre") {
    // Em toda dupla de cartas: o que a tela diz antes da escolha e o que vale na luta depois dela.
    for (const Aprendizados::Descricao& minha : Aprendizados::Catalogo()) {
        for (const Aprendizados::Descricao& dele : Aprendizados::Catalogo()) {
            CAPTURE(minha.chave);
            CAPTURE(dele.chave);
            CHECK(C::FechaComOParceiro({}, Com({dele.id}), minha.id) == C::EntreOsDois(Com({minha.id}), Com({dele.id})));
        }
    }
    // E com os cadernos ja cheios, em que um dos dois pode ter a outra peca, as duas ou a propria carta: as que valem
    // depois e nao valiam antes sao as que ela prometeu.
    std::vector<Id> todas;
    for (const Aprendizados::Descricao& d : Aprendizados::Catalogo()) {
        if (!Aprendizados::Combos::E(d.id)) todas.push_back(d.id);
    }
    int prometidas = 0;
    int proprias = 0;
    for (std::uint32_t semente = 0; semente < 400; ++semente) {
        CAPTURE(semente);
        Variacao::Sorteio sorteio(semente);
        std::vector<Id> ids = todas;
        sorteio.Embaralhar(ids);
        Aprendizados::Caderno meu, dele;
        for (std::size_t k = 0; k < 16; ++k) meu.Aprender(ids[k]);
        sorteio.Embaralhar(ids);
        for (std::size_t k = 0; k < 16; ++k) dele.Aprender(ids[k]);
        const std::vector<Conexao> antes = C::EntreOsDois(meu, dele);
        CHECK(C::EntreOsDois(dele, meu) == antes);
        // A que um dos dois tem inteira nao vale de novo entre eles.
        for (const Aprendizados::Caderno* um : {&meu, &dele}) {
            for (const Conexao c : C::Ativas(*um)) {
                CHECK(std::find(antes.begin(), antes.end(), c) == antes.end());
                ++proprias;
            }
        }
        sorteio.Embaralhar(ids);
        const Id carta = *std::find_if(ids.begin(), ids.end(), [&](const Id id) { return !meu.Tem(id); });
        const std::vector<Conexao> promete = C::FechaComOParceiro(meu, dele, carta);
        meu.Aprender(carta);
        std::vector<Conexao> novas;
        for (const Conexao c : C::EntreOsDois(meu, dele)) {
            if (std::find(antes.begin(), antes.end(), c) == antes.end()) novas.push_back(c);
        }
        CHECK(novas == promete);
        prometidas += static_cast<int>(promete.size());
    }
    // Os cadernos sorteados passaram pelos dois casos.
    CHECK(prometidas > 50);
    CHECK(proprias > 50);
}

TEST_CASE("Conexoes: na dupla, cada uma vale no aluno da peca que responde") {
    for (const C::Descricao& d : C::Lista()) {
        CAPTURE(d.nome);
        // Toda conexao diz quem dispara e quem responde, a de codigo proprio tambem.
        CHECK((d.regra.gatilho == d.a || d.regra.gatilho == d.b));
        // So quem tem a classe Ponto Extra conta estrela: ela responde no aluno dessa peca.
        if (d.regra.efeito == C::Efeito::Estrela) CHECK(Aprendizados::Da(d.Alvo()).tipo == Aprendizados::Tipo::PontoExtra);
    }
    // As de codigo proprio, uma por uma: a que pede uma coisa a um poder (Campo::Pedir) fica com quem o tem, e a que
    // guarda o tiro de um aviso (o outlier, o breakpoint), com quem avisa: na outra ponta, o aviso chega depois.
    const std::map<Conexao, Id> responde{
        {Conexao::Desvio, Id::Redirecionado},      {Conexao::DadosDeTreino, Id::Retropropagacao},
        {Conexao::Await, Id::Promise},             {Conexao::TesteDeTuring, Id::Turing},
        {Conexao::TabelaParticionada, Id::Select}, {Conexao::VetorOrdenado, Id::Predicao},
        {Conexao::PopGuloso, Id::Guloso},          {Conexao::Thrashing, Id::Swap},
        {Conexao::LimpezaDeDados, Id::Outlier},    {Conexao::PassoAPasso, Id::Breakpoint},
        {Conexao::Restauracao, Id::Retropropagacao}, {Conexao::AddEventListener, Id::Observer}};
    for (const C::Descricao& d : C::Lista()) {
        if (d.regra.quando != C::Quando::Propria) continue;
        CAPTURE(d.nome);
        REQUIRE(responde.count(d.id) == 1u);
        CHECK(d.Alvo() == responde.at(d.id));
    }
}

TEST_CASE("Conexoes: na dupla, o sorteio puxa a carta que fecha com o parceiro") {
    namespace P = Aprendizados::Pesos;
    const Aprendizados::Caderno so301 = Com({Id::Redirecionado});
    CHECK(Aprendizados::PesoDaCarta({}, Id::Guardrails, {}, &so301) == P::kBase + P::kFecha);
    CHECK(Aprendizados::PesoDaCarta({}, Id::Retropropagacao, {}, &so301) == P::kBase);
    CHECK(Aprendizados::PesoDaCarta({}, Id::Guardrails, {}) == P::kBase);
    // Uma vez so, mesmo com uma conexao de cada jeito: o neuronio fecha com a maquina de Turing e com a regressao.
    const Aprendizados::Caderno regressao = Com({Id::Regressao});
    CHECK(Aprendizados::PesoDaCarta(Com({Id::Turing}), Id::Neuronio, {}, &regressao) == P::kBase + P::kFecha);
}

TEST_CASE("Conexoes: a cota limita as vezes por janela") {
    C::Cota cota(3, 5.0f);
    CHECK(cota.Restam(0.0f) == 3);
    CHECK(cota.Gastar(0.0f));
    CHECK(cota.Gastar(1.0f));
    CHECK(cota.Gastar(1.0f));
    CHECK(!cota.Gastar(2.0f));
    CHECK(cota.Restam(4.99f) == 0);
    // A primeira sai da janela aos 5 s.
    CHECK(cota.Restam(5.0f) == 1);
    CHECK(cota.Gastar(5.0f));
    CHECK(!cota.Gastar(5.5f));
    CHECK(cota.Restam(6.0f) == 2);
}

TEST_CASE("Conexoes: os dados de treino nao passam do teto") {
    namespace D = C::DadosDeTreino;
    CHECK(D::Guardar(0, 0) == 0);
    CHECK(D::Guardar(0, 2) == 2);
    CHECK(D::Guardar(2, 8) == D::kTeto);
    CHECK(D::Guardar(D::kTeto, 1) == D::kTeto);
    CHECK(D::Guardar(1, -4) == 1);
}

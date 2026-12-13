//
// As conexoes do Modo Semestre (Documento de design do Buildcraft, secao 3): a lista, quando cada uma
// vale, o sorteio que as oferece e os limites do que fazem.
//

#include "doctest.h"

#include <algorithm>
#include <cstdint>
#include <set>
#include <vector>

#include "../Source/Curso/Aprendizados/Aprendizados.h"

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
    REQUIRE(lista.size() == 2u);
    std::set<std::pair<Id, Id>> pares;
    for (size_t k = 0; k < lista.size(); ++k) {
        const C::Descricao& d = lista[k];
        CAPTURE(d.nome);
        CHECK(static_cast<size_t>(d.id) == k);
        CHECK(&C::Da(d.id) == &d);
        // Duas pecas de materia, de classes diferentes, e na ordem do catalogo.
        CHECK(!Aprendizados::Combos::E(d.a));
        CHECK(!Aprendizados::Combos::E(d.b));
        CHECK(Aprendizados::Da(d.a).tipo != Aprendizados::Da(d.b).tipo);
        CHECK(static_cast<int>(d.a) < static_cast<int>(d.b));
        CHECK(pares.insert({d.a, d.b}).second);
        CHECK(!d.nome.empty());
        CHECK(!d.linha.empty());
        CHECK(!d.conta.empty());
    }
    CHECK(C::Da(Conexao::Desvio).a == Id::Redirecionado);
    CHECK(C::Da(Conexao::Desvio).b == Id::Guardrails);
    CHECK(C::Da(Conexao::DadosDeTreino).a == Id::Rejeita);
    CHECK(C::Da(Conexao::DadosDeTreino).b == Id::Retropropagacao);
    CHECK(C::Peca(Id::Guardrails));
    CHECK(C::Peca(Id::Retropropagacao));
    CHECK(!C::Peca(Id::Snapshot));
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

TEST_CASE("Conexoes: o sorteio oferece uma carta de conexao, e so uma") {
    // Com o 301 e o automato no caderno, as duas pecas da INF 420 fecham conexao.
    const Aprendizados::Caderno c = Com({Id::Redirecionado, Id::Rejeita});
    int comGuardrails = 0;
    int comRetro = 0;
    for (std::uint32_t semente = 0; semente < 60u; ++semente) {
        CAPTURE(semente);
        const std::vector<Id> cartas = Aprendizados::Cartas(c, "INF420", semente);
        REQUIRE(cartas.size() == 3u);
        const bool g = Tem(cartas, Id::Guardrails);
        const bool r = Tem(cartas, Id::Retropropagacao);
        CHECK(g != r);
        comGuardrails += g ? 1 : 0;
        comRetro += r ? 1 : 0;
        // Sem repetir, e na ordem do catalogo.
        CHECK(std::is_sorted(cartas.begin(), cartas.end(),
                             [](const Id x, const Id y) { return static_cast<int>(x) < static_cast<int>(y); }));
        CHECK(std::set<Id>(cartas.begin(), cartas.end()).size() == 3u);
        // A mesma semente, as mesmas cartas.
        CHECK(Aprendizados::Cartas(c, "INF420", semente) == cartas);
    }
    // A carta de conexao e sorteada entre as que fecham: as duas saem.
    CHECK(comGuardrails > 0);
    CHECK(comRetro > 0);

    // So o 301: a grade sai sempre, com uma complementar (o aluno tem campo: a alucinacao) e uma
    // surpresa (tiro ou movimento, que ele nao tem).
    const Aprendizados::Caderno so301 = Com({Id::Redirecionado});
    for (std::uint32_t semente = 0; semente < 40u; ++semente) {
        CAPTURE(semente);
        const std::vector<Id> cartas = Aprendizados::Cartas(so301, "INF420", semente);
        REQUIRE(cartas.size() == 3u);
        CHECK(Tem(cartas, Id::Guardrails));
        CHECK(Tem(cartas, Id::Alucinacao));
        const int surpresas = static_cast<int>(std::count_if(cartas.begin(), cartas.end(), [](const Id id) {
            const Aprendizados::Tipo t = Aprendizados::Da(id).tipo;
            return t == Aprendizados::Tipo::Tiro || t == Aprendizados::Tipo::Movimento;
        }));
        CHECK(surpresas == 1);
    }
}

TEST_CASE("Conexoes: sem conexao a fechar, o sorteio e o de sempre") {
    // O mesmo de antes das conexoes, carta a carta: os ids tirados do Cartas.cpp anterior a elas.
    using V = std::vector<Id>;
    CHECK(Aprendizados::Cartas({}, "INF420", 0u) == V{Id::Agentes, Id::Retropropagacao, Id::Gradiente});
    CHECK(Aprendizados::Cartas({}, "INF420", 1u) == V{Id::Retropropagacao, Id::Gradiente, Id::Alucinacao});
    CHECK(Aprendizados::Cartas({}, "INF420", 3u) == V{Id::Gradiente, Id::Guardrails, Id::Alucinacao});
    CHECK(Aprendizados::Cartas({}, "INF220", 1u) == V{Id::Indice, Id::Rollback, Id::Limit});
    CHECK(Aprendizados::Cartas({}, "INF220", 3u) == V{Id::Rollback, Id::Distinct, Id::Limit});
    // E para quem tem peca que a materia nao fecha.
    CHECK(Aprendizados::Cartas(Com({Id::Snapshot}), "INF420", 7u) == Aprendizados::Cartas({}, "INF420", 7u));
    // Com a peca de uma conexao que a materia nao fecha, tambem.
    for (std::uint32_t semente = 0; semente < 20u; ++semente) {
        CHECK(Aprendizados::Cartas(Com({Id::Guardrails}), "INF220", semente) ==
              Aprendizados::Cartas({}, "INF220", semente));
    }
    // Com tres ou menos faltando, saem todas, conexao ou nao.
    Aprendizados::Caderno c = Com({Id::Redirecionado, Id::Agentes, Id::Gradiente});
    CHECK(Aprendizados::Cartas(c, "INF420", 3u) == std::vector<Id>{Id::Retropropagacao, Id::Guardrails, Id::Alucinacao});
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

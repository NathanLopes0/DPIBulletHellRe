//
// Os aprendizados do Modo Semestre: o catalogo, o caderno, as cartas e as contas de cada poder.
//

#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "../Source/Curso/Aprendizados/Aprendizados.h"
#include "../Source/Curso/Semestre.h"
#include "../Source/Interface/QuadroDoSemestre.h"
#include "../Source/Regras/Raspao.h"

using Aprendizados::Id;

namespace {
    /// Quantos caracteres tem o texto em UTF-8 (os bytes que nao continuam outro).
    size_t Caracteres(const std::string& s) {
        return static_cast<size_t>(std::count_if(s.begin(), s.end(), [](const char c) {
            return (static_cast<unsigned char>(c) & 0xC0u) != 0x80u;
        }));
    }

    /// Se o texto em UTF-8 tem letra grega (U+0380 a U+03FF).
    bool TemLetraGrega(const std::string& s) {
        return std::any_of(s.begin(), s.end(), [](const char c) {
            const auto byte = static_cast<unsigned char>(c);
            return byte == 0xCEu || byte == 0xCFu;
        });
    }

    /// O lugar da carta na materia, pela classe: os de tiro primeiro, o de movimento, os de defesa, os de
    /// campo e o de Ponto Extra.
    int Lugar(const Aprendizados::Tipo tipo) {
        switch (tipo) {
            case Aprendizados::Tipo::Tiro:      return 0;
            case Aprendizados::Tipo::Movimento: return 1;
            case Aprendizados::Tipo::Defesa:    return 2;
            case Aprendizados::Tipo::Campo:     return 3;
            case Aprendizados::Tipo::PontoExtra: return 4;
        }
        return -1;
    }

    /// As cartas de 'materia' para quem nao tem nada, com a semente 'semente'.
    std::vector<Id> CartasDe(const std::string& materia, const std::uint32_t semente) {
        return Aprendizados::Cartas(Aprendizados::Caderno{}, materia, semente);
    }
}

TEST_CASE("Aprendizados: o catalogo tem nome, materia, frase e contas de cada um, ate seis por materia") {
    std::set<std::string> chaves;
    std::map<std::string, std::vector<Id>> porMateria;
    for (const Aprendizados::Descricao& d : Aprendizados::Catalogo()) {
        CAPTURE(d.chave);
        CHECK(chaves.insert(d.chave).second);
        // O combo (S12) e o unico sem materia: ele nao sai em carta.
        CHECK(d.materia.empty() == Aprendizados::Combos::E(d.id));
        if (!Aprendizados::Combos::E(d.id)) porMateria[d.materia].push_back(d.id);
        CHECK(!d.nome.empty());
        // O nome curto cabe na celula da grade do canto da luta (GradeDoSemestre): ate 10 letras.
        CHECK(!d.curto.empty());
        CHECK(Caracteres(d.curto) <= 10u);
        CHECK(!d.linha.empty());
        CHECK(!d.conta.empty());
        CHECK(Aprendizados::Da(d.id).chave == d.chave);
        CHECK(Aprendizados::DaChave(d.chave) == d.id);
        CHECK(!Aprendizados::NomeDoTipo(d.tipo).empty());
    }
    // Cada materia: ate seis, juntos e pela classe - tiro, movimento, defesa, campo, Ponto Extra (D14, D16).
    // A que tem os seis tem as cinco classes: um de cada - e um so de Ponto Extra -, e mais um das outras.
    for (const auto& [materia, ids] : porMateria) {
        CAPTURE(materia);
        CHECK(ids.size() <= 6u);
        CHECK(Aprendizados::DaMateria(materia) == ids);
        CHECK(std::count_if(ids.begin(), ids.end(), [](const Id id) {
                  return Aprendizados::Da(id).tipo == Aprendizados::Tipo::PontoExtra;
              }) == 1);
        std::set<int> classes;
        for (size_t k = 0; k < ids.size(); ++k) {
            classes.insert(Lugar(Aprendizados::Da(ids[k]).tipo));
            if (k > 0) CHECK(Lugar(Aprendizados::Da(ids[k - 1]).tipo) <= Lugar(Aprendizados::Da(ids[k]).tipo));
        }
        if (ids.size() == 6u) CHECK(classes.size() == 5u);
    }
    // As materias inteiras: a INF 420 (passos 6 e 7), e a INF 220, a INF 213 e a INF 250 (passo 8).
    CHECK(Aprendizados::DaMateria("INF420") ==
          std::vector<Id>{Id::Agentes, Id::Retropropagacao, Id::Gradiente, Id::Guardrails, Id::Alucinacao, Id::Reforco});
    CHECK(Aprendizados::DaMateria("INF220") ==
          std::vector<Id>{Id::Select, Id::Indice, Id::Rollback, Id::Distinct, Id::Limit, Id::Trigger});
    CHECK(Aprendizados::DaMateria("INF213") ==
          std::vector<Id>{Id::ArvoreDeBusca, Id::FilaCircular, Id::Lista, Id::Heap, Id::Pilha, Id::VetorDinamico});
    CHECK(Aprendizados::DaMateria("INF250") ==
          std::vector<Id>{Id::Pipeline, Id::Predicao, Id::Overclock, Id::Ecc, Id::Hlt, Id::Dma});
    // A segunda leva das faceis (passo 10).
    CHECK(Aprendizados::DaMateria("INF331") ==
          std::vector<Id>{Id::Turing, Id::Kleene, Id::NaoDeterminismo, Id::Rejeita, Id::EstadoMorto, Id::Bombeamento});
    CHECK(Aprendizados::DaMateria("INF332") ==
          std::vector<Id>{Id::Divisao, Id::Guloso, Id::Amortizada, Id::NRainhas, Id::Particao, Id::Mochila});
    CHECK(Aprendizados::DaMateria("INF321") ==
          std::vector<Id>{Id::Css, Id::Promise, Id::Transition, Id::NaoEncontrado, Id::Redirecionado, Id::LocalStorage});
    // As medias (passo 11).
    CHECK(Aprendizados::DaMateria("INF340") ==
          std::vector<Id>{Id::Preguicosa, Id::Despacho, Id::TryCatch, Id::ColetorDeLixo, Id::Escopo, Id::Sobrecarga});
    CHECK(Aprendizados::DaChave("trycatch") == Id::TryCatch);
    CHECK(Aprendizados::DaChave("404") == Id::NaoEncontrado);
    CHECK(Aprendizados::DaChave("301") == Id::Redirecionado);
    CHECK(Aprendizados::Da(Id::Agentes).tipo == Aprendizados::Tipo::Tiro);
    CHECK(Aprendizados::Da(Id::Retropropagacao).tipo == Aprendizados::Tipo::Tiro);
    CHECK(Aprendizados::Da(Id::Gradiente).tipo == Aprendizados::Tipo::Movimento);
    CHECK(Aprendizados::Da(Id::Guardrails).tipo == Aprendizados::Tipo::Defesa);
    CHECK(Aprendizados::Da(Id::Alucinacao).tipo == Aprendizados::Tipo::Campo);
    CHECK(Aprendizados::Da(Id::Overclock).tipo == Aprendizados::Tipo::Movimento);
    CHECK(Aprendizados::Da(Id::ArvoreDeBusca).tipo == Aprendizados::Tipo::Tiro);
    CHECK(Aprendizados::Da(Id::Snapshot).tipo == Aprendizados::Tipo::Defesa);
    CHECK(Aprendizados::DaMateria("INF110") ==
          std::vector<Id>{Id::Return, Id::Ponteiro, Id::Goto, Id::Breakpoint, Id::ErroDeCompilacao, Id::Acumulador});
    CHECK(Aprendizados::DaChave("erro") == Id::ErroDeCompilacao);
    CHECK(Aprendizados::DaMateria("INF310") ==
          std::vector<Id>{Id::Fork, Id::Rpc, Id::Balanceamento, Id::CondicaoDeCorrida, Id::Semaforo, Id::Produtor});
    CHECK(Aprendizados::DaChave("rpc") == Id::Rpc);
    CHECK(Aprendizados::Da(Id::Semaforo).tipo == Aprendizados::Tipo::Campo);
    CHECK(Aprendizados::DaMateria("INF425") ==
          std::vector<Id>{Id::Regressao, Id::Pca, Id::Outlier, Id::KMedias, Id::Histograma, Id::Bootstrap});
    CHECK(Aprendizados::DaChave("kmedias") == Id::KMedias);
    CHECK(Aprendizados::Da(Id::Pca).tipo == Aprendizados::Tipo::Movimento);
    CHECK(Aprendizados::DaMateria("INF221") ==
          std::vector<Id>{Id::Observer, Id::BalaDePrata, Id::Sprint, Id::Testes, Id::Kanban, Id::EntregaContinua});
    CHECK(Aprendizados::DaChave("prata") == Id::BalaDePrata);
    CHECK(Aprendizados::Da(Id::Testes).tipo == Aprendizados::Tipo::Defesa);
    CHECK(Aprendizados::DaMateria("INF451") ==
          std::vector<Id>{Id::Swap, Id::TrocaDeContexto, Id::Snapshot, Id::Kill9, Id::RoundRobin, Id::Overcommit});
    CHECK(Aprendizados::DaChave("kill9") == Id::Kill9);
    CHECK(Aprendizados::Da(Id::RoundRobin).tipo == Aprendizados::Tipo::Campo);
    CHECK(Aprendizados::DaChave("realloc") == Id::VetorDinamico);
    CHECK(Aprendizados::DaChave("entrega") == Id::EntregaContinua);
    CHECK(Aprendizados::NomeDoTipo(Aprendizados::Tipo::PontoExtra) == "PONTO EXTRA");
    CHECK(Aprendizados::DaMateria("INF491").empty());
    CHECK(!Aprendizados::DaChave("nada").has_value());
}

TEST_CASE("Aprendizados: o caderno aprende cada um uma vez so, e guarda a ordem") {
    Aprendizados::Caderno c;
    CHECK(c.Vazio());
    CHECK_FALSE(c.Tem(Id::Snapshot));
    CHECK(c.Aprender(Id::Snapshot));
    CHECK(c.Aprender(Id::Overclock));
    CHECK_FALSE(c.Aprender(Id::Snapshot));
    CHECK(c.Tem(Id::Snapshot));
    CHECK(c.Tem(Id::Overclock));
    CHECK_FALSE(c.Tem(Id::Agentes));
    CHECK(c.Itens() == std::vector<Id>{Id::Snapshot, Id::Overclock});
}

TEST_CASE("Aprendizados: as cartas sao tres sorteadas entre as da materia, sem as que o aluno ja tem") {
    // Materias com os seis: a INF 420 (passos 6 e 7), a primeira leva das faceis (passo 8) e as dificeis
    // (passo 12), cada uma com o de Ponto Extra.
    const std::vector<std::string> materias{"INF420", "INF220", "INF213", "INF250", "INF425", "INF221", "INF451"};
    for (const std::string& materia : materias) {
        CAPTURE(materia);
        const std::vector<Id> daMateria = Aprendizados::DaMateria(materia);
        REQUIRE(daMateria.size() == 6u);
        std::map<Id, int> vezes;
        std::set<std::vector<Id>> trincas;
        for (std::uint32_t semente = 0; semente < 300u; ++semente) {
            CAPTURE(semente);
            const std::vector<Id> cartas = CartasDe(materia, semente);
            // Tres, diferentes, da materia, e na ordem do catalogo.
            REQUIRE(cartas.size() == static_cast<size_t>(Aprendizados::kCartas));
            for (size_t k = 0; k < cartas.size(); ++k) {
                const auto onde = std::find(daMateria.begin(), daMateria.end(), cartas[k]);
                REQUIRE(onde != daMateria.end());
                if (k > 0) CHECK(std::find(daMateria.begin(), daMateria.end(), cartas[k - 1]) < onde);
                ++vezes[cartas[k]];
            }
            // A mesma semente, as mesmas cartas.
            CHECK(CartasDe(materia, semente) == cartas);
            trincas.insert(cartas);
        }
        // Todas as vinte trincas saem, e cada um dos seis sai mais ou menos metade das vezes.
        CHECK(trincas.size() == 20u);
        for (const Id id : daMateria) {
            CAPTURE(Aprendizados::Da(id).chave);
            CHECK(vezes[id] >= 115);
            CHECK(vezes[id] <= 185);
        }
    }

    // Com tres ou menos, saem todos, e a semente nao muda nada.
    for (const std::uint32_t semente : {0u, 7u, 123456u}) {
        // Materia sem aprendizado ainda: nenhuma carta, e a escolha e pulada.
        CHECK(CartasDe("INF491", semente).empty());
        CHECK(CartasDe("", semente).empty());
        Aprendizados::Caderno c;
        c.Aprender(Id::Guardrails);
        c.Aprender(Id::Retropropagacao);
        c.Aprender(Id::Reforco);
        CHECK(Aprendizados::Cartas(c, "INF420", semente) == std::vector<Id>{Id::Agentes, Id::Gradiente, Id::Alucinacao});
        // O que o aluno ja tem nao volta.
        c.Aprender(Id::Agentes);
        CHECK(Aprendizados::Cartas(c, "INF420", semente) == std::vector<Id>{Id::Gradiente, Id::Alucinacao});
        c.Aprender(Id::Gradiente);
        c.Aprender(Id::Alucinacao);
        CHECK(Aprendizados::Cartas(c, "INF420", semente).empty());
    }
    // Com quatro faltando, o sorteio e entre os quatro.
    Aprendizados::Caderno c;
    c.Aprender(Id::Alucinacao);
    c.Aprender(Id::Reforco);
    for (std::uint32_t semente = 0; semente < 40u; ++semente) {
        const std::vector<Id> cartas = Aprendizados::Cartas(c, "INF420", semente);
        CHECK(cartas.size() == 3u);
        CHECK(std::find(cartas.begin(), cartas.end(), Id::Alucinacao) == cartas.end());
    }
}

TEST_CASE("Aprendizados: o ritmo age de tempos em tempos, e a barra enche e esvazia") {
    const Aprendizados::Ritmo r{3.0f, 12.0f, 6.0f};
    CHECK(r.Vezes(0.0f) == 0);
    CHECK(r.Vezes(2.99f) == 0);
    CHECK(r.Vezes(3.0f) == 1);
    CHECK(r.Vezes(14.9f) == 1);
    CHECK(r.Vezes(15.0f) == 2);
    CHECK(r.Comeco(0) == doctest::Approx(3.0f));
    CHECK(r.Comeco(2) == doctest::Approx(27.0f));
    CHECK_FALSE(r.Agindo(2.0f));
    CHECK(r.Agindo(3.0f));
    CHECK(r.Agindo(8.9f));
    CHECK_FALSE(r.Agindo(9.1f));
    CHECK(r.Agindo(15.5f));

    // Antes da primeira, enchendo desde o comeco da luta.
    CHECK_FALSE(r.EmT(0.0f).agindo);
    CHECK(r.EmT(0.0f).cheia == doctest::Approx(0.0f));
    CHECK(r.EmT(1.5f).cheia == doctest::Approx(0.5f));
    // Agindo: acesa, esvaziando com a vez.
    CHECK(r.EmT(3.0f).agindo);
    CHECK(r.EmT(3.0f).cheia == doctest::Approx(1.0f));
    CHECK(r.EmT(6.0f).cheia == doctest::Approx(0.5f));
    // Depois: vazia no fim da vez, cheia de novo na proxima.
    CHECK_FALSE(r.EmT(9.0f).agindo);
    CHECK(r.EmT(9.0f).cheia == doctest::Approx(0.0f));
    CHECK(r.EmT(12.0f).cheia == doctest::Approx(0.5f));
    CHECK(r.EmT(14.99f).cheia == doctest::Approx(1.0f).epsilon(0.01));
    // A barra anda sem saltos: de um quadro para o outro, muda pouco.
    float antes = r.EmT(0.0f).cheia;
    for (float t = 0.016f; t < 40.0f; t += 0.016f) {
        const float agora = r.EmT(t).cheia;
        CHECK(std::fabs(agora - antes) < 0.05f);
        antes = agora;
    }
    // Enchendo: vazia antes, cheia depois, e o meio no meio.
    CHECK(Aprendizados::Enchendo(2.0f, 4.0f, 1.0f).cheia == doctest::Approx(0.0f));
    CHECK(Aprendizados::Enchendo(2.0f, 4.0f, 3.0f).cheia == doctest::Approx(0.5f));
    CHECK(Aprendizados::Enchendo(2.0f, 4.0f, 9.0f).cheia == doctest::Approx(1.0f));
    CHECK_FALSE(Aprendizados::Enchendo(2.0f, 4.0f, 3.0f).agindo);
}

TEST_CASE("Aprendizados: as alavancas dos combos pulam e adiantam o relogio do poder ate a vez") {
    // Todos os ritmos do catalogo, e os dos combos.
    const std::vector<Aprendizados::Ritmo> ritmos{
        Aprendizados::Agentes::kRitmo,   Aprendizados::Gradiente::kRitmo,  Aprendizados::Guardrails::kRitmo,
        Aprendizados::Alucinacao::kRitmo,
        Aprendizados::Rollback::kRitmo,  Aprendizados::Distinct::kRitmo,   Aprendizados::Limit::kRitmo,
        Aprendizados::FilaCircular::kRitmo, Aprendizados::Hlt::kRitmo,     Aprendizados::Compilacao::kRitmo,
        Aprendizados::Interrupcao::kRitmo, Aprendizados::NaoDeterminismo::kRitmo, Aprendizados::Rejeita::kRitmo,
        Aprendizados::NRainhas::kRitmo,  Aprendizados::Particao::kRitmo,
        Aprendizados::NaoEncontrado::kRitmo, Aprendizados::Redirecionado::kRitmo, Aprendizados::TryCatch::kRitmo,
        Aprendizados::ColetorDeLixo::kRitmo, Aprendizados::Escopo::kRitmo};
    for (size_t k = 0; k < ritmos.size(); ++k) {
        const Aprendizados::Ritmo& r = ritmos[k];
        CAPTURE(k);
        for (float t = 0.0f; t < 120.0f; t += 0.0137f) {
            CAPTURE(t);
            const float pulado = r.Pular(t);
            if (r.Agindo(t)) {
                // Agindo, nada muda.
                CHECK(pulado == t);
                CHECK(r.Adiantar(t, 0.5f) == t);
                continue;
            }
            // Agir agora: a vez seguinte comeca ja - conta mais uma, e age -, e nada passa do comeco dela.
            CHECK(r.Vezes(pulado) == r.Vezes(t) + 1);
            CHECK(r.Agindo(pulado));
            CHECK(pulado >= t);
            CHECK(pulado == doctest::Approx(r.Comeco(r.Vezes(t))).epsilon(1e-5));
            // Encher: a barra sobe a fracao pedida, ou enche e ele age.
            const float meio = r.Adiantar(t, 0.5f);
            CHECK(meio >= t);
            CHECK(meio <= pulado);
            if (meio < pulado) {
                CHECK(r.Vezes(meio) == r.Vezes(t));
                CHECK(r.EmT(meio).cheia == doctest::Approx(r.EmT(t).cheia + 0.5f).epsilon(1e-3));
            } else {
                CHECK(r.EmT(t).cheia >= 0.5f - 1e-3f);
            }
            CHECK(r.Adiantar(t, 0.0f) == t);
            CHECK(r.Adiantar(t, 1.0f) == pulado);
        }
    }
}

TEST_CASE("Aprendizados: a INF 331 - a fita de Turing, a palavra de Kleene, o espelho e a leitura do automato") {
    namespace T = Aprendizados::Turing;
    // A cabeca vai de ponta a ponta e volta, sem repetir as pontas, uma casa por passo.
    std::vector<int> casas;
    for (int p = 0; p <= T::kPassosPorVolta; ++p) casas.push_back(T::Cabeca(p));
    CHECK(casas == std::vector<int>{0, 1, 2, 3, 4, 5, 6, 7, 6, 5, 4, 3, 2, 1, 0});
    for (int p = 0; p < 100; ++p) CHECK(std::abs(T::Cabeca(p + 1) - T::Cabeca(p)) == 1);
    // O castor ocupado: um 1 a mais por volta; cheia, a fita e apagada e recomeca.
    CHECK(T::Uns(0) == 1);
    CHECK(T::Uns(T::kCasas - 1) == T::kCasas);
    CHECK(T::Uns(T::kCasas) == 1);
    // Os 1 se escrevem do meio para as pontas, a esquerda antes; um escrito fica ate apagar.
    for (int uns = 0; uns <= T::kCasas; ++uns) {
        CAPTURE(uns);
        int conta = 0;
        for (int c = 0; c < T::kCasas; ++c) {
            conta += T::Um(c, uns) ? 1 : 0;
            if (uns > 0 && uns < T::kCasas && T::Um(c, uns)) CHECK(T::Um(c, uns + 1));
        }
        CHECK(conta == uns);
    }
    CHECK(T::Um(3, 1));
    CHECK_FALSE(T::Um(4, 1));
    CHECK(T::Um(4, 2));
    CHECK(T::Um(0, T::kCasas - 1));
    CHECK_FALSE(T::Um(T::kCasas - 1, T::kCasas - 1));
    CHECK(T::Um(0, T::kCasas));
    CHECK_FALSE(T::Um(-1, T::kCasas));
    CHECK_FALSE(T::Um(T::kCasas, T::kCasas));
    CHECK(T::Estado(0) == 0);
    CHECK(T::Estado(T::kPassosPorVolta) == 1);

    namespace K = Aprendizados::Kleene;
    // As oito direcoes, e parado abaixo de kParado (o y cresce para baixo).
    CHECK(K::Direcao(Vector2(0.0f, 0.0f)) == 0);
    CHECK(K::Direcao(Vector2(K::kParado * 0.5f, 0.0f)) == 0);
    CHECK(K::Direcao(Vector2(100.0f, 0.0f)) == 1);
    CHECK(K::Direcao(Vector2(100.0f, 20.0f)) == 1);
    CHECK(K::Direcao(Vector2(100.0f, 100.0f)) == 2);
    CHECK(K::Direcao(Vector2(0.0f, 100.0f)) == 3);
    CHECK(K::Direcao(Vector2(-100.0f, 0.0f)) == 5);
    CHECK(K::Direcao(Vector2(0.0f, -100.0f)) == 7);
    // A palavra cresce uma letra a cada kLetra para o mesmo lado, e arranca com kParaArrancar.
    K::Palavra p = K::Ler(K::Palavra{}, 1, 0.016f);
    CHECK(p.letras == 0);
    float t = 0.0f;
    while (t < K::kLetra * static_cast<float>(K::kParaArrancar) - 0.05f) {
        p = K::Ler(p, 1, 0.016f);
        t += 0.016f;
    }
    CHECK(p.letras == K::kParaArrancar - 1);
    CHECK_FALSE(K::Arranca(p));
    for (int k = 0; k < 10; ++k) p = K::Ler(p, 1, 0.016f);
    CHECK(K::Arranca(p));
    for (int k = 0; k < 1000; ++k) p = K::Ler(p, 1, 0.016f);
    CHECK(p.letras == K::kMaximo);
    // Virar ou parar por kTolerancia zera, e a palavra nova e do lado novo; menos que isso, ela segue.
    p = K::Ler(p, 2, 0.016f);
    CHECK(p.letras == K::kMaximo);
    CHECK(p.direcao == 1);
    p = K::Ler(p, 1, 0.016f);
    CHECK(p.fora == 0.0f);
    p = K::Ler(p, 2, K::kTolerancia * 0.6f);
    CHECK(p.letras == K::kMaximo);
    p = K::Ler(p, 2, K::kTolerancia * 0.6f);
    CHECK(p.letras == 0);
    CHECK(p.direcao == 2);
    CHECK_FALSE(K::Arranca(p));
    CHECK(K::Ler(K::Palavra{1, 5, 0.0f}, 0, 0.016f).letras == 5);
    p = K::Ler(K::Palavra{1, 5, 0.0f}, 0, K::kTolerancia);
    CHECK(p.letras == 0);
    CHECK(p.direcao == 0);
    // Andando aos trancos para o mesmo lado (um quadro sim, outro nao), a palavra cresce no tempo
    // de sempre.
    K::Palavra trancos;
    for (int k = 0; k < 200; ++k) trancos = K::Ler(trancos, k % 2 == 0 ? 3 : 0, 0.016f);
    CHECK(trancos.direcao == 3);
    CHECK(trancos.letras == static_cast<int>(199 * 0.016f / K::kLetra));
    // Um passo grande conta as letras dele.
    CHECK(K::Ler(K::Palavra{1, 0, 0.0f}, 1, K::kLetra * 3.5f).letras == 3);

    namespace N = Aprendizados::NaoDeterminismo;
    const Vector2 espelho = N::Espelho(Vector2(100.0f, 500.0f), 50.0f, 850.0f);
    CHECK(espelho.x == doctest::Approx(800.0f));
    CHECK(espelho.y == doctest::Approx(500.0f));
    CHECK(N::Espelho(espelho, 50.0f, 850.0f).x == doctest::Approx(100.0f));
    CHECK(N::Espelho(Vector2(450.0f, 300.0f), 50.0f, 850.0f).x == doctest::Approx(450.0f));

    namespace J = Aprendizados::Rejeita;
    const Vector2 aluno(400.0f, 600.0f);
    const std::vector<Vector2> tiros{Vector2(400.0f, 600.0f - J::kAlcance - 1.0f), Vector2(420.0f, 590.0f),
                                     Vector2(400.0f, 600.0f - J::kAlcance + 1.0f), Vector2(300.0f, 600.0f)};
    CHECK(J::Lidos(aluno, tiros) == std::vector<std::size_t>{1, 3, 2});
    std::vector<Vector2> muitos;
    for (int k = 0; k < 20; ++k) muitos.push_back(Vector2(400.0f + static_cast<float>(k), 600.0f));
    const std::vector<std::size_t> lidos = J::Lidos(aluno, muitos);
    CHECK(lidos.size() == static_cast<std::size_t>(J::kMaximo));
    CHECK(lidos.front() == 0u);
    CHECK(J::Lidos(aluno, {}).empty());
}

TEST_CASE("Aprendizados: a INF 332 - a divisao, o guloso, a conta amortizada, as rainhas e o pivo") {
    namespace D = Aprendizados::Divisao;
    // Uma em cada quatro: a quarta, a oitava...
    CHECK_FALSE(D::SeDivide(0));
    CHECK_FALSE(D::SeDivide(2));
    CHECK(D::SeDivide(3));
    CHECK(D::SeDivide(7));
    CHECK_FALSE(D::SeDivide(-1));
    // As filhas abrem para os dois lados, do mesmo tanto, e seguem para cima.
    const auto [a, b] = D::Filhas(Vector2(0.0f, -1.0f));
    CHECK(a.Length() == doctest::Approx(1.0f));
    CHECK(b.Length() == doctest::Approx(1.0f));
    CHECK(a.x == doctest::Approx(-b.x));
    CHECK(a.y == doctest::Approx(b.y));
    CHECK(a.y < -0.9f);
    CHECK(std::fabs(a.x) == doctest::Approx(std::sin(D::kAbertura)));

    namespace G = Aprendizados::Guloso;
    CHECK(G::Gulosa(2));
    CHECK_FALSE(G::Gulosa(3));
    CHECK(G::Gulosa(5));
    // O mais perto dela, ate kVista; sem nenhum, -1.
    const std::vector<Vector2> derrubaveis{Vector2(0.0f, -200.0f), Vector2(50.0f, -60.0f), Vector2(0.0f, 300.0f)};
    CHECK(G::Alvo(Vector2(0.0f, 0.0f), derrubaveis) == 1);
    CHECK(G::Alvo(Vector2(0.0f, -190.0f), derrubaveis) == 0);
    CHECK(G::Alvo(Vector2(1000.0f, 0.0f), derrubaveis) == -1);
    CHECK(G::Alvo(Vector2(0.0f, 0.0f), {}) == -1);

    namespace A = Aprendizados::Amortizada;
    // Parado, uma moeda a cada kJuntar, ate kMoedas.
    A::Conta c;
    for (int k = 0; k < 100; ++k) c = A::Passar(c, false, 0.016f);
    CHECK(c.moedas == static_cast<int>(100 * 0.016f / A::kJuntar));
    for (int k = 0; k < 1000; ++k) c = A::Passar(c, false, 0.016f);
    CHECK(c.moedas == A::kMoedas);
    CHECK_FALSE(A::Corre(c));
    // Andando, cada moeda paga kPorMoeda de corrida; parar nao perde a que se gasta.
    c = A::Passar(c, true, 0.1f);
    CHECK(A::Corre(c));
    CHECK(c.moedas == A::kMoedas - 1);
    c = A::Passar(c, false, 0.1f);
    CHECK(c.gastando == doctest::Approx(A::kPorMoeda - 0.1f));
    float correu = 0.1f;
    while (A::Corre(A::Passar(c, true, 0.01f)) || c.moedas > 0) {
        c = A::Passar(c, true, 0.01f);
        correu += 0.01f;
        REQUIRE(correu < 10.0f);
    }
    // Quatro moedas pagam quatro vezes kPorMoeda de corrida (o quadro em que cada uma acaba nao corre).
    CHECK(correu == doctest::Approx(static_cast<float>(A::kMoedas) * A::kPorMoeda).epsilon(0.05));
    CHECK(c.moedas == 0);

    namespace R = Aprendizados::NRainhas;
    // As duas solucoes das quatro rainhas: nenhuma ataca outra, e elas se alternam.
    CHECK_FALSE(R::SeAtacam(R::Solucao(0)));
    CHECK_FALSE(R::SeAtacam(R::Solucao(1)));
    CHECK(R::Solucao(0) != R::Solucao(1));
    CHECK(R::Solucao(2) == R::Solucao(0));
    CHECK(R::SeAtacam(R::Tabuleiro{0, 1, 2, 3}));
    CHECK(R::SeAtacam(R::Tabuleiro{1, 1, 3, 0}));
    // Na mira: a linha, a coluna e as diagonais da rainha; fora do tabuleiro, nada.
    const R::Tabuleiro t{1, 3, 0, 2};
    const float meia = R::kCasa / 2.0f;
    CHECK(R::NaMira(t, Vector2(1 * R::kCasa + meia, 3 * R::kCasa + 5.0f), 4.0f));   // a coluna da rainha da linha 0
    CHECK(R::NaMira(t, Vector2(5.0f, meia), 4.0f));                                // a linha 0
    CHECK(R::NaMira(t, Vector2(2 * R::kCasa + meia, 1 * R::kCasa + meia), 4.0f));  // a diagonal da rainha (0, 1)
    CHECK_FALSE(R::NaMira(t, Vector2(8.0f, 10.0f), 2.0f));
    CHECK(R::NaMira(t, Vector2(6.0f, R::kCasa + 6.0f), 2.0f));   // a diagonal da rainha (3, 2)
    CHECK_FALSE(R::NaMira(t, Vector2(-1.0f, meia), 4.0f));
    CHECK_FALSE(R::NaMira(t, Vector2(meia, 4 * R::kCasa + 1.0f), 4.0f));

    namespace P = Aprendizados::Particao;
    // Na faixa e no corredor, desliza para o seu lado ate a borda; fora, fica.
    CHECK(P::Desliza(110.0f, 100.0f, 100.0f, 0.01f) == doctest::Approx(110.0f + P::kDesliza * 0.01f));
    CHECK(P::Desliza(90.0f, 100.0f, 100.0f, 0.01f) == doctest::Approx(90.0f - P::kDesliza * 0.01f));
    CHECK(P::Desliza(100.0f, 100.0f, 100.0f, 0.01f) < 100.0f);
    CHECK(P::Desliza(110.0f, 100.0f, 100.0f, 10.0f) == doctest::Approx(100.0f + P::kCorredor));
    CHECK(P::Desliza(100.0f + P::kCorredor + 1.0f, 100.0f, 100.0f, 0.01f) == 100.0f + P::kCorredor + 1.0f);
    CHECK(P::Desliza(110.0f, P::kFaixa + 1.0f, 100.0f, 0.01f) == 110.0f);
    CHECK(P::Desliza(110.0f, -1.0f, 100.0f, 0.01f) == 110.0f);
}

TEST_CASE("Aprendizados: a INF 321 - o @media, a volta, a promessa, a meia-volta e o 301") {
    namespace S = Aprendizados::Css;
    using M = S::Media;
    CHECK(S::DoMomento(false, false) == M::Parado);
    CHECK(S::DoMomento(true, false) == M::Andando);
    CHECK(S::DoMomento(true, true) == M::Foco);
    CHECK(S::DoMomento(false, true) == M::Foco);
    CHECK(std::string(S::Regra(M::Parado)) == "{ display: grid }");
    CHECK(std::string(S::Regra(M::Foco)) == "{ width: 200% }");
    CHECK(S::Estiliza(3));
    CHECK_FALSE(S::Estiliza(4));
    // A volta sai de cima, passa pela direita (sentido do relogio, com o y para baixo) e volta.
    CHECK(S::NaVolta(0.0f).y == doctest::Approx(-S::kGiro));
    CHECK(S::NaVolta(S::kVolta / 4.0f).x == doctest::Approx(S::kGiro));
    CHECK(S::NaVolta(S::kVolta).y == doctest::Approx(-S::kGiro));
    CHECK(S::NaVolta(S::kVolta * 2.0f).y == doctest::Approx(-S::kGiro));
    for (float u = 0.0f; u <= S::kVolta; u += 0.01f) CHECK(S::NaVolta(u).Length() == doctest::Approx(S::kGiro));

    namespace P = Aprendizados::Promise;
    CHECK(P::Promete(3));
    CHECK(P::Promete(7));
    CHECK_FALSE(P::Promete(0));
    CHECK_FALSE(P::Promete(-1));
    // Voa, fica pendente e resolve: cada fase no seu tempo, sem buraco entre elas.
    using F = P::Fase;
    CHECK(P::EmQue(0.0f) == F::Voando);
    CHECK(P::EmQue(P::kVoo - 0.001f) == F::Voando);
    CHECK(P::EmQue(P::kVoo) == F::Pendente);
    CHECK(P::EmQue(P::kVoo + P::kPendente - 0.001f) == F::Pendente);
    CHECK(P::EmQue(P::kVoo + P::kPendente) == F::Resolvida);
    CHECK(P::EmQue(10.0f) == F::Resolvida);

    namespace T = Aprendizados::Transition;
    // De 1 (direita) para 5 (esquerda) e meia-volta; 4 e 6 tambem (135 graus); 3 e 7 nao (90).
    CHECK(T::MeiaVolta(1, 5));
    CHECK(T::MeiaVolta(1, 4));
    CHECK(T::MeiaVolta(1, 6));
    CHECK(T::MeiaVolta(8, 4));
    CHECK_FALSE(T::MeiaVolta(1, 3));
    CHECK_FALSE(T::MeiaVolta(1, 7));
    CHECK_FALSE(T::MeiaVolta(1, 1));
    CHECK_FALSE(T::MeiaVolta(0, 5));
    CHECK_FALSE(T::MeiaVolta(5, 0));
    // So a de quem vinha correndo vira impulso: os toques curtos, de um lado para o outro, nao.
    constexpr float kQuadro = 0.016f;
    const auto correr = [&](T::Rumo& rumo, const int direcao, const float tempo) {
        int valeram = 0;
        for (float t = 0.0f; t < tempo; t += kQuadro) valeram += rumo.Andar(kQuadro, direcao) ? 1 : 0;
        return valeram;
    };
    T::Rumo rumo;
    CHECK(correr(rumo, 1, T::kCorrida + 0.05f) == 0);
    CHECK(correr(rumo, 5, T::kCorrida * 0.5f) == 1);
    CHECK(correr(rumo, 1, T::kCorrida * 0.5f) == 0);
    CHECK(correr(rumo, 5, T::kCorrida * 0.5f) == 0);
    // A curva aberta e a mesma corrida: andar para cima e depois para o lado nao recomeca a conta.
    CHECK(correr(rumo, 7, T::kCorrida) == 0);
    CHECK(correr(rumo, 1, kQuadro) == 0);
    CHECK(correr(rumo, 5, kQuadro) == 1);
    // Parar um instante nao perde a corrida; parar de vez, sim: comecar a andar nao e virar.
    CHECK(correr(rumo, 5, T::kCorrida + 0.05f) == 0);
    CHECK(correr(rumo, 0, T::kEsquece * 0.5f) == 0);
    CHECK(correr(rumo, 1, kQuadro) == 1);
    CHECK(correr(rumo, 1, T::kCorrida + 0.05f) == 0);
    CHECK(correr(rumo, 0, T::kEsquece + 0.05f) == 0);
    CHECK(correr(rumo, 5, T::kCorrida * 0.5f) == 0);
    CHECK(correr(rumo, 1, kQuadro) == 0);

    namespace R = Aprendizados::Redirecionado;
    // O tiro que desce volta para cima, do outro lado, com a mesma rapidez.
    const Vector2 v = R::Volta(Vector2(100.0f, 300.0f));
    CHECK(v.Length() == doctest::Approx(Vector2(100.0f, 300.0f).Length()));
    CHECK(v.y < 0.0f);
    CHECK(v.x < 0.0f);
    // O de lado sobe pelo menos 30 graus; o parado sobe devagar; o que ja sobe segue subindo.
    const Vector2 deLado = R::Volta(Vector2(400.0f, 0.0f));
    CHECK(deLado.y <= -0.5f * 400.0f + 0.01f);
    CHECK(deLado.x < 0.0f);
    CHECK(deLado.Length() == doctest::Approx(400.0f));
    CHECK(R::Volta(Vector2(0.0f, 0.0f)).y == doctest::Approx(-R::kParado));
    CHECK(R::Volta(Vector2(0.0f, -200.0f)).y < 0.0f);
}

TEST_CASE("Aprendizados: a INF 340 - o thunk, o despacho, o leque do finally, o mark e o bloco do escopo") {
    namespace P = Aprendizados::Preguicosa;
    // A quarta de cada quatro do gatilho nao e avaliada.
    CHECK_FALSE(P::Adia(0));
    CHECK_FALSE(P::Adia(2));
    CHECK(P::Adia(3));
    CHECK(P::Adia(7));
    CHECK_FALSE(P::Adia(-1));
    // Cabem quatro: o que chega a mais forca o mais velho; com lugar, nenhum.
    CHECK(P::Forcados(0, 1) == 0);
    CHECK(P::Forcados(3, 1) == 0);
    CHECK(P::Forcados(4, 1) == 1);
    CHECK(P::Forcados(4, 2) == 2);
    CHECK(P::Forcados(3, 3) == 2);
    CHECK(P::Forcados(2, 0) == 0);
    // O professor passa em cima: a coluna dele (o centro, mais ou menos o raio) cruza a do thunk.
    CHECK(P::PassaEmCima(300.0f, 300.0f, 40.0f));
    CHECK(P::PassaEmCima(300.0f, 339.0f, 40.0f));
    CHECK(P::PassaEmCima(300.0f, 261.0f, 40.0f));
    CHECK_FALSE(P::PassaEmCima(300.0f, 341.0f, 40.0f));
    CHECK_FALSE(P::PassaEmCima(300.0f, 259.0f, 40.0f));
    // Forcado so quando o professor chega na coluna: nascido com ele em cima, espera ele sair.
    CHECK(P::Forca(true, true));
    CHECK_FALSE(P::Forca(false, true));
    CHECK_FALSE(P::Forca(true, false));
    CHECK_FALSE(P::Forca(false, false));
    // A rajada: tres, unitarias, para cima, num leque simetrico da esquerda para a direita.
    for (int k = 0; k < P::kRajada; ++k) {
        CAPTURE(k);
        CHECK(P::Rumo(k).Length() == doctest::Approx(1.0f));
        CHECK(P::Rumo(k).y < -0.9f);
    }
    CHECK(P::Rumo(0).x < 0.0f);
    CHECK(P::Rumo(1).x == doctest::Approx(0.0f));
    CHECK(P::Rumo(2).x == doctest::Approx(-P::Rumo(0).x));
    CHECK(std::atan2(P::Rumo(2).x, -P::Rumo(2).y) * 180.0f / Math::Pi == doctest::Approx(P::kEntreAsDaRajada));

    namespace D = Aprendizados::Despacho;
    const Vector2 aluno(600.0f, 700.0f);
    CHECK_FALSE(D::Perto(aluno, {}));
    CHECK(D::Perto(aluno, {Vector2(600.0f, 611.0f)}));
    // A borda conta.
    CHECK(D::Perto(aluno, {Vector2(0.0f, 0.0f), Vector2(690.0f, 700.0f)}));
    CHECK_FALSE(D::Perto(aluno, {Vector2(600.0f, 609.0f), Vector2(691.0f, 700.0f)}));
    // Nunca trocou: pode. Com pressa e esperando, nao; depois da espera, pode de novo.
    CHECK(D::Pode(0.0f, -1.0f));
    CHECK_FALSE(D::Pode(10.0f, 10.0f));
    CHECK_FALSE(D::Pode(10.0f + D::kPressa + D::kEspera - 0.01f, 10.0f));
    CHECK(D::Pode(10.0f + D::kPressa + D::kEspera, 10.0f));
    // A barra: cheia sem nunca ter trocado; acesa com pressa, esvaziando; esperando, enchendo.
    CHECK_FALSE(D::EmT(0.0f, -1.0f).agindo);
    CHECK(D::EmT(0.0f, -1.0f).cheia == doctest::Approx(1.0f));
    CHECK(D::EmT(10.0f, 10.0f).agindo);
    CHECK(D::EmT(10.0f, 10.0f).cheia == doctest::Approx(1.0f));
    CHECK(D::EmT(10.0f + D::kPressa / 2.0f, 10.0f).cheia == doctest::Approx(0.5f));
    CHECK_FALSE(D::EmT(10.0f + D::kPressa, 10.0f).agindo);
    CHECK(D::EmT(10.0f + D::kPressa, 10.0f).cheia == doctest::Approx(0.0f));
    CHECK(D::EmT(10.0f + D::kPressa + D::kEspera / 2.0f, 10.0f).cheia == doctest::Approx(0.5f));
    CHECK(D::EmT(10.0f + D::kPressa + D::kEspera, 10.0f).cheia == doctest::Approx(1.0f));

    namespace TC = Aprendizados::TryCatch;
    // O leque do finally: cinco, unitarias, para cima, simetricas, da esquerda para a direita.
    for (int k = 0; k < TC::kDuvidas; ++k) {
        CAPTURE(k);
        CHECK(TC::Rumo(k).Length() == doctest::Approx(1.0f));
        CHECK(TC::Rumo(k).y < 0.0f);
        CHECK(TC::Rumo(k).x == doctest::Approx(-TC::Rumo(TC::kDuvidas - 1 - k).x));
        if (k > 0) CHECK(TC::Rumo(k - 1).x < TC::Rumo(k).x);
    }
    CHECK(TC::Rumo(2).x == doctest::Approx(0.0f));
    CHECK(std::atan2(TC::Rumo(4).x, -TC::Rumo(4).y) * 180.0f / Math::Pi == doctest::Approx(2.0f * TC::kEntreAsDoLeque));

    namespace G = Aprendizados::ColetorDeLixo;
    CHECK(G::Marcados({}).empty());
    // Um terco, arredondado para cima: de um so, ele; de dois, o mais velho.
    CHECK(G::Marcados({0.5f}) == std::vector<std::size_t>{0});
    CHECK(G::Marcados({0.5f, 2.0f}) == std::vector<std::size_t>{1});
    // De seis, os dois mais velhos, do mais velho ao mais novo.
    CHECK(G::Marcados({1.0f, 4.0f, 0.2f, 3.0f, 2.5f, 0.1f}) == std::vector<std::size_t>{1, 3});
    // De sete, tres; no empate, o de indice menor antes.
    CHECK(G::Marcados({2.0f, 1.0f, 2.0f, 0.5f, 2.0f, 0.1f, 0.3f}) == std::vector<std::size_t>{0, 2, 4});
    CHECK(G::Marcados(std::vector<float>(30, 1.0f)).size() == 10u);

    namespace E = Aprendizados::Escopo;
    const Vector2 professor(600.0f, 120.0f);
    CHECK(E::Dentro(professor, professor));
    // A borda e dentro; um pixel alem, fora, de cada lado.
    CHECK(E::Dentro(professor, professor + Vector2(E::kLargura / 2.0f, E::kAltura / 2.0f)));
    CHECK(E::Dentro(professor, professor - Vector2(E::kLargura / 2.0f, E::kAltura / 2.0f)));
    CHECK_FALSE(E::Dentro(professor, professor + Vector2(E::kLargura / 2.0f + 1.0f, 0.0f)));
    CHECK_FALSE(E::Dentro(professor, professor - Vector2(E::kLargura / 2.0f + 1.0f, 0.0f)));
    CHECK_FALSE(E::Dentro(professor, professor + Vector2(0.0f, E::kAltura / 2.0f + 1.0f)));
    CHECK_FALSE(E::Dentro(professor, professor - Vector2(0.0f, E::kAltura / 2.0f + 1.0f)));
}

TEST_CASE("Aprendizados: a INF 110 - a chamada e o retorno, o ponteiro, o goto, o breakpoint e o erro") {
    namespace R = Aprendizados::Return;
    // A sexta de cada seis do gatilho e uma chamada.
    CHECK_FALSE(R::Chama(0));
    CHECK_FALSE(R::Chama(4));
    CHECK(R::Chama(5));
    CHECK(R::Chama(11));
    CHECK_FALSE(R::Chama(-1));
    // Cada chamada seguida e mais rapida, ate o teto.
    CHECK(R::Rapidez(1) == doctest::Approx(R::kRapidez));
    CHECK(R::Rapidez(0) == doctest::Approx(R::kRapidez));
    CHECK(R::Rapidez(2) > R::Rapidez(1));
    CHECK(R::Rapidez(3) > R::Rapidez(2));
    CHECK(R::Rapidez(1000) == doctest::Approx(R::kTeto));
    // O retorno cai ate o meio e para la; o que ja esta abaixo sobe ate ele.
    CHECK(R::Queda(Vector2(300.0f, 100.0f), 400.0f, 0.0f).y == doctest::Approx(100.0f));
    CHECK(R::Queda(Vector2(300.0f, 100.0f), 400.0f, 0.5f).y == doctest::Approx(100.0f + 0.5f * R::kQueda));
    CHECK(R::Queda(Vector2(300.0f, 100.0f), 400.0f, 10.0f).y == doctest::Approx(400.0f));
    CHECK(R::Queda(Vector2(300.0f, 100.0f), 400.0f, 10.0f).x == doctest::Approx(300.0f));
    CHECK(R::Queda(Vector2(300.0f, 500.0f), 400.0f, 10.0f).y == doctest::Approx(400.0f));

    namespace P = Aprendizados::Ponteiro;
    CHECK_FALSE(P::Aponta(3));
    CHECK(P::Aponta(4));
    CHECK(P::Aponta(9));
    // Vira para o professor no maximo kGiro por segundo, sem perder a rapidez.
    const Vector2 sobe(0.0f, -1000.0f);
    const Vector2 virada = P::Virar(sobe, Vector2(1.0f, 0.0f), 0.1f);
    CHECK(virada.Length() == doctest::Approx(1000.0f));
    const float giro = std::atan2(virada.x, -virada.y) * 180.0f / Math::Pi;
    CHECK(giro == doctest::Approx(P::kGiro * 0.1f).epsilon(0.001));
    // Perto do rumo, chega nele e nao passa.
    const Vector2 chegou = P::Virar(sobe, Vector2(0.01f, -1.0f), 0.5f);
    CHECK(chegou.x / chegou.Length() == doctest::Approx(0.01f / std::sqrt(1.0001f)).epsilon(0.01));
    // Para a esquerda, vira para a esquerda; sem rumo, nao vira.
    CHECK(P::Virar(sobe, Vector2(-1.0f, 0.0f), 0.1f).x < 0.0f);
    CHECK(P::Virar(sobe, Vector2::Zero, 0.1f).x == doctest::Approx(0.0f));

    namespace G = Aprendizados::Goto;
    // As oito direcoes do Kleene, a cada 45 graus; parado, nenhuma.
    CHECK(G::Rumo(1).x == doctest::Approx(1.0f));
    CHECK(G::Rumo(3).y == doctest::Approx(1.0f));
    CHECK(G::Rumo(7).y == doctest::Approx(-1.0f));
    CHECK(G::Rumo(2).Length() == doctest::Approx(1.0f));
    CHECK(G::Rumo(0).LengthSq() == doctest::Approx(0.0f));
    const Vector2 de(300.0f, 500.0f);
    const Vector2 minimo(50.0f, 300.0f);
    const Vector2 maximo(800.0f, 700.0f);
    // Sem tiro, o mais longe: kAlcance.
    const auto longe = G::Destino(de, Vector2(1.0f, 0.0f), {}, minimo, maximo);
    REQUIRE(longe.has_value());
    CHECK(longe->x == doctest::Approx(300.0f + G::kAlcance));
    // Um tiro no fim do salto: o lugar livre mais longe antes dele, de kPasso em kPasso.
    const auto antes = G::Destino(de, Vector2(1.0f, 0.0f), {{Vector2(410.0f, 500.0f), 0.0f}}, minimo, maximo);
    REQUIRE(antes.has_value());
    CHECK(antes->x == doctest::Approx(300.0f + 3.0f * G::kPasso));
    // O raio do perigo conta: um tiro grande (ou o corpo do professor) afasta mais o lugar livre.
    const auto grande = G::Destino(de, Vector2(1.0f, 0.0f), {{Vector2(410.0f, 500.0f), 20.0f}}, minimo, maximo);
    REQUIRE(grande.has_value());
    CHECK(grande->x == doctest::Approx(300.0f + 2.0f * G::kPasso));
    // A borda corta o salto; sem lugar nenhum, nada.
    const auto borda = G::Destino(Vector2(750.0f, 500.0f), Vector2(1.0f, 0.0f), {}, minimo, maximo);
    REQUIRE(borda.has_value());
    CHECK(borda->x == doctest::Approx(750.0f + 2.0f * G::kPasso));
    CHECK_FALSE(G::Destino(Vector2(800.0f, 500.0f), Vector2(1.0f, 0.0f), {}, minimo, maximo).has_value());
    CHECK_FALSE(G::Destino(de, Vector2::Zero, {}, minimo, maximo).has_value());
    // Armado a cada kEspera, contado do ultimo salto.
    CHECK_FALSE(G::Armado(7.9f, -1.0f));
    CHECK(G::Armado(8.0f, -1.0f));
    CHECK_FALSE(G::Armado(15.0f, 8.0f));
    CHECK(G::Armado(16.0f, 8.0f));
    CHECK(G::EmT(9.0f, -1.0f).agindo);
    CHECK(G::EmT(12.0f, 8.0f).cheia == doctest::Approx(0.5f));

    namespace B = Aprendizados::Breakpoint;
    CHECK(B::Pode(0.0f, -1.0f));
    CHECK_FALSE(B::Pode(1.9f, 0.0f));
    CHECK(B::Pode(2.0f, 0.0f));
    CHECK(B::EmT(0.75f, 0.0f).agindo);
    CHECK(B::EmT(0.75f, 0.0f).cheia == doctest::Approx(0.5f));
    CHECK_FALSE(B::EmT(1.75f, 0.0f).agindo);
    CHECK(B::EmT(1.0f, -1.0f).cheia == doctest::Approx(1.0f));
    CHECK(B::Linha(0) == 42);
    CHECK(B::Linha(1) != B::Linha(0));
}

TEST_CASE("Aprendizados: a INF 310 - o fork(), o RPC, o balanceamento, a condicao de corrida e o semaforo") {
    namespace F = Aprendizados::Fork;
    // O pai e o pid 1; o filho de cada vez, o seguinte.
    CHECK(F::Pid(1) == 2);
    CHECK(F::Pid(3) == 4);
    // O rastro: sem nada, nada; entre dois guardados, na linha reta; fora deles, a ponta.
    F::Rastro rastro;
    CHECK_FALSE(rastro.Em(0.0f).has_value());
    rastro.Guardar(0.0f, Vector2(0.0f, 0.0f));
    rastro.Guardar(1.0f, Vector2(10.0f, 20.0f));
    REQUIRE(rastro.Em(0.5f).has_value());
    CHECK(rastro.Em(0.5f)->x == doctest::Approx(5.0f));
    CHECK(rastro.Em(0.5f)->y == doctest::Approx(10.0f));
    CHECK(rastro.Em(-1.0f)->x == doctest::Approx(0.0f));
    CHECK(rastro.Em(3.0f)->y == doctest::Approx(20.0f));
    // Guarda so o que o atraso ainda pede, e acha o caminho de kAtraso atras.
    F::Rastro longo;
    for (int k = 0; k <= 100; ++k) {
        longo.Guardar(0.1f * static_cast<float>(k), Vector2(10.0f * static_cast<float>(k), 0.0f));
    }
    CHECK(longo.Tamanho() <= 12);
    REQUIRE(longo.Em(10.0f - F::kAtraso).has_value());
    CHECK(longo.Em(10.0f - F::kAtraso)->x == doctest::Approx(1000.0f - 100.0f * F::kAtraso).epsilon(0.001));
    longo.Esquecer();
    CHECK_FALSE(longo.Em(10.0f).has_value());

    namespace R = Aprendizados::Rpc;
    CHECK_FALSE(R::Remota(4));
    CHECK(R::Remota(5));
    CHECK(R::Remota(11));
    CHECK_FALSE(R::Remota(-1));
    // Aparece a kDoProfessor do professor, no rumo do aluno.
    const auto onde = R::Onde(Vector2(300.0f, 600.0f), Vector2(300.0f, 100.0f));
    REQUIRE(onde.has_value());
    CHECK(onde->x == doctest::Approx(300.0f));
    CHECK(onde->y == doctest::Approx(100.0f + R::kDoProfessor));
    const auto diagonal = R::Onde(Vector2(400.0f, 400.0f), Vector2(100.0f, 100.0f));
    REQUIRE(diagonal.has_value());
    CHECK((*diagonal - Vector2(100.0f, 100.0f)).Length() == doctest::Approx(R::kDoProfessor));
    CHECK(diagonal->x > 100.0f);
    // Com o aluno ja mais perto, ela segue de onde esta.
    CHECK_FALSE(R::Onde(Vector2(300.0f, 150.0f), Vector2(300.0f, 100.0f)).has_value());
    CHECK_FALSE(R::Onde(Vector2(300.0f, 100.0f), Vector2(300.0f, 100.0f)).has_value());

    namespace B = Aprendizados::Balanceamento;
    CHECK(B::No(100.0f, 0.0f, 800.0f) == 0);
    CHECK(B::No(500.0f, 0.0f, 800.0f) == 1);
    CHECK(B::No(400.0f, 0.0f, 800.0f) == 1);
    // Conta so a metade de baixo do campo.
    const std::vector<Vector2> tiros{Vector2(100.0f, 500.0f), Vector2(150.0f, 600.0f), Vector2(700.0f, 500.0f),
                                     Vector2(100.0f, 200.0f)};
    CHECK(B::Cargas(tiros, 0.0f, 800.0f, 400.0f) == std::pair<int, int>{2, 1});
    // Migra com pelo menos kMinimo e o dobro dos do outro.
    CHECK(B::Migra(4, 2));
    CHECK(B::Migra(6, 3));
    CHECK(B::Migra(4, 0));
    CHECK_FALSE(B::Migra(4, 3));
    CHECK_FALSE(B::Migra(3, 0));
    // So leva quem ja vai para o outro no.
    CHECK(B::ParaOOutro(0, Vector2(1.0f, 0.0f)));
    CHECK_FALSE(B::ParaOOutro(0, Vector2(-1.0f, 0.0f)));
    CHECK(B::ParaOOutro(1, Vector2(-0.7071f, 0.7071f)));
    CHECK_FALSE(B::ParaOOutro(1, Vector2(0.0f, 1.0f)));
    CHECK_FALSE(B::ParaOOutro(0, Vector2(0.0f, 0.0f)));
    CHECK_FALSE(B::Livre(Vector2(0.0f, 0.0f), {{Vector2(39.0f, 0.0f), 0.0f}}));
    CHECK(B::Livre(Vector2(0.0f, 0.0f), {{Vector2(41.0f, 0.0f), 0.0f}}));
    CHECK(B::Livre(Vector2(0.0f, 0.0f), {}));
    // O raio conta: o corpo grande do professor afasta mais.
    CHECK_FALSE(B::Livre(Vector2(0.0f, 0.0f), {{Vector2(70.0f, 0.0f), 40.0f}}));
    CHECK(B::Livre(Vector2(0.0f, 0.0f), {{Vector2(90.0f, 0.0f), 40.0f}}));
    CHECK_FALSE(B::Armado(9.9f, -1.0f));
    CHECK(B::Armado(10.0f, -1.0f));
    CHECK_FALSE(B::Armado(19.9f, 10.0f));
    CHECK(B::Armado(20.0f, 10.0f));
    CHECK(B::EmT(15.0f, 10.0f).cheia == doctest::Approx(0.5f));
    // Antes da primeira, enchendo desde o comeco.
    CHECK(B::EmT(5.0f, -1.0f).cheia == doctest::Approx(0.5f));
    CHECK_FALSE(B::EmT(5.0f, -1.0f).agindo);
    CHECK(B::EmT(20.0f, 10.0f).agindo);

    namespace S = Aprendizados::Semaforo;
    // Chega na porta quem desce e cruza a linha.
    CHECK(S::Chegou(90.0f, 110.0f, 100.0f));
    CHECK(S::Chegou(99.0f, 100.0f, 100.0f));
    CHECK_FALSE(S::Chegou(110.0f, 120.0f, 100.0f));
    CHECK_FALSE(S::Chegou(120.0f, 90.0f, 100.0f));
    CHECK_FALSE(S::Chegou(80.0f, 90.0f, 100.0f));
    // Passa um a cada kVez.
    CHECK(S::Passaram(-1.0f) == 0);
    CHECK(S::Passaram(0.0f) == 0);
    CHECK(S::Passaram(S::kVez - 0.01f) == 0);
    CHECK(S::Passaram(S::kVez) == 1);
    CHECK(S::Passaram(3.0f * S::kVez + 0.1f) == 3);
}

TEST_CASE("Aprendizados: a INF 425 - a regressao, a PCA, o outlier, o k-medias e o histograma") {
    namespace R = Aprendizados::Regressao;
    // A reta dos minimos quadrados: o professor andando a 100 px/s para a direita, com ruido em y que
    // se anula; aos 1 s, ele esta em x = 100 pela reta.
    const std::vector<std::pair<float, Vector2>> pontos{{0.0f, Vector2(0.0f, 10.0f)},
                                                        {0.5f, Vector2(50.0f, 14.0f)},
                                                        {1.0f, Vector2(100.0f, 10.0f)}};
    const auto reta = R::Ajustar(pontos, 1.0f);
    REQUIRE(reta.has_value());
    CHECK(reta->velocidade.x == doctest::Approx(100.0f));
    CHECK(reta->velocidade.y == doctest::Approx(0.0f));
    CHECK(reta->em.x == doctest::Approx(100.0f));
    CHECK(reta->em.y == doctest::Approx(34.0f / 3.0f));
    // Um tempo so (ou um ponto): sem reta.
    CHECK_FALSE(R::Ajustar({{1.0f, Vector2(0.0f, 0.0f)}}, 1.0f).has_value());
    CHECK_FALSE(R::Ajustar({{1.0f, Vector2(0.0f, 0.0f)}, {1.0f, Vector2(5.0f, 0.0f)}}, 1.0f).has_value());

    namespace O = Aprendizados::Outlier;
    // O tiro acima do aluno, descendo nele: vira para longe (para cima), sem perder a rapidez, ate
    // kGiro * dt graus.
    const Vector2 desviada = O::Desviar(Vector2(0.0f, -50.0f), Vector2(0.0f, 300.0f), Vector2(0.0f, 0.0f), 0.1f);
    CHECK(desviada.Length() == doctest::Approx(300.0f));
    const float girou = Math::ToDegrees(std::acos(Vector2::Dot(desviada, Vector2(0.0f, 300.0f)) / (300.0f * 300.0f)));
    CHECK(girou == doctest::Approx(O::kGiro * 0.1f).epsilon(0.01));
    // Ja indo para longe: segue igual; parado: nada.
    const Vector2 longe = O::Desviar(Vector2(0.0f, -50.0f), Vector2(0.0f, -300.0f), Vector2(0.0f, 0.0f), 0.1f);
    CHECK(longe.y == doctest::Approx(-300.0f));
    CHECK(O::Desviar(Vector2(0.0f, -50.0f), Vector2(0.0f, 0.0f), Vector2(0.0f, 0.0f), 0.1f).LengthSq() == 0.0f);
    CHECK(O::kRitmo.Agindo(8.0f));
    CHECK_FALSE(O::kRitmo.Agindo(10.5f));

    namespace K = Aprendizados::KMedias;
    // Tres montes de tres: tres grupos, um por monte, com o centro no meio de cada.
    const std::vector<Vector2> montes{Vector2(0.0f, 0.0f),     Vector2(2.0f, 0.0f),     Vector2(1.0f, 3.0f),
                                      Vector2(100.0f, 0.0f),   Vector2(102.0f, 0.0f),   Vector2(101.0f, 3.0f),
                                      Vector2(50.0f, 100.0f),  Vector2(52.0f, 100.0f),  Vector2(51.0f, 103.0f)};
    const K::Agrupamento a = K::Agrupar(montes, K::kGrupos);
    REQUIRE(a.grupo.size() == montes.size());
    REQUIRE(a.centros.size() == 3u);
    for (int m = 0; m < 3; ++m) {
        const int g = a.grupo[static_cast<std::size_t>(3 * m)];
        CHECK(a.grupo[static_cast<std::size_t>(3 * m + 1)] == g);
        CHECK(a.grupo[static_cast<std::size_t>(3 * m + 2)] == g);
        CHECK(a.centros[static_cast<std::size_t>(g)].x == doctest::Approx(montes[static_cast<std::size_t>(3 * m)].x + 1.0f));
        CHECK(a.centros[static_cast<std::size_t>(g)].y == doctest::Approx(montes[static_cast<std::size_t>(3 * m)].y + 1.0f));
    }
    // Com tres ou menos, um grupo por ponto; sem pontos, nada.
    CHECK(K::Agrupar({Vector2(0.0f, 0.0f), Vector2(9.0f, 9.0f)}, 3).grupo == std::vector<int>{0, 1});
    CHECK(K::Agrupar({}, 3).centros.empty());

    namespace P = Aprendizados::Pca;
    // Andando de lado, o eixo e o de lado; na diagonal, a diagonal; parado, nada.
    const auto lado = P::Componente({Vector2(3.0f, 0.2f), Vector2(-4.0f, -0.1f), Vector2(5.0f, 0.0f)});
    REQUIRE(lado.has_value());
    CHECK(std::fabs(lado->x) == doctest::Approx(1.0f).epsilon(0.01));
    const auto diagonal = P::Componente({Vector2(2.0f, 2.0f), Vector2(-3.0f, -3.0f)});
    REQUIRE(diagonal.has_value());
    CHECK(std::fabs(diagonal->x) == doctest::Approx(std::sqrt(0.5f)));
    CHECK(diagonal->x * diagonal->y > 0.0f);
    CHECK(std::fabs(P::Componente({Vector2(0.0f, 5.0f)})->y) == doctest::Approx(1.0f));
    CHECK_FALSE(P::Componente({}).has_value());
    CHECK_FALSE(P::Componente({Vector2(0.0f, 0.0f)}).has_value());
    // O ganho e so a parte no eixo, vezes kFator - 1.
    const Vector2 ganho = P::Ganho(Vector2(10.0f, 4.0f), Vector2(1.0f, 0.0f));
    CHECK(ganho.x == doctest::Approx(10.0f * (P::kFator - 1.0f)));
    CHECK(ganho.y == doctest::Approx(0.0f));
    // Cercado, ele anda mais devagar em qualquer rumo, e um tiro que entra e sai nao pisca o estado.
    CHECK_FALSE(P::Cercado(false, P::kMuitos - 1));
    CHECK(P::Cercado(false, P::kMuitos));
    CHECK(P::Cercado(true, P::kMuitos - 1));
    CHECK_FALSE(P::Cercado(true, P::kMuitos - 2));
    const Vector2 passo(3.0f, -4.0f);
    CHECK((passo + P::Freio(passo)).Length() == doctest::Approx(5.0f * P::kPreciso));

    namespace H = Aprendizados::Histograma;
    CHECK(H::Coluna(0.0f, 0.0f, 800.0f) == 0);
    CHECK(H::Coluna(799.0f, 0.0f, 800.0f) == H::kColunas - 1);
    CHECK(H::Coluna(-5.0f, 0.0f, 800.0f) == 0);
    CHECK(H::Coluna(900.0f, 0.0f, 800.0f) == H::kColunas - 1);
    CHECK(H::Coluna(150.0f, 0.0f, 800.0f) == 1);
    const std::vector<int> contas = H::Contar({10.0f, 20.0f, 150.0f, 450.0f, 460.0f}, 0.0f, 800.0f);
    CHECK(contas == std::vector<int>{2, 1, 0, 0, 2, 0, 0, 0});
    // No empate, a mais perto do aluno.
    CHECK(H::MaisCheia(contas, 5) == 4);
    CHECK(H::MaisCheia(contas, 1) == 0);
    CHECK(H::MaisCheia({0, 1, 3, 0, 0, 0, 0, 0}, 7) == 2);
    CHECK_FALSE(H::MaisCheia(std::vector<int>(H::kColunas, 0), 0).has_value());
}

TEST_CASE("Aprendizados: a INF 221 - o observer, a bala de prata, a sprint, os testes e o Kanban") {
    namespace O = Aprendizados::Observer;
    // Um olho a cada quinze acertos, ate tres.
    CHECK(O::Olhos(14) == 0);
    CHECK(O::Olhos(15) == 1);
    CHECK(O::Olhos(44) == 2);
    CHECK(O::Olhos(45) == 3);
    CHECK(O::Olhos(200) == O::kMaximo);
    // Mudar de direcao e virar mais de 60 graus, os dois andando.
    CHECK(O::Mudou(Vector2(100.0f, 0.0f), Vector2(-100.0f, 0.0f)));
    CHECK(O::Mudou(Vector2(100.0f, 0.0f), Vector2(0.0f, 100.0f)));
    CHECK_FALSE(O::Mudou(Vector2(100.0f, 0.0f), Vector2(100.0f, 50.0f)));
    CHECK_FALSE(O::Mudou(Vector2(100.0f, 0.0f), Vector2(-5.0f, 0.0f)));
    CHECK_FALSE(O::Mudou(Vector2(0.0f, 0.0f), Vector2(-100.0f, 0.0f)));

    namespace T = Aprendizados::Testes;
    T::Suite s;
    CHECK(s.passando == 0);
    CHECK_FALSE(s.Quebrar());
    s.Andar(7.9f);
    CHECK(s.passando == 0);
    CHECK(s.Fracao() == doctest::Approx(7.9f / T::kEspera));
    s.Andar(0.2f);
    CHECK(s.passando == 1);
    // Levar tiro recomeca a espera, e nao tira os que ja passaram.
    s.Andar(5.0f);
    s.Apanhou();
    s.Andar(5.0f);
    CHECK(s.passando == 1);
    s.Andar(3.0f);
    CHECK(s.passando == 2);
    s.Andar(100.0f);
    CHECK(s.passando == T::kMaximo);
    CHECK(s.Fracao() == doctest::Approx(1.0f));
    // O acerto quebra um, e a espera recomeca.
    CHECK(s.Quebrar());
    CHECK(s.passando == T::kMaximo - 1);
    CHECK(s.Fracao() == doctest::Approx(0.0f));

    namespace K = Aprendizados::Kanban;
    // Os mais velhos, ate sobrar o limite; no empate, o de indice menor.
    CHECK(K::Cancelados({1.0f, 5.0f, 3.0f, 5.0f}, 2, 6) == std::vector<std::size_t>{1, 3});
    CHECK(K::Cancelados({1.0f, 5.0f, 3.0f}, 3, 6).empty());
    CHECK(K::Cancelados({1.0f, 5.0f, 3.0f}, 0, 6).size() == 3u);
    std::vector<float> muitos(45, 1.0f);
    muitos[7] = 9.0f;
    const std::vector<std::size_t> cortados = K::Cancelados(muitos, K::kLimite, K::kPorCartao);
    REQUIRE(cortados.size() == 5u);
    CHECK(cortados.front() == 7u);
    // Um cartao nao passa de kPorCartao, por mais cheio que o campo esteja.
    CHECK(K::Cancelados(muitos, K::kLimiteNoIrq, K::kPorCartao).size() == static_cast<std::size_t>(K::kPorCartao));
    // O cartao vem de acertar ou de derrubar, e espera no quadro ate kMaximo.
    K::Quadro quadro;
    CHECK_FALSE(quadro.Puxar());
    for (int k = 0; k < K::kAcertos - 1; ++k) quadro.Acertou();
    CHECK_FALSE(quadro.Puxar());
    quadro.Acertou();
    CHECK(quadro.Puxar());
    CHECK_FALSE(quadro.Puxar());
    quadro.Derrubou();
    CHECK(quadro.cartoes == 1);
    for (int k = 0; k < 5; ++k) quadro.Derrubou();
    CHECK(quadro.cartoes == K::kMaximo);
    for (int k = 0; k < 2 * K::kAcertos; ++k) quadro.Acertou();
    CHECK(quadro.cartoes == K::kMaximo);
    CHECK(quadro.acertos == 0);

}

TEST_CASE("Aprendizados: a redundancia enche so o disco mais vazio") {
    namespace R = Aprendizados::Redundancia;
    using Aprendizados::Recarga;
    const std::vector<Recarga> recargas{{false, 0.5f}, {false, 0.2f}, {false, 0.1f}, {true, 0.0f}};
    // O mais vazio dos outros; quem foi util, quem esta agindo e quem ja esta cheio ficam de fora.
    CHECK(R::MaisVazio(recargas, 0) == 2);
    CHECK(R::MaisVazio(recargas, 2) == 1);
    CHECK(R::MaisVazio({{false, 0.0f}, {false, 1.0f}, {true, 0.3f}}, 0) == -1);
    CHECK(R::MaisVazio({{false, 0.4f}, {false, 0.4f}, {false, 0.4f}}, 0) == 1);
    CHECK(R::MaisVazio({}, 0) == -1);
}

TEST_CASE("Aprendizados: a INF 451 - o swap, a troca de contexto, o kill -9 e o Round Robin") {
    namespace S = Aprendizados::Swap;
    S::Disco disco;
    CHECK(disco.Voltam(10.0f) == 0);
    CHECK(disco.Guardar(0.0f));
    CHECK(disco.Guardar(0.5f));
    CHECK(disco.Voltam(1.9f) == 0);
    CHECK(disco.Voltam(2.0f) == 1);
    CHECK(disco.Quantos() == 1);
    CHECK(disco.Voltam(3.0f) == 1);
    // Cabem oito; cheio, o proximo fica de fora.
    for (int k = 0; k < S::kCabem; ++k) CHECK(disco.Guardar(4.0f));
    CHECK_FALSE(disco.Guardar(4.0f));
    CHECK(disco.Esvaziar() == S::kCabem);
    // Na faixa do raspao, o tiro ainda pode acertar: so vai para o disco depois de sair dela.
    CHECK_FALSE(S::Saiu(Raspao::kAlcance, 6.0f));
    CHECK_FALSE(S::Saiu(Raspao::kAlcance + 6.0f, 6.0f));
    CHECK(S::Saiu(Raspao::kAlcance + 6.5f, 6.0f));
    CHECK(disco.Quantos() == 0);

    namespace C = Aprendizados::TrocaDeContexto;
    // O lado para onde o aluno ja corre, a diagonal inclusive; subindo, descendo ou parado, nenhum.
    CHECK(C::Lado(Vector2(1.0f, 0.0f)) == 1);
    CHECK(C::Lado(Vector2(-0.7071f, 0.7071f)) == -1);
    CHECK(C::Lado(Vector2(0.0f, -1.0f)) == 0);
    CHECK(C::Lado(Vector2(0.0f, 0.0f)) == 0);
    CHECK_FALSE(C::Armado(5.9f, -1.0f));
    CHECK(C::Armado(6.0f, -1.0f));
    CHECK_FALSE(C::Armado(14.0f, 9.0f));
    CHECK(C::Armado(15.0f, 9.0f));
    CHECK(C::EmT(12.0f, 9.0f).cheia == doctest::Approx(0.5f));

    namespace R = Aprendizados::RoundRobin;
    CHECK(R::DaVez(0.0f) == 0);
    CHECK(R::DaVez(0.34f) == 0);
    CHECK(R::DaVez(0.36f) == 1);
    CHECK(R::DaVez(1.06f) == 3);
    CHECK(R::DaVez(1.41f) == 0);
    CHECK(R::kRitmo.Agindo(10.0f));
    CHECK_FALSE(R::kRitmo.Agindo(12.0f));
}

TEST_CASE("Aprendizados: o impulso de um poder de movimento nao passa por cima do de outro") {
    namespace I = Aprendizados::Impulso;
    // Sem impulso valendo, qualquer um impulsiona.
    CHECK(I::PodeRenovar(false, 1.0f, 1.5f, false));
    CHECK(I::PodeRenovar(false, 1.0f, 1.5f, true));
    // Com o proprio valendo, renova.
    CHECK(I::PodeRenovar(true, 1.5f, 1.5f, true));
    // O de outro com o mesmo fator (o indice e a amortizada, 1,5) nao e dele: espera.
    CHECK_FALSE(I::PodeRenovar(true, 1.5f, 1.5f, false));
    // O dono perdeu a vez - outro trocou o fator (o overclock nao pergunta) -: espera.
    CHECK_FALSE(I::PodeRenovar(true, 1.6f, 1.5f, true));
}

TEST_CASE("Aprendizados: o embalo so vem de quem segura a direcao") {
    namespace I = Aprendizados::Impulso;
    constexpr float kQuadro = 0.02f;
    const auto andar = [](I::Embalo& e, const int direcao, const float s) {
        for (float t = 0.0f; t < s - kQuadro / 2.0f; t += kQuadro) e.Andar(kQuadro, direcao);
    };
    // O toque curto nao embala; segurar, sim.
    I::Embalo e;
    andar(e, 1, 0.14f);
    CHECK_FALSE(e.Tem());
    andar(e, 1, 0.12f);
    CHECK(e.Tem());
    // A direcao vizinha segue, a 8 com a 1 tambem; virar mais que isso recomeca.
    andar(e, 8, kQuadro);
    CHECK(e.Tem());
    andar(e, 7, kQuadro);
    CHECK(e.Tem());
    andar(e, 4, kQuadro);
    CHECK_FALSE(e.Tem());
    andar(e, 4, 0.3f);
    CHECK(e.Tem());
    // Um tropeco no teclado nao o perde; parar, sim.
    andar(e, 0, 0.06f);
    CHECK(e.Tem());
    andar(e, 0, 0.1f);
    CHECK_FALSE(e.Tem());
}

TEST_CASE("Aprendizados: o raspao no impeto carrega as proximas Duvidas") {
    namespace I = Aprendizados::Impulso;
    I::Carga c;
    CHECK_FALSE(c.Gastar());
    CHECK(c.Raspou());
    for (int k = 0; k < I::kPorRaspao; ++k) CHECK(c.Gastar());
    CHECK_FALSE(c.Gastar());
    // Ate kCabem: cheia, o raspao nao soma.
    for (int k = 0; k < I::kCabem; ++k) c.Raspou();
    CHECK(c.duvidas == I::kCabem);
    CHECK_FALSE(c.Raspou());
    CHECK(I::kPeso > 1.0f);
}

TEST_CASE("Aprendizados: um ritmo de periodo zero age uma vez so, e as alavancas nao travam nele") {
    // Nenhum do catalogo e assim, mas a conta nao pode travar: depois da primeira vez nao ha proxima.
    const Aprendizados::Ritmo r{2.0f, 0.0f, 1.0f};
    // Antes da primeira vez, as alavancas levam a ela.
    CHECK(r.Vezes(r.Pular(0.5f)) == 1);
    CHECK(r.Agindo(r.Pular(0.5f)));
    CHECK(r.Adiantar(0.5f, 0.5f) == doctest::Approx(1.5f));
    // Depois dela, nada a pular nem a adiantar: 't' mesmo.
    for (const float t : {3.0f, 3.2f, 10.0f}) {
        CAPTURE(t);
        CHECK_FALSE(r.Agindo(t));
        CHECK(r.Pular(t) == t);
        CHECK(r.Adiantar(t, 0.5f) == t);
        CHECK(r.Adiantar(t, 1.0f) == t);
    }
}

TEST_CASE("Aprendizados: o relogio do poder e o da luta sem combo, mais depressa na espera e mais devagar na vez") {
    // Sem alavanca, a mesma soma do relogio da luta, ate o ultimo bit: sem combo, nada muda (P1 do
    // semestre).
    Aprendizados::RelogioDoPoder relogio;
    float daLuta = 0.0f;
    for (int k = 0; k < 5000; ++k) {
        const float dt = k % 7 == 0 ? 0.0167f : 0.016f;
        relogio.Andar(dt, k % 3 == 0);
        daLuta += dt;
        REQUIRE(relogio.t == daLuta);
    }
    // O ritmo mais rapido (o cache): fora da vez, 1,3 s por segundo de luta; na vez, igual.
    Aprendizados::RelogioDoPoder rapido;
    rapido.naEspera = Aprendizados::Cache::kNaEspera;
    rapido.Andar(1.0f, false);
    CHECK(rapido.t == doctest::Approx(1.3f));
    rapido.Andar(1.0f, true);
    CHECK(rapido.t == doctest::Approx(2.3f));
    // A vez mais longa (a interrupcao): na vez, 1 s do poder a cada 1,5 s de luta; fora dela, igual.
    Aprendizados::RelogioDoPoder longo;
    longo.naVez = Aprendizados::Interrupcao::kNaVez;
    longo.Andar(1.5f, true);
    CHECK(longo.t == doctest::Approx(1.0f));
    longo.Andar(1.0f, false);
    CHECK(longo.t == doctest::Approx(2.0f));
    // Num ritmo, a vez dura 50% a mais em segundos de luta.
    const Aprendizados::Ritmo r = Aprendizados::Limit::kRitmo;
    Aprendizados::RelogioDoPoder poder;
    poder.naVez = Aprendizados::Interrupcao::kNaVez;
    float agindo = 0.0f;
    for (int k = 0; k < 2000; ++k) {
        const bool age = r.Agindo(poder.t);
        if (age) agindo += 0.01f;
        poder.Andar(0.01f, age);
        if (r.Vezes(poder.t) >= 2) break;
    }
    CHECK(agindo == doctest::Approx(r.duracao * Aprendizados::Interrupcao::kNaVez).epsilon(0.01));
}

TEST_CASE("Aprendizados: a alavanca que um combo puxa no meio do quadro so vale no quadro seguinte") {
    const Aprendizados::Ritmo r{10.0f, 18.0f, 1.5f};
    // A interrupcao manda agir aos 6 s: no resto deste quadro, a vez ainda nao comecou - quem ja passou pelo
    // Atualizar nao pode ve-la comecar pelas colisoes.
    Aprendizados::RelogioDoPoder poder;
    poder.t = 6.0f;
    poder.pular = true;
    CHECK_FALSE(r.Agindo(poder.t));
    CHECK(r.Vezes(poder.t) == 0);
    // No quadro seguinte, antes do Atualizar, ela comeca; e a alavanca vale uma vez so.
    poder.Puxar(r);
    CHECK(r.Agindo(poder.t));
    CHECK(r.Vezes(poder.t) == 1);
    poder.Andar(2.0f, false);
    const float depois = poder.t;
    poder.Puxar(r);
    CHECK(poder.t == depois);
    // Encher (a redundancia) espera do mesmo jeito, e o que se puxou no mesmo quadro soma.
    Aprendizados::RelogioDoPoder defesa;
    defesa.t = 1.0f;
    defesa.encher += 0.3f;
    defesa.encher += 0.2f;
    CHECK(defesa.t == 1.0f);
    defesa.Puxar(r);
    CHECK(defesa.t == doctest::Approx(6.0f));
    defesa.Puxar(r);
    CHECK(defesa.t == doctest::Approx(6.0f));
    // Cheia, ela age: nao passa do comeco da vez.
    defesa.encher = 0.9f;
    defesa.Puxar(r);
    CHECK(r.Agindo(defesa.t));
    CHECK(r.Vezes(defesa.t) == 1);
}

TEST_CASE("Aprendizados: o overclock sobe sozinho, mais depressa perto do professor, e levar tiro o corta") {
    using namespace Aprendizados::Overclock;
    constexpr float kDt = 0.01f;
    /// Quanto tempo ele leva ate arrancar, perto ou longe; a subida nunca desce.
    const auto subida = [&](Ciclo& c, const bool perto) {
        float t = 0.0f;
        float antes = c.Clock();
        while (!c.Andar(kDt, perto, true)) {
            t += kDt;
            CHECK(c.Clock() >= antes);
            antes = c.Clock();
            REQUIRE(t < 60.0f);
        }
        return t;
    };
    Ciclo c;
    CHECK(c.Clock() == doctest::Approx(kClockMinimo));
    CHECK(subida(c, false) == doctest::Approx(kSubida).epsilon(0.01));
    // Em 8 GHz, arranca; no arranque, fica em 8, e a barra acesa esvazia. Depois, volta a 1.
    CHECK(c.Arrancando());
    CHECK(c.Clock() == doctest::Approx(kClockMaximo));
    CHECK(c.NaGrade().agindo);
    CHECK_FALSE(c.Andar(kArranque / 2.0f, false, true));
    CHECK(c.NaGrade().cheia == doctest::Approx(0.5f));
    c.Andar(kArranque / 2.0f + kDt, false, true);
    CHECK_FALSE(c.Arrancando());
    CHECK(c.Clock() == doctest::Approx(kClockMinimo));
    // Perto do professor, na metade do tempo.
    CHECK(subida(c, true) == doctest::Approx(kSubida / kQuente).epsilon(0.01));
    // Sem corrida, ou com o impulso de outro valendo, espera em 8 GHz; na primeira corrida, arranca.
    Ciclo espera;
    for (int k = 0; k < 2000; ++k) CHECK_FALSE(espera.Andar(kDt, false, false));
    CHECK(espera.Clock() == doctest::Approx(kClockMaximo));
    CHECK(espera.NaGrade().cheia == doctest::Approx(1.0f));
    CHECK_FALSE(espera.NaGrade().agindo);
    CHECK(espera.Andar(kDt, false, true));
    // Levar tiro no arranque nao muda nada; na subida, corta pela metade o que subiu.
    CHECK(espera.Arrancando());
    espera.Cair();
    CHECK(espera.Arrancando());
    CHECK(espera.NaGrade().cheia == doctest::Approx(1.0f));
    espera.Andar(kArranque, false, true);
    for (int k = 0; k < 400; ++k) espera.Andar(kDt, false, true);
    const float subiu = espera.Clock() - kClockMinimo;
    CHECK(subiu > 3.0f);
    espera.Cair();
    CHECK(espera.Clock() - kClockMinimo == doctest::Approx(subiu / 2.0f));
    // Uma Duvida a mais em cada borda: algumas por arranque, nao uma chuva.
    const float porArranque = kArranque / kEntreBordas;
    CHECK(porArranque >= 6.0f);
    CHECK(porArranque <= 16.0f);
    CHECK(kFator > 1.0f);
}

TEST_CASE("Aprendizados: o estado morto le tres viradas seguidas, e so viradas de verdade") {
    namespace E = Aprendizados::EstadoMorto;
    constexpr float kDt = 0.01f;
    constexpr float kRapidez = 300.0f;
    const Vector2 direita(kRapidez, 0.0f);
    const Vector2 esquerda(-kRapidez, 0.0f);
    /// Anda 'px' para um lado; devolve se a palavra se completou no caminho.
    const auto anda = [&](E::Leitura& l, const Vector2 v, const float px) {
        bool completa = false;
        for (float d = 0.0f; d < px; d += v.Length() * kDt) completa = E::Ler(l, v, kDt) || completa;
        return completa;
    };
    E::Leitura l;
    // Para um lado so nao ha virada nenhuma, por mais que ande; a primeira letra e a primeira virada.
    CHECK_FALSE(anda(l, direita, 600.0f));
    CHECK(l.letras.empty());
    CHECK_FALSE(anda(l, esquerda, E::kLetra + 5.0f));
    CHECK(l.letras.size() == 1u);
    CHECK_FALSE(anda(l, direita, E::kLetra + 5.0f));
    CHECK(l.letras.size() == 2u);
    CHECK(anda(l, esquerda, E::kLetra + 5.0f));
    // Completa, as letras se apagam: a palavra seguinte comeca do zero.
    CHECK(l.letras.empty());
    // O toque curto, com menos de kLetra px, nao e letra.
    E::Leitura curto;
    anda(curto, direita, 100.0f);
    for (int k = 0; k < 10; ++k) CHECK_FALSE(anda(curto, k % 2 == 0 ? esquerda : direita, E::kLetra * 0.7f));
    CHECK(curto.letras.empty());
    // Parar no meio nao e virar, e voltar para o mesmo lado tambem nao.
    E::Leitura parado;
    anda(parado, direita, 100.0f);
    for (int k = 0; k < 20; ++k) E::Ler(parado, Vector2::Zero, kDt);
    CHECK_FALSE(anda(parado, direita, 100.0f));
    CHECK(parado.letras.empty());
    // Devagar demais, a letra velha sai da palavra: tres viradas em mais que kPrazo nao a completam.
    E::Leitura lento;
    anda(lento, direita, 100.0f);
    for (int k = 0; k < 6; ++k) {
        CHECK_FALSE(anda(lento, k % 2 == 0 ? esquerda : direita, E::kLetra + 5.0f));
        for (float t = 0.0f; t < E::kPrazo * 0.6f; t += kDt) CHECK_FALSE(E::Ler(lento, Vector2::Zero, kDt));
    }
    // A barra: enche ate a primeira leitura, cheia lendo, acesa no estado morto, e enche de novo.
    CHECK(E::EmT(E::kPrimeiro / 2.0f, -1.0f, E::kPrimeiro).cheia == doctest::Approx(0.5f));
    CHECK(E::EmT(30.0f, -1.0f, E::kPrimeiro).cheia == doctest::Approx(1.0f));
    CHECK_FALSE(E::EmT(30.0f, -1.0f, E::kPrimeiro).agindo);
    const float le = 30.0f + E::kEspera;
    CHECK(E::EmT(30.0f + E::kDuracao / 2.0f, 30.0f, le).agindo);
    CHECK(E::EmT(30.0f + E::kDuracao / 2.0f, 30.0f, le).cheia == doctest::Approx(0.5f));
    CHECK_FALSE(E::EmT(30.0f + E::kDuracao + 0.01f, 30.0f, le).agindo);
    CHECK(E::EmT(30.0f + E::kDuracao + 0.01f, 30.0f, le).cheia < 0.05f);
    CHECK(E::EmT(le, 30.0f, le).cheia == doctest::Approx(1.0f));
}

TEST_CASE("Aprendizados: o histograma marca a coluna mais cheia, e quem fica nela a corta") {
    namespace H = Aprendizados::Histograma;
    constexpr float kDt = 0.02f;
    std::vector<int> contas(H::kColunas, 0);
    H::Marca m;
    // Poucos tiros nao valem uma marca.
    contas[2] = H::kMinimo - 1;
    CHECK_FALSE(H::Andar(m, contas, 0, kDt));
    CHECK_FALSE(m.coluna.has_value());
    contas[2] = 5;
    CHECK_FALSE(H::Andar(m, contas, 0, kDt));
    REQUIRE(m.coluna.has_value());
    CHECK(*m.coluna == 2);
    // Outra passa a frente: a marca fica kFica s no lugar antes de mudar.
    contas[6] = 9;
    CHECK_FALSE(H::Andar(m, contas, 0, kDt));
    CHECK(*m.coluna == 2);
    for (float t = 0.0f; t < H::kFica; t += kDt) H::Andar(m, contas, 0, kDt);
    CHECK(*m.coluna == 6);
    // O aluno entra nela: ela nao sai mais do lugar, e em kDentro s e cortada.
    contas[2] = 30;
    float dentro = 0.0f;
    while (!H::Andar(m, contas, 6, kDt)) {
        dentro += kDt;
        REQUIRE(dentro < 5.0f);
    }
    CHECK(dentro == doctest::Approx(H::kDentro).epsilon(0.05));
    CHECK(*m.coluna == 6);
    // Sair antes zera a contagem.
    H::Marca sai;
    H::Andar(sai, contas, 0, kDt);
    REQUIRE(*sai.coluna == 2);
    for (float t = 0.0f; t < H::kDentro * 0.8f; t += kDt) CHECK_FALSE(H::Andar(sai, contas, 2, kDt));
    CHECK_FALSE(H::Andar(sai, contas, 3, kDt));
    CHECK(sai.dentro == doctest::Approx(0.0f));
    // Os tiros sairam todos: nada a cortar, e a marca vai para outra.
    contas[2] = 0;
    CHECK_FALSE(H::Andar(sai, contas, 2, kDt));
    CHECK(*sai.coluna == 6);
    // A barra: cheia marcando, acesa depois do corte, e enchendo ate marcar de novo.
    CHECK(H::EmT(H::kPrimeiro, -1.0f).cheia == doctest::Approx(1.0f));
    CHECK(H::EmT(20.0f + H::kBarras / 2.0f, 20.0f).agindo);
    CHECK_FALSE(H::EmT(20.0f + H::kBarras + 0.01f, 20.0f).agindo);
    CHECK(H::EmT(20.0f + H::kEspera, 20.0f).cheia == doctest::Approx(1.0f));
}

TEST_CASE("Aprendizados: a arvore de busca compara, vira e anda a metade a cada passo") {
    using namespace Aprendizados::ArvoreDeBusca;
    CHECK(Lado(0) == doctest::Approx(kAlcance / 2.0f));
    for (int k = 1; k < kPassos; ++k) CHECK(Lado(k) == doctest::Approx(Lado(k - 1) / 2.0f));
    CHECK(Comparar(100.0f, 300.0f) == 1);
    CHECK(Comparar(300.0f, 100.0f) == -1);
    CHECK(Comparar(100.0f, 100.0f + kAchou / 2.0f) == 0);
    // Uma em cada duas.
    int buscam = 0;
    for (int n = 0; n < 20; ++n) buscam += Busca(n) ? 1 : 0;
    CHECK(buscam == 10);
    CHECK(Busca(0));
    CHECK_FALSE(Busca(1));
    CHECK_FALSE(Busca(-1));
    // O rumo sobe sempre, e vira para o lado da comparacao, cada vez menos.
    for (int k = 0; k < kPassos; ++k) {
        const Vector2 r = Rumo(k, 1);
        CHECK(r.y < 0.0f);
        CHECK(r.x > 0.0f);
        CHECK(r.Length() == doctest::Approx(1.0f));
        if (k > 0) CHECK(r.x < Rumo(k - 1, 1).x);
    }
    CHECK(Rumo(2, -1).x < 0.0f);
    CHECK(Rumo(2, 0).x == doctest::Approx(0.0f));

    // A busca binaria no espaco: partindo de qualquer lado no alcance, chega perto do professor.
    for (const float alvo : {-400.0f, -120.0f, 0.0f, 33.0f, 250.0f, 470.0f}) {
        CAPTURE(alvo);
        float x = 0.0f;
        for (int k = 0; k < kPassos; ++k) x += static_cast<float>(Comparar(x, alvo)) * Lado(k);
        CHECK(std::fabs(x - alvo) <= Lado(kPassos - 1) * 2.0f + kAchou);
    }
}

TEST_CASE("Aprendizados: os agentes voam dos lados do aluno, nascem, somem e pensam antes de atirar") {
    using namespace Aprendizados::Agentes;
    for (float t = 0.0f; t < 6.0f; t += 0.1f) {
        CAPTURE(t);
        const Vector2 esquerda = Lugar(0, t);
        const Vector2 direita = Lugar(1, t);
        CHECK(esquerda.x < -kAoLado + 6.0f);
        CHECK(esquerda.x > -kAoLado - 6.0f);
        CHECK(direita.x > kAoLado - 6.0f);
        CHECK(direita.x < kAoLado + 6.0f);
        // Um pouco acima do aluno, balancando.
        CHECK(esquerda.y < 0.0f);
        CHECK(esquerda.y > -24.0f);
        CHECK(direita.y < 0.0f);
    }
    const float vez = kRitmo.duracao;
    CHECK(Tamanho(0.0f, vez) == doctest::Approx(0.0f));
    CHECK(Tamanho(kNascer, vez) == doctest::Approx(1.0f));
    CHECK(Tamanho(vez / 2.0f, vez) == doctest::Approx(1.0f));
    CHECK(Tamanho(vez, vez) == doctest::Approx(0.0f));
    // O '...': um ponto a mais a cada quarto do tempo entre dois tiros.
    CHECK(Pensando(0.0f) == 0);
    CHECK(Pensando(kEntreTiros * 0.3f) == 1);
    CHECK(Pensando(kEntreTiros * 0.6f) == 2);
    CHECK(Pensando(kEntreTiros * 0.99f) == 3);
    CHECK(Pensando(kEntreTiros * 5.0f) == 3);
    // Por vez, umas trinta Duvidas dos dois juntos.
    const float tiros = static_cast<float>(kQuantos) * (vez - 2.0f * kNascer) / kEntreTiros;
    CHECK(tiros >= 20.0f);
    CHECK(tiros <= 40.0f);
}

TEST_CASE("Aprendizados: a retropropagacao devolve o acerto, no maximo uma vez a cada 1,5 s") {
    using namespace Aprendizados::Retropropagacao;
    CHECK(Volta(0.0f, -1.0f));
    CHECK(Volta(10.0f, -1.0f));
    CHECK_FALSE(Volta(10.0f + kRecarga * 0.5f, 10.0f));
    CHECK(Volta(10.0f + kRecarga, 10.0f));
    // A barra: cheia esperando o acerto; acesa com o fio, esvaziando; e enchendo ate a recarga.
    CHECK_FALSE(EmT(3.0f, -1.0f).agindo);
    CHECK(EmT(3.0f, -1.0f).cheia == doctest::Approx(1.0f));
    CHECK(EmT(10.0f, 10.0f).agindo);
    CHECK(EmT(10.0f, 10.0f).cheia == doctest::Approx(1.0f));
    CHECK(EmT(10.0f + kVidaDoFio / 2.0f, 10.0f).cheia == doctest::Approx(0.5f));
    CHECK_FALSE(EmT(10.0f + kVidaDoFio, 10.0f).agindo);
    CHECK(EmT(10.0f + kVidaDoFio, 10.0f).cheia == doctest::Approx(0.0f));
    CHECK(EmT(10.0f + kRecarga, 10.0f).cheia == doctest::Approx(1.0f));
    CHECK(EmT(30.0f, 10.0f).cheia == doctest::Approx(1.0f));
    // A barra anda sem saltos depois do acerto (no acerto ela esvazia de uma vez, de cheia a acesa).
    float antes = EmT(10.0f, 10.0f).cheia;
    for (float t = 10.016f; t < 14.0f; t += 0.016f) {
        const Aprendizados::Recarga r = EmT(t, 10.0f);
        if (std::fabs(t - 10.0f - kVidaDoFio) > 0.02f) CHECK(std::fabs(r.cheia - antes) < 0.05f);
        antes = r.cheia;
    }
    // As tres saem antes de o fio sumir, e o fio some antes de a recarga acabar.
    CHECK(static_cast<float>(kDuvidas - 1) * kEntreDuvidas < kVidaDoFio);
    CHECK(kVidaDoFio < kRecarga);
}

TEST_CASE("Aprendizados: o gradiente descendente escorrega para longe dos tiros perto") {
    using namespace Aprendizados::Gradiente;
    const Vector2 aluno(400.0f, 600.0f);
    // Sem tiro perto, nao ha relevo nem descida.
    CHECK(Descida(aluno, {}).LengthSq() == doctest::Approx(0.0f));
    const std::vector<Vector2> longe{aluno + Vector2(kAlcance + 1.0f, 0.0f)};
    CHECK(Descida(aluno, longe).LengthSq() == doctest::Approx(0.0f));
    CHECK(Relevo(aluno, longe) == doctest::Approx(0.0f));
    CHECK(Relevo(aluno, {aluno}) == doctest::Approx(1.0f));
    // Um tiro a direita: desce para a esquerda.
    const Vector2 d = Descida(aluno, {aluno + Vector2(60.0f, 0.0f)});
    CHECK(d.x == doctest::Approx(-1.0f));
    CHECK(d.y == doctest::Approx(0.0f));
    // Dois iguais, um de cada lado: equilibrados, nao ha para onde.
    CHECK(Descida(aluno, {aluno + Vector2(50.0f, 0.0f), aluno - Vector2(50.0f, 0.0f)}).LengthSq() ==
          doctest::Approx(0.0f));
    // O mais perto pesa mais: um a 30 px a direita e um a 100 px a esquerda, desce para a esquerda.
    CHECK(Descida(aluno, {aluno + Vector2(30.0f, 0.0f), aluno - Vector2(100.0f, 0.0f)}).x < 0.0f);

    // A descida e o contrario do gradiente do relevo: a conta pela derivada bate com a de diferencas,
    // e andar um pouco nela baixa o relevo.
    const std::vector<Vector2> tiros{aluno + Vector2(40.0f, -30.0f), aluno + Vector2(-20.0f, -70.0f),
                                     aluno + Vector2(90.0f, 50.0f), aluno + Vector2(200.0f, 0.0f)};
    const Vector2 desce = Descida(aluno, tiros);
    CHECK(desce.Length() == doctest::Approx(1.0f));
    constexpr float h = 0.5f;
    Vector2 numerica(-(Relevo(aluno + Vector2(h, 0.0f), tiros) - Relevo(aluno - Vector2(h, 0.0f), tiros)) / (2.0f * h),
                     -(Relevo(aluno + Vector2(0.0f, h), tiros) - Relevo(aluno - Vector2(0.0f, h), tiros)) / (2.0f * h));
    numerica.Normalize();
    CHECK(Vector2::Dot(numerica, desce) > 0.999f);
    CHECK(Relevo(aluno + desce * 2.0f, tiros) < Relevo(aluno, tiros));
    CHECK(Relevo(aluno - desce * 2.0f, tiros) > Relevo(aluno, tiros));

    // O Declive e o mesmo gradiente, sem a norma: a Descida e ele unitario.
    Vector2 declive = Declive(aluno, tiros);
    declive.Normalize();
    CHECK(Vector2::Dot(declive, desce) == doctest::Approx(1.0f));

    // O escorregao: na descida, mais forte quanto mais perto o tiro, e nunca mais que kEscorregao.
    CHECK(Inclinacao(aluno, {}) == doctest::Approx(0.0f));
    CHECK(Escorregao(aluno, {}).LengthSq() == doctest::Approx(0.0f));
    for (const float d : {10.0f, 40.0f, 75.0f, 120.0f, 140.0f}) {
        CAPTURE(d);
        const std::vector<Vector2> um{aluno + Vector2(0.0f, -d)};
        CHECK(Inclinacao(aluno, um) == doctest::Approx(1.0f - d / kAlcance));
        const Vector2 e = Escorregao(aluno, um);
        CHECK(e.Length() == doctest::Approx(kEscorregao * (1.0f - d / kAlcance)));
        CHECK(e.y > 0.0f);
        CHECK(e.x == doctest::Approx(0.0f));
    }
    CHECK(Escorregao(aluno, {aluno + Vector2(0.0f, -10.0f)}).Length() >
          Escorregao(aluno, {aluno + Vector2(0.0f, -100.0f)}).Length());
    // Muitos perto do mesmo lado: a inclinacao para em 1, e o escorregao em kEscorregao.
    const std::vector<Vector2> cacho{aluno + Vector2(20.0f, 0.0f), aluno + Vector2(22.0f, 8.0f),
                                     aluno + Vector2(25.0f, -6.0f), aluno + Vector2(18.0f, 3.0f)};
    CHECK(Inclinacao(aluno, cacho) == doctest::Approx(1.0f));
    CHECK(Escorregao(aluno, cacho).Length() == doctest::Approx(kEscorregao));
    CHECK(Escorregao(aluno, cacho).x < 0.0f);
    // No rumo de quem anda: morro abaixo acelera, so no embalo; morro acima freia sempre, ate kPreciso.
    const Vector2 desceParaADireita(100.0f, 0.0f);
    CHECK(NoRumo(desceParaADireita, Vector2(1.0f, 0.0f), 300.0f, true) == doctest::Approx(100.0f));
    CHECK(NoRumo(desceParaADireita, Vector2(1.0f, 0.0f), 300.0f, false) == doctest::Approx(0.0f));
    CHECK(NoRumo(desceParaADireita, Vector2(-1.0f, 0.0f), 300.0f, false) == doctest::Approx(-100.0f));
    CHECK(NoRumo(desceParaADireita, Vector2(-1.0f, 0.0f), 100.0f, true) == doctest::Approx(-100.0f * (1.0f - kPreciso)));
    CHECK(NoRumo(desceParaADireita, Vector2(0.0f, 0.0f), 0.0f, true) == doctest::Approx(0.0f));
    // Ele ainda manda: o escorregao e mais lento que o aluno andando.
    CHECK(kEscorregao < 300.0f);
    CHECK(kRitmo.duracao < kRitmo.periodo);
}

TEST_CASE("Aprendizados: os guardrails barram o que encosta na grade, de fora ou de dentro") {
    using namespace Aprendizados::Guardrails;
    const Vector2 c(300.0f, 500.0f);
    CHECK(Encosta(c, c + Vector2(kRaio + 5.0f, 0.0f), 6.0f));
    CHECK_FALSE(Encosta(c, c + Vector2(kRaio + 7.0f, 0.0f), 6.0f));
    CHECK(Encosta(c, c + Vector2(0.0f, -10.0f), 4.0f));
    CHECK(Encosta(c, c, 0.0f));
    CHECK_FALSE(Encosta(c, c + Vector2(0.0f, -(kRaio + 1.0f)), 0.0f));
    // O trecho do lado do tiro: cada angulo cai num so, e todos aparecem na volta.
    std::set<int> trechos;
    for (int k = 0; k < 360; ++k) {
        const float a = Math::TwoPi * static_cast<float>(k) / 360.0f;
        const int t = Trecho(c, c + Vector2(std::cos(a), std::sin(a)) * 30.0f);
        CHECK(t >= 0);
        CHECK(t < kTrechos);
        trechos.insert(t);
    }
    CHECK(trechos.size() == static_cast<size_t>(kTrechos));
    CHECK(Trecho(c, c + Vector2(10.0f, 0.1f)) == 0);
    CHECK(kBarreiras == 3);
    CHECK(kRitmo.duracao < kRitmo.periodo);
}

TEST_CASE("Aprendizados: na alucinacao, um em cada tres tiros e falso, e o falso se desdobra") {
    using namespace Aprendizados::Alucinacao;
    int falsos = 0;
    for (int n = 0; n < 30; ++n) falsos += Falso(n) ? 1 : 0;
    CHECK(falsos == 10);
    CHECK(Falso(0));
    CHECK_FALSE(Falso(1));
    CHECK_FALSE(Falso(2));
    CHECK(Falso(3));
    CHECK_FALSE(Falso(-3));
    CHECK(Desdobrado(0.0f) == doctest::Approx(0.0f));
    CHECK(Desdobrado(kDesdobrar / 2.0f) == doctest::Approx(0.5f));
    CHECK(Desdobrado(kDesdobrar * 4.0f) == doctest::Approx(1.0f));
    CHECK(kRitmo.duracao < kRitmo.periodo);
}

TEST_CASE("Aprendizados: o snapshot sai depois de 5 s sem levar tiro, e a VM espera 8 s depois de restaurar") {
    using namespace Aprendizados::Snapshot;
    CHECK(kIntervalo == doctest::Approx(5.0f));
    CHECK(kEspera == doctest::Approx(8.0f));
    CHECK(kIntervalo < kEspera);
}

TEST_CASE("Aprendizados: o SELECT junta oito Duvidas, e a nona consulta a coluna do aluno") {
    using namespace Aprendizados::Select;
    // Oito enchem as casas; a nona e a consulta, e as casas recomecam.
    for (int n = 0; n < kCasas; ++n) {
        CAPTURE(n);
        CHECK_FALSE(Consulta(n));
        CHECK(Cheias(n) == n);
    }
    CHECK(Consulta(kCasas));
    CHECK(Cheias(kCasas) == kCasas);
    CHECK_FALSE(Consulta(kCasas + 1));
    CHECK(Cheias(kCasas + 1) == 0);
    CHECK(Consulta(2 * kCasas + 1));
    CHECK_FALSE(Consulta(-1));
    CHECK(Cheias(-3) == 0);
    // A coluna: a meia largura dela, mais o raio de quem esta nela.
    CHECK(NaColuna(300.0f, 300.0f + kMeiaColuna, 0.0f));
    CHECK_FALSE(NaColuna(300.0f, 300.0f + kMeiaColuna + 1.0f, 0.0f));
    CHECK(NaColuna(300.0f, 300.0f - kMeiaColuna - 30.0f, 30.0f));
    CHECK_FALSE(NaColuna(300.0f, 300.0f - kMeiaColuna - 1.0f, -5.0f));
}

TEST_CASE("Aprendizados: o ROLLBACK encolhe ate o fim da transacao") {
    using namespace Aprendizados::Rollback;
    // BEGIN aos 8 s: a moldura cheia, encolhendo ate o fim; fora da transacao, nada.
    CHECK(Resta(kRitmo.primeiro - 0.1f) == doctest::Approx(0.0f));
    CHECK(Resta(kRitmo.primeiro) == doctest::Approx(1.0f));
    CHECK(Resta(kRitmo.primeiro + kRitmo.duracao / 2.0f) == doctest::Approx(0.5f));
    CHECK(Resta(kRitmo.primeiro + kRitmo.duracao + 0.1f) == doctest::Approx(0.0f));
    CHECK(Resta(kRitmo.primeiro + kRitmo.periodo + 1.0f) == doctest::Approx(1.0f - 1.0f / kRitmo.duracao));
}

TEST_CASE("Aprendizados: o DISTINCT deixa um de cada grupo de tiros colados, e o LIMIT nao passa de 16") {
    {
        using namespace Aprendizados::Distinct;
        // Tres colados e um longe: dos colados fica o primeiro, e os outros dois saem por ele.
        const std::vector<Vector2> tiros{Vector2(100.0f, 100.0f), Vector2(110.0f, 105.0f), Vector2(300.0f, 100.0f), Vector2(95.0f, 120.0f)};
        const std::vector<Par> pares = Repetidos(tiros);
        REQUIRE(pares.size() == 2u);
        CHECK(pares[0].fica == 0u);
        CHECK(pares[0].sai == 1u);
        CHECK(pares[1].fica == 0u);
        CHECK(pares[1].sai == 3u);
        // Colado e a menos de kPerto.
        CHECK(Repetidos({Vector2(0.0f, 0.0f), Vector2(kPerto, 0.0f)}).empty());
        CHECK(Repetidos({Vector2(0.0f, 0.0f), Vector2(kPerto - 0.5f, 0.0f)}).size() == 1u);
        CHECK(Repetidos({}).empty());
        // Em fila, cada um se compara com os que ficam: o terceiro, longe do primeiro, fica.
        const std::vector<Par> fila = Repetidos({Vector2(0.0f, 0.0f), Vector2(20.0f, 0.0f), Vector2(40.0f, 0.0f)});
        REQUIRE(fila.size() == 1u);
        CHECK(fila[0].sai == 1u);
    }
    using namespace Aprendizados::Limit;
    CHECK(Passam(0, 5) == 5);
    CHECK(Passam(10, 10) == kLimite - 10);
    CHECK(Passam(kLimite, 3) == 0);
    CHECK(Passam(kLimite + 4, 3) == 0);
    CHECK(Passam(-2, 3) == 3);
    CHECK(Passam(5, -1) == 0);
}

TEST_CASE("Aprendizados: a fila circular liga as bordas do lado, so para quem anda para fora") {
    using namespace Aprendizados::FilaCircular;
    // Encostado na esquerda e andando para a esquerda, sai na direita; e o contrario.
    REQUIRE(Volta(40.0f, -300.0f, 40.0f, 600.0f).has_value());
    CHECK(*Volta(40.0f, -300.0f, 40.0f, 600.0f) == doctest::Approx(600.0f));
    REQUIRE(Volta(600.0f, 300.0f, 40.0f, 600.0f).has_value());
    CHECK(*Volta(600.0f, 300.0f, 40.0f, 600.0f) == doctest::Approx(40.0f));
    CHECK(Volta(40.0f + kEncostado, -300.0f, 40.0f, 600.0f).has_value());
    // Longe da borda, parado nela ou andando para dentro: nada.
    CHECK_FALSE(Volta(41.0f, -300.0f, 40.0f, 600.0f).has_value());
    CHECK_FALSE(Volta(40.0f, 0.0f, 40.0f, 600.0f).has_value());
    CHECK_FALSE(Volta(40.0f, 300.0f, 40.0f, 600.0f).has_value());
    CHECK_FALSE(Volta(600.0f, -300.0f, 40.0f, 600.0f).has_value());
    // Campo sem largura: nao ha outro lado.
    CHECK_FALSE(Volta(100.0f, -300.0f, 100.0f, 100.0f).has_value());
}

TEST_CASE("Aprendizados: a lista encadeada poe os nos em arco por cima, e o no barra o que encosta") {
    using namespace Aprendizados::Lista;
    // Quatro em arco, a kRaio do aluno, por cima dele, da esquerda para a direita e simetricos.
    for (int k = 0; k < kNos; ++k) {
        CAPTURE(k);
        const Vector2 p = Lugar(k, kNos);
        CHECK(p.Length() == doctest::Approx(kRaio));
        CHECK(p.y < 0.0f);
        if (k > 0) CHECK(Lugar(k - 1, kNos).x < p.x);
        const Vector2 espelho = Lugar(kNos - 1 - k, kNos);
        CHECK(espelho.x == doctest::Approx(-p.x));
        CHECK(espelho.y == doctest::Approx(p.y));
    }
    // Sobrando um, ele fica bem em cima.
    CHECK(Lugar(0, 1).x == doctest::Approx(0.0f).epsilon(1e-4));
    CHECK(Lugar(0, 1).y == doctest::Approx(-kRaio));
    // Encosta: o raio do no mais o do tiro.
    CHECK(Encosta(Vector2(0.0f, 0.0f), Vector2(kRaioDoNo + 5.0f, 0.0f), 5.0f));
    CHECK_FALSE(Encosta(Vector2(0.0f, 0.0f), Vector2(kRaioDoNo + 5.5f, 0.0f), 5.0f));
    CHECK(Encosta(Vector2(0.0f, 0.0f), Vector2(kRaioDoNo, 0.0f), -3.0f));
}

TEST_CASE("Aprendizados: a heap leva os sete tiros mais perto no alcance, e cada um fica mais longe que o pai") {
    using namespace Aprendizados::Heap;
    const Vector2 aluno(400.0f, 500.0f);
    std::vector<Vector2> tiros;
    // Dez no alcance, a 10, 20... 100 px, fora de ordem, e dois fora dele.
    for (const int d : {70, 10, 100, 40, 90, 20, 60, 30, 80, 50}) tiros.emplace_back(aluno.x + static_cast<float>(d), aluno.y);
    tiros.emplace_back(aluno.x, aluno.y - kAlcance - 1.0f);
    tiros.emplace_back(aluno.x - kAlcance - 50.0f, aluno.y);
    const std::vector<std::size_t> heap = Montar(aluno, tiros);
    REQUIRE(heap.size() == static_cast<size_t>(kNaHeap));
    for (size_t k = 0; k < heap.size(); ++k) {
        CAPTURE(k);
        CHECK(tiros[heap[k]].x - aluno.x == doctest::Approx(10.0f * static_cast<float>(k + 1)));
    }
    // Em ordem, o vetor ja e uma heap de minimo: a raiz e o mais perto, e cada filho esta mais longe.
    CHECK(Pai(0) == -1);
    CHECK(Pai(1) == 0);
    CHECK(Pai(2) == 0);
    CHECK(Pai(3) == 1);
    CHECK(Pai(6) == 2);
    for (int k = 1; k < static_cast<int>(heap.size()); ++k) {
        const Vector2 filho = tiros[heap[static_cast<size_t>(k)]];
        const Vector2 pai = tiros[heap[static_cast<size_t>(Pai(k))]];
        CHECK((filho - aluno).LengthSq() >= (pai - aluno).LengthSq());
    }
    // Ninguem no alcance: a heap fica vazia, e espera.
    CHECK(Montar(aluno, {Vector2(aluno.x + kAlcance + 1.0f, aluno.y)}).empty());
    CHECK(Montar(aluno, {}).empty());
}

TEST_CASE("Aprendizados: a pilha devolve cheia, ou 10 s depois do primeiro") {
    using namespace Aprendizados::Pilha;
    CHECK_FALSE(Devolve(0, 100.0f));
    CHECK_FALSE(Devolve(3, kPop - 0.1f));
    CHECK(Devolve(3, kPop));
    CHECK_FALSE(Devolve(kMaior - 1, 0.0f));
    CHECK(Devolve(kMaior, 0.0f));
    // Devolvendo, a capivara nao empilha: cheia, ela deixa o aluno descoberto por uns 4 s, mas menos que a
    // metade do pop() do relogio.
    CHECK(static_cast<float>(kMaior) * kEntrePops > 3.0f);
    CHECK(static_cast<float>(kMaior) * kEntrePops < kPop / 2.0f);
}

TEST_CASE("Aprendizados: o pipeline enche um estagio por Duvida, ate os cinco") {
    using namespace Aprendizados::Pipeline;
    int estagios = 0;
    for (int k = 1; k <= kEstagios + 2; ++k) {
        CAPTURE(k);
        estagios = Encher(estagios);
        CHECK(estagios == std::min(k, kEstagios));
    }
    CHECK(Encher(-3) == 0);
    CHECK(std::string(Estagio(0)) == "IF");
    CHECK(std::string(Estagio(2)) == "EX");
    CHECK(std::string(Estagio(kEstagios - 1)) == "WB");
    CHECK(std::string(Estagio(kEstagios)).empty());
    CHECK(std::string(Estagio(-1)).empty());
}

TEST_CASE("Aprendizados: o pipeline cheio puxa uma Duvida a mais a cada duas, e a bolha e o hazard o esvaziam") {
    using namespace Aprendizados::Pipeline;
    Estado e;
    // Enchendo, nenhuma puxa, nem a que enche; dali em diante, uma sim, uma nao.
    std::vector<bool> puxou;
    for (int k = 0; k < kEstagios + 4; ++k) puxou.push_back(Duvida(e));
    CHECK(puxou == std::vector<bool>{false, false, false, false, false, true, false, true, false});
    CHECK(e.estagios == kEstagios);
    // Cheio, kFator vezes as Duvidas de sempre.
    int extras = 0;
    for (int k = 0; k < 100; ++k) extras += Duvida(e) ? 1 : 0;
    CHECK(static_cast<float>(100 + extras) == doctest::Approx(100.0f * kFator));

    // A bolha: kBolha sem Duvida esvazia um estagio, e a conta das que puxam recomeca.
    SemDuvida(e, kBolha * 0.5f);
    CHECK(e.estagios == kEstagios);
    SemDuvida(e, kBolha * 0.6f);
    CHECK(e.estagios == kEstagios - 1);
    CHECK(e.cheias == 0);
    // A Duvida zera o tempo da bolha; a que enche de novo nao puxa, e a seguinte sim.
    SemDuvida(e, kBolha * 0.9f);
    CHECK_FALSE(Duvida(e));
    CHECK(e.estagios == kEstagios);
    SemDuvida(e, kBolha * 0.9f);
    CHECK(e.estagios == kEstagios);
    CHECK(Duvida(e));
    // Uma bolha atras da outra, ate esvaziar; vazio, o tempo sem Duvida nao conta.
    for (int k = 0; k < kEstagios + 2; ++k) SemDuvida(e, kBolha);
    CHECK(e.estagios == 0);
    CHECK(e.semDuvida == doctest::Approx(0.0f));

    // Levar tiro: o hazard esvazia tudo (flush); vazio, nao ha o que esvaziar.
    for (int k = 0; k < 3; ++k) Duvida(e);
    CHECK(Hazard(e));
    CHECK(e.estagios == 0);
    CHECK(e.cheias == 0);
    CHECK_FALSE(Hazard(e));
}

TEST_CASE("Aprendizados: a predicao de desvio mira uma Duvida em quatro no encontro com o professor") {
    using namespace Aprendizados::Predicao;
    CHECK_FALSE(Preve(0));
    CHECK_FALSE(Preve(1));
    CHECK_FALSE(Preve(2));
    CHECK(Preve(3));
    CHECK_FALSE(Preve(4));
    CHECK(Preve(7));
    CHECK_FALSE(Preve(-1));
    const Vector2 de(400.0f, 600.0f);
    const Vector2 alvo(400.0f, 200.0f);
    // Parado, o encontro e onde ele esta.
    const Vector2 parado = Encontro(de, alvo, Vector2::Zero, 800.0f);
    CHECK(parado.x == doctest::Approx(alvo.x));
    CHECK(parado.y == doctest::Approx(alvo.y));
    // Andando de lado: a Duvida e ele chegam juntos ao encontro.
    const Vector2 v(150.0f, 0.0f);
    const float rapidez = 800.0f;
    const Vector2 e = Encontro(de, alvo, v, rapidez);
    CHECK(e.x > alvo.x);
    CHECK(e.y == doctest::Approx(alvo.y));
    CHECK((e - de).Length() / rapidez == doctest::Approx((e.x - alvo.x) / v.x).epsilon(0.001));
    // Fugindo mais rapido que ela: sem encontro, mira onde ele esta.
    const Vector2 foge = Encontro(de, alvo, Vector2(0.0f, -2000.0f), rapidez);
    CHECK(foge.x == doctest::Approx(alvo.x));
    CHECK(foge.y == doctest::Approx(alvo.y));
}

TEST_CASE("Aprendizados: a predicao mede a velocidade do professor pela media de um quarto de segundo") {
    using namespace Aprendizados::Predicao;
    // Andando a 125 px/s de lado, a media sobe um pouco a cada quadro, e em um segundo chega perto,
    // sem passar.
    const float dt = 1.0f / 60.0f;
    const Vector2 passo(125.0f * dt, 0.0f);
    Vector2 media = Media(Vector2::Zero, passo, dt);
    CHECK(media.x == doctest::Approx(125.0f * dt / kMedia));
    for (int k = 1; k < 60; ++k) media = Media(media, passo, dt);
    CHECK(media.x > 0.95f * 125.0f);
    CHECK(media.x < 125.0f);
    CHECK(media.y == doctest::Approx(0.0f));
    // Um quadro tao longo quanto a media: so o passo dele conta.
    const Vector2 longo = Media(Vector2(10.0f, 0.0f), Vector2(0.0f, 30.0f), kMedia);
    CHECK(longo.x == doctest::Approx(0.0f));
    CHECK(longo.y == doctest::Approx(30.0f / kMedia));
    // O salto (o professor sumiu e apareceu) recomeca do zero; sem tempo, nada muda.
    const Vector2 salto = Media(Vector2(100.0f, 0.0f), Vector2(kSalto + 1.0f, 0.0f), dt);
    CHECK(salto.x == doctest::Approx(0.0f));
    const Vector2 semTempo = Media(Vector2(100.0f, 0.0f), Vector2(5.0f, 0.0f), 0.0f);
    CHECK(semTempo.x == doctest::Approx(100.0f));
}

TEST_CASE("Aprendizados: o ECC arma aos 6 s, corrige um acerto e arma de novo 15 s depois") {
    using namespace Aprendizados::Ecc;
    CHECK_FALSE(Armado(kPrimeiro - 0.1f, -1.0f));
    CHECK(Armado(kPrimeiro, -1.0f));
    // Corrigiu aos 20 s: desarmado ate os 35.
    CHECK_FALSE(Armado(20.0f, 20.0f));
    CHECK_FALSE(Armado(20.0f + kRecarga - 0.1f, 20.0f));
    CHECK(Armado(20.0f + kRecarga, 20.0f));
    // A barra: enchendo ate armar, cheia armado, acesa enquanto o bit volta, e enchendo de novo.
    CHECK_FALSE(EmT(kPrimeiro / 2.0f, -1.0f).agindo);
    CHECK(EmT(kPrimeiro / 2.0f, -1.0f).cheia == doctest::Approx(0.5f));
    CHECK(EmT(kPrimeiro + 3.0f, -1.0f).cheia == doctest::Approx(1.0f));
    CHECK(EmT(20.0f + kCorrigindo / 2.0f, 20.0f).agindo);
    CHECK(EmT(20.0f + kCorrigindo / 2.0f, 20.0f).cheia == doctest::Approx(0.5f));
    const Aprendizados::Recarga depois = EmT(20.0f + kCorrigindo + 1.0f, 20.0f);
    CHECK_FALSE(depois.agindo);
    CHECK(depois.cheia > 0.0f);
    CHECK(depois.cheia < 1.0f);
}

TEST_CASE("Aprendizados: letra grega so nos rotulos da previa, que sao escritos com a fonte do placar") {
    // A fonte dos outros textos nao tem o desenho delas: sairia um quadradinho no lugar.
    for (const Aprendizados::Descricao& d : Aprendizados::Catalogo()) {
        CAPTURE(d.chave);
        CHECK_FALSE(TemLetraGrega(d.nome));
        CHECK_FALSE(TemLetraGrega(d.linha));
        CHECK_FALSE(TemLetraGrega(d.conta));
        if (Aprendizados::Combos::E(d.id)) continue;
        for (float t = 0.0f; t < Aprendizados::kCicloDaPrevia; t += 0.05f) {
            CAPTURE(t);
            CHECK_FALSE(TemLetraGrega(Aprendizados::Previa(d.id, t).legenda));
        }
    }
}

TEST_CASE("Aprendizados: a previa de cada um tem desenho e legenda o ciclo inteiro, dentro do campo") {
    for (const Aprendizados::Descricao& d : Aprendizados::Catalogo()) {
        // O combo nao tem carta, nem previa: vem junto com a terceira da classe (S12).
        if (Aprendizados::Combos::E(d.id)) continue;
        std::set<std::string> legendas;
        for (float t = 0.0f; t < Aprendizados::kCicloDaPrevia; t += 0.05f) {
            CAPTURE(d.chave);
            CAPTURE(t);
            const Aprendizados::Quadro q = Aprendizados::Previa(d.id, t);
            CHECK(!q.legenda.empty());
            // Numa linha da carta cabem umas 46 letras; a segunda linha cairia em cima do texto dela.
            CHECK(std::count_if(q.legenda.begin(), q.legenda.end(),
                                [](const char c) { return (static_cast<unsigned char>(c) & 0xC0u) != 0x80u; }) <= 46);
            legendas.insert(q.legenda);
            CHECK(q.pontos.size() >= 2);
            CHECK(static_cast<int>(q.rotulos.size()) <= Aprendizados::kRotulos);
            const bool temAluno = std::any_of(q.pontos.begin(), q.pontos.end(), [](const auto& p) {
                return p.marca == Aprendizados::Marca::Aluno;
            });
            CHECK(temAluno);
            for (const auto& p : q.pontos) {
                CHECK(p.x >= -0.05f);
                CHECK(p.x <= 1.05f);
                CHECK(p.y >= -0.05f);
                CHECK(p.y <= 1.05f);
            }
            // O traco tambem: o que sai do campo passa por cima do resto da carta.
            const auto noCampo = [](const float x, const float y) {
                return x >= -0.05f && x <= 1.05f && y >= -0.05f && y <= 1.05f;
            };
            CHECK(std::all_of(q.tracos.begin(), q.tracos.end(), [&](const auto& traco) {
                return noCampo(traco.x0, traco.y0) && noCampo(traco.x1, traco.y1);
            }));
        }
        // A previa conta uma historia: a legenda muda pelo menos uma vez no ciclo.
        CAPTURE(d.chave);
        CHECK(legendas.size() >= 2u);
        // E volta ao comeco a cada ciclo.
        CHECK(Aprendizados::Previa(d.id, 0.3f).legenda ==
              Aprendizados::Previa(d.id, 0.3f + Aprendizados::kCicloDaPrevia).legenda);
    }
}

TEST_CASE("Semestre: cada prova aprovada deixa uma escolha, e a ultima nao") {
    std::vector<Semestre::Prova> provas(3);
    for (int k = 0; k < 3; ++k) provas[static_cast<size_t>(k)].materia = k;
    Semestre::Andamento a(provas);
    CHECK_FALSE(a.EscolhaPendente());
    CHECK(a.ProvaDaEscolha() == nullptr);
    a.Registrar(75.0f);
    REQUIRE(a.EscolhaPendente());
    REQUIRE(a.ProvaDaEscolha() != nullptr);
    CHECK(a.ProvaDaEscolha()->materia == 0);
    a.Escolher(Id::Snapshot);
    CHECK_FALSE(a.EscolhaPendente());
    CHECK(a.Caderno().Tem(Id::Snapshot));
    // Escolher sem escolha pendente nao muda nada.
    a.Escolher(Id::Overclock);
    CHECK_FALSE(a.Caderno().Tem(Id::Overclock));
    CHECK(a.Caderno().Itens().size() == 1u);
    a.Registrar(80.0f);
    CHECK(a.EscolhaPendente());
    a.PularEscolha();
    CHECK_FALSE(a.EscolhaPendente());
    // A ultima: o semestre acabou, e nao ha para onde levar.
    a.Registrar(90.0f);
    CHECK(a.Concluido());
    CHECK_FALSE(a.EscolhaPendente());

    // Reprovar tambem acaba sem escolha.
    Semestre::Andamento b(provas);
    b.Registrar(50.0f);
    CHECK_FALSE(b.EscolhaPendente());

    // O caderno de comeco (a simulacao) vem junto, e nao conta como escolha.
    Aprendizados::Caderno pronto;
    pronto.Aprender(Id::Overclock);
    Semestre::Andamento c(provas, pronto);
    CHECK(c.Caderno().Tem(Id::Overclock));
    CHECK_FALSE(c.EscolhaPendente());
}

TEST_CASE("Aprendizados: o caderno escrito em chaves, e lido de volta") {
    Aprendizados::Caderno c;
    CHECK(Aprendizados::Chaves(c).empty());
    c.Aprender(Id::Overclock);
    c.Aprender(Id::ArvoreDeBusca);
    c.Aprender(Id::Overclock);
    c.Aprender(Id::Guardrails);
    // Uma chave por aprendizado, na ordem em que cada um foi aprendido.
    const std::string chaves = Aprendizados::Chaves(c);
    CHECK(chaves == "overclock,arvore,guardrails");
    CHECK(Aprendizados::LerChaves(chaves).Itens() == c.Itens());
    // O que nao e chave de nada volta para quem leu; a repetida conta uma vez.
    std::vector<std::string> desconhecidas;
    const Aprendizados::Caderno meio = Aprendizados::LerChaves("snapshot,,voar,snapshot,alucinacao", &desconhecidas);
    CHECK(meio.Itens() == std::vector<Id>{Id::Snapshot, Id::Alucinacao});
    CHECK(desconhecidas == std::vector<std::string>{"voar"});
    CHECK(Aprendizados::LerChaves("").Vazio());
    // Todas as chaves do catalogo se leem.
    for (const Aprendizados::Descricao& d : Aprendizados::Catalogo()) CHECK(Aprendizados::LerChaves(d.chave).Tem(d.id));
}

TEST_CASE("Aprendizados: tres da mesma classe dao o combo dela, que vem junto com a terceira") {
    namespace C = Aprendizados::Combos;
    using Aprendizados::Tipo;
    // Um combo por classe, sem materia, da classe dele.
    for (const Tipo tipo : {Tipo::Tiro, Tipo::Movimento, Tipo::Defesa, Tipo::Campo, Tipo::PontoExtra}) {
        CAPTURE(Lugar(tipo));
        CHECK(C::E(C::Do(tipo)));
        CHECK(Aprendizados::Da(C::Do(tipo)).tipo == tipo);
        CHECK(Aprendizados::Da(C::Do(tipo)).materia.empty());
    }
    CHECK(C::Do(Tipo::Tiro) == Id::Compilacao);
    CHECK(C::Do(Tipo::Movimento) == Id::Cache);
    CHECK(C::Do(Tipo::Defesa) == Id::Redundancia);
    CHECK(C::Do(Tipo::Campo) == Id::Interrupcao);
    CHECK(C::Do(Tipo::PontoExtra) == Id::Overflow);
    CHECK_FALSE(C::E(Id::Select));
    CHECK_FALSE(C::E(Id::Snapshot));

    Aprendizados::Caderno c;
    CHECK(C::Etiqueta(c, Tipo::Tiro) == "TIRO 0/3");
    // Dois de tiro e um de movimento: a etiqueta conta quantos o aluno ja tem.
    CHECK_FALSE(C::Aprender(c, Id::Select).has_value());
    CHECK_FALSE(C::Aprender(c, Id::Indice).has_value());
    CHECK_FALSE(C::Aprender(c, Id::Pipeline).has_value());
    CHECK(C::DaClasse(c, Tipo::Tiro) == 2);
    CHECK(C::DaClasse(c, Tipo::Movimento) == 1);
    CHECK(C::DaClasse(c, Tipo::Defesa) == 0);
    CHECK(C::Etiqueta(c, Tipo::Tiro) == "TIRO 2/3");
    CHECK(C::Etiqueta(c, Tipo::Movimento) == "MOVIMENTO 1/3");
    // A terceira de tiro fecha a classe; a de outra classe, a que ele ja tem e o combo, nao.
    CHECK(C::Fecha(c, Id::Agentes) == Id::Compilacao);
    CHECK(C::Fecha(c, Id::Predicao) == Id::Compilacao);
    CHECK_FALSE(C::Fecha(c, Id::Gradiente).has_value());
    CHECK_FALSE(C::Fecha(c, Id::Select).has_value());
    CHECK_FALSE(C::Fecha(c, Id::Compilacao).has_value());
    // Aprendida, o combo vem junto, logo depois dela - e nao conta na classe.
    CHECK(C::Aprender(c, Id::Agentes) == Id::Compilacao);
    CHECK(c.Itens() == std::vector<Id>{Id::Select, Id::Indice, Id::Pipeline, Id::Agentes, Id::Compilacao});
    CHECK(C::DaClasse(c, Tipo::Tiro) == 3);
    CHECK(C::Etiqueta(c, Tipo::Tiro) == "TIRO 3/3");
    // A quarta de tiro ja nao fecha nada, e a etiqueta para em 3/3.
    CHECK_FALSE(C::Fecha(c, Id::Predicao).has_value());
    CHECK_FALSE(C::Aprender(c, Id::Predicao).has_value());
    CHECK(c.Itens().size() == 6u);
    CHECK(C::DaClasse(c, Tipo::Tiro) == 4);
    CHECK(C::Etiqueta(c, Tipo::Tiro) == "TIRO 3/3");
    // O combo se escreve em chaves como os outros: a simulacao mede com e sem ele (S10).
    CHECK(Aprendizados::Chaves(c) == "select,indice,pipeline,agentes,compilacao,predicao");
    CHECK(Aprendizados::LerChaves(Aprendizados::Chaves(c)).Itens() == c.Itens());
    // Quem ja tem o combo (pela linha de comando) nao o ganha de novo; o de outra classe nao conta.
    CHECK_FALSE(C::Fecha(Aprendizados::LerChaves("rollback,redundancia,lista"), Id::Heap).has_value());
    CHECK(C::Fecha(Aprendizados::LerChaves("rollback,interrupcao,lista"), Id::Heap) == Id::Redundancia);
    // Nenhuma materia oferece o combo em carta.
    CHECK(Aprendizados::DaMateria("").empty());
    // Cada classe fecha o dela.
    Aprendizados::Caderno defesa = Aprendizados::LerChaves("rollback,lista");
    CHECK(C::Aprender(defesa, Id::Ecc) == Id::Redundancia);
    Aprendizados::Caderno campo = Aprendizados::LerChaves("distinct,limit");
    CHECK(C::Aprender(campo, Id::Hlt) == Id::Interrupcao);
    Aprendizados::Caderno movimento = Aprendizados::LerChaves("indice,fila");
    CHECK(C::Aprender(movimento, Id::Overclock) == Id::Cache);
    Aprendizados::Caderno pontoExtra = Aprendizados::LerChaves("trigger,realloc");
    CHECK(C::Etiqueta(pontoExtra, Tipo::PontoExtra) == "PONTO EXTRA 2/3");
    CHECK(C::Aprender(pontoExtra, Id::Dma) == Id::Overflow);
}

TEST_CASE("Aprendizados: as classes que cada plano de semestre deixa fechar") {
    namespace C = Aprendizados::Combos;
    using Aprendizados::Tipo;
    const std::vector<Tipo> todas{Tipo::Tiro, Tipo::Movimento, Tipo::Defesa, Tipo::Campo, Tipo::PontoExtra};
    // Um semestre inteiro: sete materias com poderes antes da ultima - fecham todas.
    CHECK(C::Possiveis({"INF220", "INF332", "INF250", "INF110", "INF420", "INF425", "INF451", "INF429"}) == todas);
    // So uma materia com poderes antes da ultima - nenhuma. A INF 491 e a INF 429 nao tem poder no
    // catalogo nem no plano (secao 5.2).
    CHECK(C::Possiveis({"INF213", "INF491", "INF429", "INF491", "INF429", "INF110"}).empty());
    // Duas nao bastam: kParaCombo e 3.
    CHECK(C::Possiveis({"INF213", "INF340", "INF491", "INF429", "INF491", "INF110"}).empty());
    // A ultima prova nao deixa escolha: a terceira materia com poderes nela nao conta.
    CHECK(C::Possiveis({"INF220", "INF250", "INF420"}).empty());
    CHECK(C::Possiveis({"INF220", "INF250", "INF420", "INF110"}) == todas);
    // A INF 451 tem os cinco (passo 12): com outras duas, fecham todas.
    CHECK(C::Possiveis({"INF451", "INF220", "INF213", "INF110"}) == todas);
    CHECK(C::Possiveis({}).empty());
}

TEST_CASE("Aprendizados: a Duvida compilada vale uma por poder de tiro, e o cache acha o lugar mais livre") {
    using Aprendizados::Caderno;
    // A compilacao vale uma Duvida por poder de tiro do caderno, e no minimo tres.
    CHECK(Aprendizados::Compilacao::Vale(Caderno{}) == 3);
    CHECK(Aprendizados::Compilacao::Vale(Aprendizados::LerChaves("select,pipeline,agentes,compilacao")) == 3);
    CHECK(Aprendizados::Compilacao::Vale(Aprendizados::LerChaves("select,pipeline,agentes,compilacao,predicao")) == 4);

    namespace K = Aprendizados::Cache;
    // O lugar mais livre: o que tem menos tiros em volta; no empate, o mais novo (o ultimo).
    const std::vector<Vector2> lugares{Vector2(0.0f, 0.0f), Vector2(500.0f, 0.0f), Vector2(1000.0f, 0.0f)};
    CHECK(K::MaisLivre(lugares, {Vector2(10.0f, 0.0f), Vector2(510.0f, 0.0f)}) == 2);
    CHECK(K::MaisLivre(lugares, {Vector2(990.0f, 0.0f), Vector2(1010.0f, 0.0f), Vector2(500.0f, 30.0f)}) == 0);
    CHECK(K::MaisLivre(lugares, {}) == 2);
    CHECK(K::MaisLivre({}, {Vector2(0.0f, 0.0f)}) == -1);
    // O cache hit vai ao mais livre entre os lugares longe de onde o tiro pegou: o perto fica de fora,
    // mesmo sendo o mais novo e o mais livre.
    const Vector2 aqui(100.0f, 100.0f);
    const std::vector<Vector2> guardados{Vector2(100.0f + K::kLonge - 1.0f, 100.0f),
                                         Vector2(100.0f + K::kLonge + 50.0f, 100.0f),
                                         Vector2(100.0f - K::kLonge - 10.0f, 100.0f)};
    CHECK(K::Destino(guardados, aqui, {}) == 2);
    CHECK(K::Destino(guardados, aqui, {Vector2(20.0f, 100.0f)}) == 1);
    CHECK(K::Destino(guardados, aqui, {Vector2(20.0f, 100.0f), Vector2(220.0f, 100.0f)}) == 2);
    CHECK(K::Destino({Vector2(100.0f + K::kLonge, 100.0f)}, aqui, {}) == 0);
    CHECK(K::Destino({guardados[0]}, aqui, {}) == -1);
    CHECK(K::Destino({}, aqui, {}) == -1);
    // Arma aos 6 s, e de novo 10 s depois de cada hit; a barra enche ate armar.
    CHECK_FALSE(K::Armado(K::kPrimeiro - 0.01f, -1.0f));
    CHECK(K::Armado(K::kPrimeiro, -1.0f));
    CHECK_FALSE(K::Armado(20.0f + K::kRecarga - 0.01f, 20.0f));
    CHECK(K::Armado(20.0f + K::kRecarga, 20.0f));
    CHECK(K::EmT(K::kPrimeiro / 2.0f, -1.0f).cheia == doctest::Approx(0.5f));
    CHECK(K::EmT(20.0f + K::kRecarga / 2.0f, 20.0f).cheia == doctest::Approx(0.5f));
    CHECK(K::EmT(40.0f, 20.0f).cheia == doctest::Approx(1.0f));
}

TEST_CASE("Aprendizados: a carta da troca e outra da materia, que o aluno nao tem e que nao esta na mesa") {
    Aprendizados::Caderno caderno;
    caderno.Aprender(Id::Pilha);
    std::set<Id> sairam;
    for (std::uint32_t semente = 1; semente <= 200; ++semente) {
        CAPTURE(semente);
        const std::vector<Id> mesa = Aprendizados::Cartas(caderno, "INF213", semente);
        const std::optional<Id> nova = Aprendizados::CartaDaTroca(caderno, "INF213", semente, mesa);
        REQUIRE(nova.has_value());
        CHECK(Aprendizados::Da(*nova).materia == "INF213");
        CHECK(*nova != Id::Pilha);
        CHECK(std::find(mesa.begin(), mesa.end(), *nova) == mesa.end());
        // A mesma semente, a mesma carta.
        CHECK(Aprendizados::CartaDaTroca(caderno, "INF213", semente, mesa) == nova);
        sairam.insert(*nova);
    }
    CHECK(sairam.size() == 5u);
    // Com a materia inteira na mesa ou no caderno, nao ha outra.
    CHECK_FALSE(Aprendizados::CartaDaTroca({}, "INF213", 1u, Aprendizados::DaMateria("INF213")).has_value());
}

TEST_CASE("Semestre: uma troca por escolha, de cada aluno, e so com escolha pendente") {
    const std::vector<Semestre::Prova> provas(4);
    Semestre::Andamento a(provas, std::vector<Aprendizados::Caderno>(2));
    CHECK(a.Trocas(0) == 0);
    a.Trocar(0);   // sem escolha, nada
    a.Registrar(80.0f);
    CHECK(a.Trocas(0) == Semestre::kTrocas);
    a.Trocar(0);
    CHECK(a.Trocas(0) == Semestre::kTrocas - 1);
    CHECK(a.Trocas(1) == Semestre::kTrocas);
    for (int k = 0; k < 5; ++k) a.Trocar(0);
    CHECK(a.Trocas(0) == 0);
    a.Escolher(Id::Heap, 0);
    a.PularEscolha(1);
    CHECK(a.Trocas(0) == 0);
    a.Registrar(80.0f);
    CHECK(a.Trocas(0) == (Semestre::kTrocasVoltamACadaEscolha ? Semestre::kTrocas : 0));
    CHECK(a.Trocas(1) == Semestre::kTrocas);
    CHECK(a.Trocas(7) == 0);
    CHECK(Semestre::SementeDaTroca(5u, 1) != Semestre::SementeDaTroca(5u, 2));
    CHECK(Semestre::SementeDaTroca(5u, 1) != 5u);
}

TEST_CASE("Semestre: cada escolha tem a sua semente, presa na do semestre") {
    std::set<std::uint32_t> sementes;
    for (int etapa = 0; etapa < 7; ++etapa) {
        CAPTURE(etapa);
        sementes.insert(Semestre::SementeDaEscolha(1234u, etapa));
        CHECK(Semestre::SementeDaEscolha(1234u, etapa) == Semestre::SementeDaEscolha(1234u, etapa));
        CHECK(Semestre::SementeDaEscolha(1234u, etapa) != Semestre::SementeDaEscolha(1235u, etapa));
        CHECK(Semestre::SementeDaEscolha(1234u, etapa) != Semestre::SementeDaProva(1234u, etapa));
    }
    CHECK(sementes.size() == 7u);
}

TEST_CASE("Semestre: o piloto escolhe em rodizio entre as cartas sorteadas, ou a ultima que houver") {
    CHECK(Semestre::CartaDoPiloto(0, 3) == 0);
    CHECK(Semestre::CartaDoPiloto(1, 3) == 1);
    CHECK(Semestre::CartaDoPiloto(2, 3) == 2);
    CHECK(Semestre::CartaDoPiloto(3, 3) == 0);
    CHECK(Semestre::CartaDoPiloto(4, 3) == 1);
    CHECK(Semestre::CartaDoPiloto(2, 2) == 1);
    CHECK(Semestre::CartaDoPiloto(1, 1) == 0);
    CHECK(Semestre::CartaDoPiloto(0, 0) == -1);

    // A INF 420 em cada etapa: a carta do rodizio entre as tres sorteadas na escolha daquela etapa.
    for (const std::uint32_t semente : {1u, 7u, 99u}) {
        for (int etapa = 0; etapa < 3; ++etapa) {
            CAPTURE(semente);
            CAPTURE(etapa);
            std::vector<std::string> codigos(static_cast<size_t>(etapa), "INF491");
            codigos.emplace_back("INF420");
            codigos.emplace_back("INF213");
            const std::vector<Id> cartas = CartasDe("INF420", Semestre::SementeDaEscolha(semente, etapa));
            REQUIRE(cartas.size() == 3u);
            CHECK(Semestre::CadernoDoPiloto(codigos, etapa + 1, semente).Itens() ==
                  std::vector<Id>{cartas[static_cast<size_t>(etapa)]});
        }
    }
}

TEST_CASE("Semestre: o caderno do piloto e o das escolhas da tela, na carta do rodizio") {
    // A segunda prova e de uma materia ainda sem poderes (a INF 491, optativa): ela nao deixa escolha.
    const std::vector<std::string> codigos{"INF213", "INF491", "INF250", "INF420", "INF451", "INF429"};
    std::vector<Semestre::Prova> provas(codigos.size());
    for (size_t k = 0; k < provas.size(); ++k) provas[k].materia = static_cast<int>(k);
    const std::vector<Id> daIa = Aprendizados::DaMateria("INF420");
    std::set<Id> daIaNoCaderno;
    for (const std::uint32_t semente : {1u, 7u, 20u, 4242u}) {
        CAPTURE(semente);
        CHECK(Semestre::CadernoDoPiloto(codigos, 0, semente).Vazio());
        // O semestre jogado: aprovado em cada prova, e a carta do rodizio das que a tela mostraria
        // (Game::CartasDoSemestre: o sorteio preso na semente do semestre e na prova que deu a escolha).
        Semestre::Andamento a(provas);
        for (int aprovadas = 1; aprovadas <= 5; ++aprovadas) {
            a.Registrar(75.0f);
            REQUIRE(a.EscolhaPendente());
            const int k = a.Feitas() - 1;
            const std::vector<Id> cartas = Aprendizados::Cartas(a.Caderno(), codigos[static_cast<size_t>(k)],
                                                                Semestre::SementeDaEscolha(semente, k),
                                                                Semestre::MateriasAFrente(codigos, k));
            const int qual = Semestre::CartaDoPiloto(k, static_cast<int>(cartas.size()));
            if (qual >= 0) a.Escolher(cartas[static_cast<size_t>(qual)]);
            else a.PularEscolha();
            CHECK(Semestre::CadernoDoPiloto(codigos, aprovadas, semente).Itens() == a.Caderno().Itens());
        }
        // A ultima prova nao deixa escolha: aprovado nas seis, sao as mesmas.
        CHECK(Semestre::CadernoDoPiloto(codigos, 6, semente).Itens() == a.Caderno().Itens());
        // Um de cada materia que tem: um dos seis da INF 213, da INF 250, da INF 420 e da INF 451 (o
        // combo que a escolha fechar vem junto, e nao conta).
        std::vector<Id> itens;
        for (const Id id : a.Caderno().Itens()) {
            if (!Aprendizados::Combos::E(id)) itens.push_back(id);
        }
        REQUIRE(itens.size() == 4u);
        CHECK(Aprendizados::Da(itens[0]).materia == "INF213");
        CHECK(Aprendizados::Da(itens[1]).materia == "INF250");
        CHECK(std::find(daIa.begin(), daIa.end(), itens[2]) != daIa.end());
        CHECK(Aprendizados::Da(itens[3]).materia == "INF451");
        daIaNoCaderno.insert(itens[2]);
    }
    // O sorteio muda de semestre para semestre: o piloto nao leva sempre o mesmo da INF 420.
    CHECK(daIaNoCaderno.size() >= 2u);
    CHECK(Semestre::CadernoDoPiloto({}, 3, 1u).Vazio());
}

TEST_CASE("Semestre: a escolha que fecha a classe traz o combo junto, e ele nao conta como escolha") {
    std::vector<Semestre::Prova> provas(5);
    for (int k = 0; k < 5; ++k) provas[static_cast<size_t>(k)].materia = k;
    Semestre::Andamento a(provas);
    for (const Id id : {Id::Select, Id::Pipeline}) {
        a.Registrar(75.0f);
        a.Escolher(id);
    }
    CHECK_FALSE(a.Caderno().Tem(Id::Compilacao));
    a.Registrar(75.0f);
    a.Escolher(Id::Agentes);
    CHECK(a.Caderno().Itens() == std::vector<Id>{Id::Select, Id::Pipeline, Id::Agentes, Id::Compilacao});
    CHECK_FALSE(a.EscolhaPendente());
    a.Registrar(75.0f);
    CHECK(a.EscolhaPendente());
    a.Escolher(Id::Predicao);
    CHECK(a.Caderno().Itens().size() == 5u);
}

TEST_CASE("Semestre: o piloto que monta build fica com a carta da classe que ele mais tem") {
    using Aprendizados::LerChaves;
    CHECK(Semestre::CartaDoMontador(Aprendizados::Caderno{}, {}) == -1);
    // Sem nada, a primeira; com um de tiro, a de tiro.
    CHECK(Semestre::CartaDoMontador(Aprendizados::Caderno{}, {Id::Select, Id::Indice, Id::Rollback}) == 0);
    CHECK(Semestre::CartaDoMontador(LerChaves("agentes"), {Id::Indice, Id::Select, Id::Rollback}) == 1);
    // Dois de defesa e um de tiro: a de defesa.
    CHECK(Semestre::CartaDoMontador(LerChaves("agentes,lista,heap"), {Id::Select, Id::Rollback}) == 1);
    // No empate, a primeira; e o combo nao conta na classe.
    CHECK(Semestre::CartaDoMontador(LerChaves("agentes,gradiente"), {Id::Indice, Id::Select}) == 0);
    CHECK(Semestre::CartaDoMontador(LerChaves("compilacao,gradiente"), {Id::Select, Id::Indice}) == 1);

    // O semestre jogado pelo montador: as mesmas cartas da tela, e o caderno dele e o das escolhas. Tres
    // materias com poderes, e tres provas ainda sem (as optativas): no maximo um combo.
    const std::vector<std::string> codigos{"INF220", "INF491", "INF250", "INF420", "INF429", "INF491"};
    std::vector<Semestre::Prova> provas(codigos.size());
    for (size_t k = 0; k < provas.size(); ++k) provas[k].materia = static_cast<int>(k);
    for (const std::uint32_t semente : {1u, 7u, 20u, 4242u}) {
        CAPTURE(semente);
        Semestre::Andamento a(provas);
        for (int aprovadas = 1; aprovadas <= 5; ++aprovadas) {
            a.Registrar(75.0f);
            REQUIRE(a.EscolhaPendente());
            const int k = a.Feitas() - 1;
            const std::vector<Id> cartas = Aprendizados::Cartas(a.Caderno(), codigos[static_cast<size_t>(k)],
                                                                Semestre::SementeDaEscolha(semente, k),
                                                                Semestre::MateriasAFrente(codigos, k));
            const int qual = Semestre::CartaDoMontador(a.Caderno(), cartas);
            if (qual >= 0) a.Escolher(cartas[static_cast<size_t>(qual)]);
            else a.PularEscolha();
            CHECK(Semestre::CadernoDoPiloto(codigos, aprovadas, semente, Semestre::Escolha::Montador).Itens() ==
                  a.Caderno().Itens());
        }
    }
    // Montando, ele fecha combo bem mais que o rodizio; e o combo vem logo depois da terceira.
    int montador = 0;
    int rodizio = 0;
    for (std::uint32_t semente = 1; semente <= 60; ++semente) {
        CAPTURE(semente);
        const Aprendizados::Caderno m = Semestre::CadernoDoPiloto(codigos, 5, semente, Semestre::Escolha::Montador);
        const Aprendizados::Caderno r = Semestre::CadernoDoPiloto(codigos, 5, semente);
        if (m.Itens().size() == 4u) {
            ++montador;
            const Aprendizados::Tipo tipo = Aprendizados::Da(m.Itens()[0]).tipo;
            CHECK(m.Itens()[3] == Aprendizados::Combos::Do(tipo));
            CHECK(Aprendizados::Combos::DaClasse(m, tipo) == 3);
        } else {
            CHECK(m.Itens().size() == 3u);
        }
        if (r.Itens().size() == 4u) ++rodizio;
    }
    MESSAGE("combos em 60 semestres: montador " << montador << ", rodizio " << rodizio);
    CHECK(montador > rodizio);
    CHECK(montador >= 15);
}

TEST_CASE("Semestre: a tela diz o que o aluno aprendeu") {
    Aprendizados::Caderno c;
    CHECK(QuadroDoSemestre::Caderno(c) == "Cada prova aprovada vale um aprendizado.");
    c.Aprender(Id::Overclock);
    c.Aprender(Id::ArvoreDeBusca);
    c.Aprender(Id::ArvoreDeBusca);
    CHECK(QuadroDoSemestre::Caderno(c) == "Aprendizados: overclock, árvore de busca.");
    // O combo diz que e combo.
    c.Aprender(Id::Select);
    Aprendizados::Combos::Aprender(c, Id::Agentes);
    CHECK(QuadroDoSemestre::Caderno(c) ==
          "Aprendizados: overclock, árvore de busca, SELECT, agentes, compilação (combo).");
    // As conexoes, numa linha so delas, com as duas pecas.
    Aprendizados::Caderno d;
    d.Aprender(Id::Guardrails);
    d.Aprender(Id::Redirecionado);
    CHECK(QuadroDoSemestre::Conexoes(c).empty());
    CHECK(QuadroDoSemestre::Caderno(d) == "Aprendizados: guardrails, 301.");
    CHECK(QuadroDoSemestre::Conexoes(d) == "Conexão: desvio 301 (301 + guardrails).");
    d.Aprender(Id::Rejeita);
    d.Aprender(Id::Retropropagacao);
    CHECK(QuadroDoSemestre::Conexoes(d) ==
          "Conexões: desvio 301 (301 + guardrails), dados de treino (o autômato rejeita + retropropagação).");
}

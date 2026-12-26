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

    /// O lugar da carta na materia, pela classe: os de tiro primeiro, o de raspao, os de defesa, os de
    /// campo, o de Ponto Extra e o de Foco.
    int Lugar(const Aprendizados::Tipo tipo) {
        switch (tipo) {
            case Aprendizados::Tipo::Tiro:      return 0;
            case Aprendizados::Tipo::Raspao:    return 1;
            case Aprendizados::Tipo::Defesa:    return 2;
            case Aprendizados::Tipo::Campo:     return 3;
            case Aprendizados::Tipo::PontoExtra: return 4;
            case Aprendizados::Tipo::Foco:      return 5;
        }
        return -1;
    }

    /// As cartas de 'materia' para quem nao tem nada, com a semente 'semente'.
    std::vector<Id> CartasDe(const std::string& materia, const std::uint32_t semente) {
        return Aprendizados::Cartas(Aprendizados::Caderno{}, materia, semente);
    }
}

TEST_CASE("Aprendizados: o catalogo tem nome, materia, frase e numeros de cada um, ate sete por materia") {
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
        // A frase e curta, e os numeros cabem lado a lado embaixo dela. O combo nao tem carta, nem numeros.
        CHECK(!d.linha.empty());
        CHECK(Caracteres(d.linha) <= static_cast<std::size_t>(Aprendizados::kLetrasDaFrase));
        CHECK(d.numeros.empty() == Aprendizados::Combos::E(d.id));
        CHECK(static_cast<int>(d.numeros.size()) <= Aprendizados::kNumeros);
        for (const Aprendizados::Numero& n : d.numeros) {
            CAPTURE(n.texto);
            CHECK(!n.texto.empty());
            CHECK(Caracteres(n.texto) <= static_cast<std::size_t>(Aprendizados::LetrasDoNumero(static_cast<int>(d.numeros.size()))));
        }
        CHECK(Aprendizados::Da(d.id).chave == d.chave);
        CHECK(Aprendizados::DaChave(d.chave) == d.id);
        CHECK(!Aprendizados::NomeDoTipo(d.tipo).empty());
    }
    // Cada materia: ate sete, juntos e pela classe - tiro, raspao, defesa, campo, Ponto Extra, Foco (D14, D16,
    // D20). A que tem os sete tem as seis classes: um de cada - e um so de Ponto Extra e um so de Foco -, e
    // mais um das outras.
    for (const auto& [materia, ids] : porMateria) {
        CAPTURE(materia);
        CHECK(ids.size() <= 7u);
        CHECK(Aprendizados::DaMateria(materia) == ids);
        for (const Aprendizados::Tipo tipo : {Aprendizados::Tipo::PontoExtra, Aprendizados::Tipo::Foco}) {
            CHECK(std::count_if(ids.begin(), ids.end(), [tipo](const Id id) { return Aprendizados::Da(id).tipo == tipo; }) == 1);
        }
        std::set<int> classes;
        for (size_t k = 0; k < ids.size(); ++k) {
            classes.insert(Lugar(Aprendizados::Da(ids[k]).tipo));
            if (k > 0) CHECK(Lugar(Aprendizados::Da(ids[k - 1]).tipo) <= Lugar(Aprendizados::Da(ids[k]).tipo));
        }
        if (ids.size() == 7u) CHECK(classes.size() == 6u);
    }
    // As materias inteiras: a INF 420 (passos 6 e 7), e a INF 220, a INF 213 e a INF 250 (passo 8).
    CHECK(Aprendizados::DaMateria("INF420") ==
          std::vector<Id>{Id::Agentes, Id::Retropropagacao, Id::Neuronio, Id::Guardrails, Id::Alucinacao, Id::Reforco,
                          Id::Lote});
    CHECK(Aprendizados::DaMateria("INF220") ==
          std::vector<Id>{Id::Select, Id::OrderBy, Id::Rollback, Id::Distinct, Id::Limit, Id::Trigger, Id::Join});
    CHECK(Aprendizados::DaMateria("INF213") ==
          std::vector<Id>{Id::ArvoreDeBusca, Id::Avl, Id::Lista, Id::Heap, Id::Pilha, Id::VetorDinamico, Id::Recursao});
    CHECK(Aprendizados::DaMateria("INF250") ==
          std::vector<Id>{Id::Pipeline, Id::Predicao, Id::Overclock, Id::Ecc, Id::Hlt, Id::Dma, Id::Simd});
    // A segunda leva das faceis (passo 10).
    CHECK(Aprendizados::DaMateria("INF331") ==
          std::vector<Id>{Id::Turing, Id::Kleene, Id::NaoDeterminismo, Id::Rejeita, Id::EstadoMorto, Id::Bombeamento,
                          Id::PalavraVazia});
    CHECK(Aprendizados::DaMateria("INF332") ==
          std::vector<Id>{Id::Divisao, Id::Guloso, Id::FechoConvexo, Id::NRainhas, Id::Particao, Id::Mochila, Id::BuscaBinaria});
    CHECK(Aprendizados::DaMateria("INF321") ==
          std::vector<Id>{Id::Css, Id::Promise, Id::Bolha, Id::NaoEncontrado, Id::Redirecionado, Id::LocalStorage, Id::Polling});
    // As medias (passo 11).
    CHECK(Aprendizados::DaMateria("INF340") ==
          std::vector<Id>{Id::Preguicosa, Id::DuckTyping, Id::TryCatch, Id::ColetorDeLixo, Id::Escopo, Id::Sobrecarga, Id::Gerador});
    CHECK(Aprendizados::DaChave("trycatch") == Id::TryCatch);
    CHECK(Aprendizados::DaChave("404") == Id::NaoEncontrado);
    CHECK(Aprendizados::DaChave("301") == Id::Redirecionado);
    CHECK(Aprendizados::Da(Id::Agentes).tipo == Aprendizados::Tipo::Tiro);
    CHECK(Aprendizados::Da(Id::Retropropagacao).tipo == Aprendizados::Tipo::Tiro);
    CHECK(Aprendizados::Da(Id::Neuronio).tipo == Aprendizados::Tipo::Raspao);
    CHECK(Aprendizados::Da(Id::Guardrails).tipo == Aprendizados::Tipo::Defesa);
    CHECK(Aprendizados::Da(Id::Alucinacao).tipo == Aprendizados::Tipo::Campo);
    CHECK(Aprendizados::Da(Id::Overclock).tipo == Aprendizados::Tipo::Raspao);
    CHECK(Aprendizados::Da(Id::ArvoreDeBusca).tipo == Aprendizados::Tipo::Tiro);
    CHECK(Aprendizados::Da(Id::Snapshot).tipo == Aprendizados::Tipo::Defesa);
    CHECK(Aprendizados::DaMateria("INF110") ==
          std::vector<Id>{Id::Return, Id::Ponteiro, Id::Malloc, Id::Breakpoint, Id::ErroDeCompilacao, Id::Acumulador, Id::While});
    CHECK(Aprendizados::DaChave("erro") == Id::ErroDeCompilacao);
    CHECK(Aprendizados::DaMateria("INF310") ==
          std::vector<Id>{Id::Fork, Id::Rpc, Id::Deadlock, Id::CondicaoDeCorrida, Id::Semaforo, Id::Produtor, Id::Mutex});
    CHECK(Aprendizados::DaChave("rpc") == Id::Rpc);
    CHECK(Aprendizados::Da(Id::Semaforo).tipo == Aprendizados::Tipo::Campo);
    CHECK(Aprendizados::DaMateria("INF425") ==
          std::vector<Id>{Id::Regressao, Id::Correlacao, Id::Outlier, Id::KMedias, Id::Histograma, Id::Bootstrap, Id::Amostragem});
    CHECK(Aprendizados::DaChave("kmedias") == Id::KMedias);
    CHECK(Aprendizados::Da(Id::Correlacao).tipo == Aprendizados::Tipo::Raspao);
    CHECK(Aprendizados::DaMateria("INF221") ==
          std::vector<Id>{Id::Observer, Id::BalaDePrata, Id::CasoDeBorda, Id::Testes, Id::Kanban, Id::EntregaContinua, Id::CodeFreeze});
    CHECK(Aprendizados::DaChave("prata") == Id::BalaDePrata);
    CHECK(Aprendizados::Da(Id::Testes).tipo == Aprendizados::Tipo::Defesa);
    CHECK(Aprendizados::DaMateria("INF451") ==
          std::vector<Id>{Id::Swap, Id::Chmod, Id::Snapshot, Id::Kill9, Id::RoundRobin, Id::Overcommit, Id::Sleep});
    CHECK(Aprendizados::DaChave("kill9") == Id::Kill9);
    CHECK(Aprendizados::Da(Id::RoundRobin).tipo == Aprendizados::Tipo::Campo);
    CHECK(Aprendizados::DaChave("realloc") == Id::VetorDinamico);
    CHECK(Aprendizados::DaChave("entrega") == Id::EntregaContinua);
    CHECK(Aprendizados::DaChave("vazia") == Id::PalavraVazia);
    CHECK(Aprendizados::DaChave("freeze") == Id::CodeFreeze);
    CHECK(Aprendizados::NomeDoTipo(Aprendizados::Tipo::PontoExtra) == "PONTO EXTRA");
    CHECK(Aprendizados::NomeDoTipo(Aprendizados::Tipo::Foco) == "FOCO");
    CHECK(Aprendizados::NomeDoTipo(Aprendizados::Tipo::Raspao) == "RASPÃO");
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
    // Materias com os sete: a INF 420 (passos 6 e 7), a primeira leva das faceis (passo 8) e as dificeis
    // (passo 12), cada uma com o de Ponto Extra e o de Foco.
    const std::vector<std::string> materias{"INF420", "INF220", "INF213", "INF250", "INF425", "INF221", "INF451"};
    for (const std::string& materia : materias) {
        CAPTURE(materia);
        const std::vector<Id> daMateria = Aprendizados::DaMateria(materia);
        REQUIRE(daMateria.size() == 7u);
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
        // Todas as trinta e cinco trincas saem, e cada um dos sete sai umas tres em cada sete vezes.
        CHECK(trincas.size() == 35u);
        for (const Id id : daMateria) {
            CAPTURE(Aprendizados::Da(id).chave);
            CHECK(vezes[id] >= 95);
            CHECK(vezes[id] <= 162);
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
        c.Aprender(Id::Lote);
        CHECK(Aprendizados::Cartas(c, "INF420", semente) == std::vector<Id>{Id::Agentes, Id::Neuronio, Id::Alucinacao});
        // O que o aluno ja tem nao volta.
        c.Aprender(Id::Agentes);
        CHECK(Aprendizados::Cartas(c, "INF420", semente) == std::vector<Id>{Id::Neuronio, Id::Alucinacao});
        c.Aprender(Id::Neuronio);
        c.Aprender(Id::Alucinacao);
        CHECK(Aprendizados::Cartas(c, "INF420", semente).empty());
    }
    // Com quatro faltando, o sorteio e entre os quatro.
    Aprendizados::Caderno c;
    c.Aprender(Id::Alucinacao);
    c.Aprender(Id::Reforco);
    c.Aprender(Id::Lote);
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
        Aprendizados::Agentes::kRitmo,   Aprendizados::Guardrails::kRitmo, Aprendizados::Alucinacao::kRitmo,
        Aprendizados::Rollback::kRitmo,  Aprendizados::Distinct::kRitmo,   Aprendizados::Limit::kRitmo,
        Aprendizados::Hlt::kRitmo,       Aprendizados::Compilacao::kRitmo,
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

TEST_CASE("Aprendizados: a conta dos raspoes fecha na quantia, descansa depois, e com o off-by-one comeca em 1") {
    using Aprendizados::Raspoes::Conta;
    using Aprendizados::Raspoes::kDescanso;
    Conta conta(3);
    CHECK(conta.Quantos() == 0);
    CHECK(conta.NaGrade().cheia == doctest::Approx(0.0f));
    CHECK(conta.Somar());
    CHECK(conta.Somar());
    CHECK_FALSE(conta.Fechou());
    CHECK(conta.NaGrade().cheia == doctest::Approx(2.0f / 3.0f));
    // O terceiro a fecha. Fechada, ela espera o poder agir, com a barra cheia, e raspao a mais nao conta.
    CHECK(conta.Somar());
    CHECK(conta.Fechou());
    CHECK_FALSE(conta.Somar());
    conta.Andar(60.0f);
    CHECK(conta.Fechou());
    CHECK_FALSE(conta.NaGrade().agindo);
    CHECK(conta.NaGrade().cheia == doctest::Approx(1.0f));
    // Ele agiu: ela recomeca do zero, e no descanso o raspao nao conta. A barra acesa esvazia.
    conta.Recomecar();
    CHECK(conta.Quantos() == 0);
    CHECK_FALSE(conta.Somar());
    conta.Andar(kDescanso / 2.0f);
    CHECK_FALSE(conta.Somar());
    CHECK(conta.NaGrade().agindo);
    CHECK(conta.NaGrade().cheia == doctest::Approx(0.5f));
    conta.Andar(kDescanso / 2.0f);
    CHECK_FALSE(conta.NaGrade().agindo);
    CHECK(conta.Quantos() == 0);
    CHECK(conta.Somar());
    // Com o combo, ela comeca em 1, ja e a cada vez: dois raspoes bastam.
    Conta combo(3);
    combo.ComecarDeUm();
    for (int vez = 0; vez < 2; ++vez) {
        CAPTURE(vez);
        CHECK(combo.Quantos() == 1);
        CHECK(combo.Somar());
        CHECK_FALSE(combo.Fechou());
        CHECK(combo.Somar());
        CHECK(combo.Fechou());
        combo.Recomecar();
        combo.Andar(kDescanso);
    }
    // O combo que chega com a conta no meio nao a faz andar para tras.
    Conta noMeio(5);
    for (int k = 0; k < 3; ++k) noMeio.Somar();
    noMeio.ComecarDeUm();
    CHECK(noMeio.Quantos() == 3);

    // O lado por onde o tiro passou; o que passa em cima conta como a direita.
    using Aprendizados::Raspoes::TiroRente;
    const Vector2 aluno(300.0f, 600.0f);
    CHECK(TiroRente{aluno, Vector2(270.0f, 610.0f), Vector2::Zero}.Lado() == -1);
    CHECK(TiroRente{aluno, Vector2(330.0f, 590.0f), Vector2::Zero}.Lado() == 1);
    CHECK(TiroRente{aluno, Vector2(300.0f, 570.0f), Vector2::Zero}.Lado() == 1);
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

    // As oito direcoes do automato, e parado abaixo de kParado (o y cresce para baixo).
    namespace M = Aprendizados::Rumo;
    CHECK(M::Direcao(Vector2(0.0f, 0.0f)) == 0);
    CHECK(M::Direcao(Vector2(M::kParado * 0.5f, 0.0f)) == 0);
    CHECK(M::Direcao(Vector2(100.0f, 0.0f)) == 1);
    CHECK(M::Direcao(Vector2(100.0f, 20.0f)) == 1);
    CHECK(M::Direcao(Vector2(100.0f, 100.0f)) == 2);
    CHECK(M::Direcao(Vector2(0.0f, 100.0f)) == 3);
    CHECK(M::Direcao(Vector2(-100.0f, 0.0f)) == 5);
    CHECK(M::Direcao(Vector2(0.0f, -100.0f)) == 7);

    namespace K = Aprendizados::Kleene;
    // Cada raspao e uma letra: pela esquerda, a; pela direita, b.
    K::Palavra p;
    CHECK(p.Andar(10.0f) == 0);
    p.Ler(-1);
    p.Ler(1);
    p.Ler(1);
    CHECK(p.Letras() == "abb");
    // A pausa conta do ultimo raspao: antes dela a palavra segue; nela, acaba, e diz quantas letras tinha.
    CHECK(p.Andar(K::kPausa - 0.1f) == 0);
    CHECK(p.Resta() == doctest::Approx(0.1f / K::kPausa).epsilon(0.01));
    p.Ler(-1);
    CHECK(p.Resta() == doctest::Approx(1.0f));
    CHECK(p.Andar(K::kPausa - 0.1f) == 0);
    CHECK(p.Andar(0.2f) == 4);
    CHECK(p.Letras().empty());
    CHECK(p.Andar(10.0f) == 0);
    // Aceita uma, o automato descansa: ate la, nao le nada.
    K::Palavra q;
    q.Ler(1);
    CHECK_FALSE(q.NaGrade().agindo);
    CHECK(q.NaGrade().cheia == doctest::Approx(1.0f / static_cast<float>(K::kDobra)));
    CHECK(q.Andar(K::kPausa) == 1);
    q.Ler(1);
    CHECK(q.Letras().empty());
    CHECK(q.NaGrade().agindo);
    q.Andar(Aprendizados::Raspoes::kDescanso);
    q.Ler(1);
    CHECK(q.Letras() == "b");
    // Com kMaximo letras, ela acaba sem esperar a pausa.
    for (int k = 0; k < K::kMaximo - 1; ++k) p.Ler(1);
    CHECK(p.Andar(0.01f) == 0);
    p.Ler(1);
    CHECK(p.Andar(0.01f) == K::kMaximo);
    p.Andar(Aprendizados::Raspoes::kDescanso);
    // Levar tiro rejeita a palavra: dela nao sai nada, e a proxima nao espera.
    p.Ler(1);
    CHECK(p.Rejeitar());
    CHECK_FALSE(p.Rejeitar());
    CHECK(p.Andar(10.0f) == 0);
    // Uma Duvida por letra; com kDobra letras ou mais, duas.
    CHECK(K::Vale(1) == 1);
    CHECK(K::Vale(K::kDobra - 1) == K::kDobra - 1);
    CHECK(K::Vale(K::kDobra) == 2 * K::kDobra);
    // O off-by-one: cada palavra comeca com uma letra a mais, igual a primeira.
    p.ComecarDeUm();
    p.Ler(-1);
    p.Ler(1);
    CHECK(p.Letras() == "aab");
    CHECK(p.Andar(K::kPausa) == 3);
    p.Andar(Aprendizados::Raspoes::kDescanso);
    p.Ler(1);
    CHECK(p.Letras() == "bb");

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

TEST_CASE("Aprendizados: a INF 332 - a divisao, o guloso, o fecho convexo, as rainhas e o pivo") {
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

    // As quatro aparecem antes do professor: a 1600 px/s, a ultima divisao cabe em 300 px de voo.
    CHECK(static_cast<float>(D::kNiveis) * D::kVoo * 1600.0f <= 300.0f);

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

    namespace F = Aprendizados::FechoConvexo;
    // Um quadrado com um ponto dentro, um no meio de um lado e um repetido: o fecho e so os quatro cantos.
    const std::vector<Vector2> marcados{Vector2(0.0f, 0.0f),   Vector2(200.0f, 200.0f), Vector2(100.0f, 90.0f),
                                        Vector2(200.0f, 0.0f), Vector2(0.0f, 200.0f),   Vector2(100.0f, 0.0f),
                                        Vector2(0.0f, 0.0f)};
    const std::vector<Vector2> fecho = F::Fecho(marcados);
    CHECK(fecho.size() == 4u);
    for (const Vector2& ponto : marcados) CHECK(F::Dentro(fecho, ponto, 0.0f));
    // Cerca o de dentro e o que esta ate a margem; alem dela, na quina tambem, nao.
    CHECK(F::Dentro(fecho, Vector2(150.0f, 120.0f), 0.0f));
    CHECK(F::Dentro(fecho, Vector2(200.0f + F::kMargem - 1.0f, 100.0f)));
    CHECK_FALSE(F::Dentro(fecho, Vector2(200.0f + F::kMargem + 1.0f, 100.0f)));
    CHECK_FALSE(F::Dentro(fecho, Vector2(200.0f + 0.8f * F::kMargem, 200.0f + 0.8f * F::kMargem)));
    // O triangulo nao cerca o canto que o quadrado cercaria.
    const std::vector<Vector2> triangulo = F::Fecho({Vector2(0.0f, 0.0f), Vector2(200.0f, 0.0f), Vector2(0.0f, 200.0f)});
    CHECK(F::Dentro(triangulo, Vector2(60.0f, 60.0f), 0.0f));
    CHECK_FALSE(F::Dentro(triangulo, Vector2(180.0f, 180.0f), 0.0f));
    // Todos numa reta, ou no mesmo lugar: nao ha dentro, so a margem em volta.
    const std::vector<Vector2> reta = F::Fecho({Vector2(50.0f, 0.0f), Vector2(0.0f, 0.0f), Vector2(100.0f, 0.0f)});
    CHECK(reta.size() == 2u);
    CHECK(F::Dentro(reta, Vector2(50.0f, F::kMargem - 1.0f)));
    CHECK_FALSE(F::Dentro(reta, Vector2(50.0f, F::kMargem + 1.0f)));
    const std::vector<Vector2> um = F::Fecho({Vector2(7.0f, 7.0f), Vector2(7.0f, 7.0f)});
    CHECK(um.size() == 1u);
    CHECK(F::Dentro(um, Vector2(7.0f + F::kMargem - 1.0f, 7.0f)));
    CHECK_FALSE(F::Dentro(um, Vector2(7.0f + F::kMargem + 1.0f, 7.0f)));
    CHECK_FALSE(F::Dentro(F::Fecho({}), Vector2(0.0f, 0.0f)));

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

TEST_CASE("Aprendizados: a INF 321 - o @media, a volta, a promessa, a bolha e o 301") {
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

    namespace B = Aprendizados::Bolha;
    // O caminho: zero em quem a soltou, 1 no professor. O professor que se afasta nao a faz voltar.
    CHECK(B::Caminho(500.0f, 500.0f) == doctest::Approx(0.0f));
    CHECK(B::Caminho(500.0f, 250.0f) == doctest::Approx(0.5f));
    CHECK(B::Caminho(500.0f, 0.0f) == doctest::Approx(1.0f));
    CHECK(B::Caminho(500.0f, 700.0f) == doctest::Approx(0.0f));
    CHECK(B::Caminho(0.0f, 0.0f) == doctest::Approx(1.0f));
    // Ela cresce subindo, e passa pelos ancestrais na ordem: div, body, html.
    CHECK(B::Raio(0.0f) == doctest::Approx(B::kRaio));
    CHECK(B::Raio(0.5f) > B::Raio(0.2f));
    CHECK(B::Raio(1.0f) == doctest::Approx(B::kRaioNoTopo));
    CHECK(std::string(B::Elemento(0.0f)) == "div");
    CHECK(std::string(B::Elemento(0.5f)) == "body");
    CHECK(std::string(B::Elemento(1.0f)) == "html");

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

TEST_CASE("Aprendizados: a INF 340 - o thunk, o pato, o leque do finally, o mark e o bloco do escopo") {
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
    // Na alocacao preguicosa, cada uma no destrutivel livre mais perto dela; a que sobra, no professor.
    const std::vector<Vector2> juntas(3, Vector2(100.0f, 500.0f));
    CHECK(P::Repartir(juntas, {Vector2(100.0f, 100.0f), Vector2(120.0f, 480.0f)}) == std::vector<int>{1, 0, -1});
    CHECK(P::Repartir(juntas, {}) == std::vector<int>{-1, -1, -1});
    CHECK(P::Repartir({}, {Vector2(1.0f, 1.0f)}).empty());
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

    namespace D = Aprendizados::DuckTyping;
    // Cada raspao confere um metodo, na ordem, e os tres sao diferentes: so com todos o tiro e um pato.
    std::vector<std::string> metodos;
    for (int n = 1; n <= D::kRaspoes; ++n) metodos.emplace_back(D::Metodo(n));
    CHECK(metodos == std::vector<std::string>{"anda()", "nada()", "grasna()"});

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

TEST_CASE("Aprendizados: a INF 110 - a chamada e o retorno, o ponteiro, o malloc, o breakpoint e o erro") {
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

    namespace M = Aprendizados::Malloc;
    M::Memoria memoria;
    CHECK(memoria.Andar(10.0f) == 0);
    CHECK(memoria.Resta() == 0.0f);
    // Um vazamento: um acerto a cada kEntre, por kDura, e ele fecha.
    memoria.Vazar();
    CHECK(memoria.Abertos() == 1);
    CHECK(memoria.Resta() == doctest::Approx(1.0f));
    CHECK(memoria.Andar(0.5f * M::kEntre) == 0);
    int vazou = memoria.Andar(0.6f * M::kEntre);
    CHECK(vazou == 1);
    for (float t = 0.0f; t < 2.0f * M::kDura; t += 0.016f) vazou += memoria.Andar(0.016f);
    CHECK(vazou == static_cast<int>(M::kDura / M::kEntre));
    CHECK(memoria.Abertos() == 0);
    // Cabem kCabem: mais um recomeca o mais velho, e nao vaza mais depressa que isso.
    memoria.Vazar();
    memoria.Andar(0.5f * M::kEntre);
    for (int k = 0; k < M::kCabem; ++k) memoria.Vazar();
    CHECK(memoria.Abertos() == M::kCabem);
    CHECK(memoria.Andar(0.6f * M::kEntre) == 0);
    CHECK(memoria.Andar(0.5f * M::kEntre) == M::kCabem);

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

TEST_CASE("Aprendizados: a INF 310 - o fork(), o RPC, o deadlock, a condicao de corrida e o semaforo") {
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

    namespace D = Aprendizados::Deadlock;
    // A espera circular: cada um espera o vizinho, em volta do meio deles, e todos entram uma vez.
    const std::vector<Vector2> presos{Vector2(400.0f, 300.0f), Vector2(400.0f, 500.0f), Vector2(500.0f, 400.0f),
                                      Vector2(310.0f, 380.0f)};
    CHECK(D::Ciclo(presos) == std::vector<std::size_t>{3, 0, 2, 1});
    CHECK(D::Ciclo({Vector2(1.0f, 2.0f), Vector2(5.0f, 2.0f)}).size() == 2u);
    CHECK(D::Ciclo({}).empty());
    // Um processo sozinho nao faz deadlock.
    CHECK(D::kMinimo >= 2);
    CHECK(D::kNoCiclo >= D::kMinimo);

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

TEST_CASE("Aprendizados: a INF 425 - a regressao, a correlacao, o outlier, o k-medias e o histograma") {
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

    namespace C = Aprendizados::Correlacao;
    // O r e o do rumo, e nao o da rapidez: 1 no mesmo sentido, 0 de lado, -1 ao contrario, e parado nao ha r.
    CHECK(C::R(Vector2(100.0f, 0.0f), Vector2(300.0f, 0.0f)) == doctest::Approx(1.0f));
    CHECK(C::R(Vector2(100.0f, 0.0f), Vector2(0.0f, 50.0f)) == doctest::Approx(0.0f));
    CHECK(C::R(Vector2(100.0f, 0.0f), Vector2(-50.0f, 0.0f)) == doctest::Approx(-1.0f));
    CHECK(C::R(Vector2(100.0f, 0.0f), Vector2::Zero) == 0.0f);
    // So os fortes, do r maior ao menor: o que vem ao contrario, o da diagonal e o parado ficam.
    const Vector2 rente(0.0f, 200.0f);
    CHECK(C::Correlacionados(rente, {Vector2(20.0f, 200.0f), Vector2(0.0f, -200.0f), Vector2(0.0f, 90.0f),
                                     Vector2(200.0f, 200.0f), Vector2::Zero}) == std::vector<std::size_t>{2, 0});
    CHECK(C::Correlacionados(rente, std::vector<Vector2>(40, rente)).size() == static_cast<std::size_t>(C::kMaximo));
    CHECK(C::Correlacionados(Vector2::Zero, {rente}).empty());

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

TEST_CASE("Aprendizados: a INF 221 - o observer, a bala de prata, o caso de borda, os testes e o Kanban") {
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

    namespace B = Aprendizados::CasoDeBorda;
    // Os tres testes de um limite: um a menos, ele, e um a mais.
    std::set<std::string> testes;
    for (int n = 1; n <= B::kRaspoes; ++n) testes.insert(B::Teste(n));
    CHECK(testes == std::set<std::string>{"n - 1", "n", "n + 1"});
    CHECK(std::string(B::Teste(2)) == "n");
    CHECK(B::kPeso > 1.0f);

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

TEST_CASE("Aprendizados: a INF 451 - o swap e o Round Robin") {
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
    CHECK_FALSE(S::Saiu(Raspao::kAlcance, 6.0f, Raspao::kAlcance));
    CHECK_FALSE(S::Saiu(Raspao::kAlcance + 6.0f, 6.0f, Raspao::kAlcance));
    CHECK(S::Saiu(Raspao::kAlcance + 6.5f, 6.0f, Raspao::kAlcance));
    // A faixa e a do aluno: mais larga (o off-by-one), o tiro demora mais a sair dela.
    CHECK_FALSE(S::Saiu(Raspao::kAlcance + 6.5f, 6.0f, Raspao::kAlcance * Aprendizados::OffByOne::kMaisLarga));
    CHECK(disco.Quantos() == 0);

    namespace R = Aprendizados::RoundRobin;
    CHECK(R::DaVez(0.0f) == 0);
    CHECK(R::DaVez(0.34f) == 0);
    CHECK(R::DaVez(0.36f) == 1);
    CHECK(R::DaVez(1.06f) == 3);
    CHECK(R::DaVez(1.41f) == 0);
    CHECK(R::kRitmo.Agindo(10.0f));
    CHECK_FALSE(R::kRitmo.Agindo(12.0f));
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

TEST_CASE("Aprendizados: o relogio do poder e o da luta sem combo, e anda mais devagar na vez com a interrupcao") {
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

TEST_CASE("Aprendizados: a vez do pivo nao se gasta com os tiros congelados, e a espera anda igual") {
    const Aprendizados::Ritmo r = Aprendizados::Particao::kRitmo;
    Aprendizados::RelogioDoPoder poder;
    poder.t = r.primeiro;
    poder.naVez = Aprendizados::Interrupcao::kNaVez;
    // O HLT dura a vez dele inteira: o pivo segue agindo, com a vez dele por gastar.
    for (int k = 0; k < 225; ++k) poder.Andar(0.01f, r.Agindo(poder.t), true);
    CHECK(poder.t == r.primeiro);
    CHECK(r.Agindo(poder.t));
    // O clock volta: agora ela corre.
    poder.Andar(1.5f, true, false);
    CHECK(poder.t == doctest::Approx(r.primeiro + 1.0f));
    // Na espera, o clock parado nao segura nada.
    poder.Andar(1.0f, false, true);
    CHECK(poder.t == doctest::Approx(r.primeiro + 2.0f));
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

TEST_CASE("Aprendizados: cada raspao sobe o clock, e no maximo comeca o turbo; levar tiro corta o que subiu") {
    using namespace Aprendizados::Overclock;
    const int precisa = static_cast<int>(std::lround((kMaximo - kMinimo) / kPorRaspao));
    Clock c;
    CHECK(c.Ghz() == doctest::Approx(kMinimo));
    for (int k = 1; k < precisa; ++k) {
        CAPTURE(k);
        CHECK_FALSE(c.Raspou());
        CHECK(c.Ghz() == doctest::Approx(kMinimo + static_cast<float>(k) * kPorRaspao));
        CHECK_FALSE(c.NoTurbo());
        CHECK(c.NaGrade().cheia == doctest::Approx(static_cast<float>(k) / static_cast<float>(precisa)));
    }
    // So o raspao o faz subir, e o tempo nao o faz cair.
    c.Andar(60.0f);
    CHECK(c.Ghz() == doctest::Approx(kMaximo - kPorRaspao));
    // Em 8 GHz, o turbo: a barra acesa esvazia, e nele nem raspao nem tiro levado mudam nada.
    CHECK(c.Raspou());
    CHECK(c.NoTurbo());
    CHECK(c.Ghz() == doctest::Approx(kMaximo));
    CHECK_FALSE(c.Raspou());
    c.Esquentar();
    c.Andar(kTurbo / 2.0f);
    CHECK(c.Resta() == doctest::Approx(0.5f));
    // Acabou: o clock volta ao comeco. Ate esfriar, a barra segue acesa, e raspao nenhum o sobe.
    c.Andar(kTurbo / 2.0f + 0.01f);
    CHECK_FALSE(c.NoTurbo());
    CHECK(c.NaGrade().agindo);
    c.Raspou();
    CHECK(c.Ghz() == doctest::Approx(kMinimo));
    CHECK(kTurbo < Aprendizados::Raspoes::kDescanso);
    c.Andar(Aprendizados::Raspoes::kDescanso - kTurbo);
    CHECK_FALSE(c.NaGrade().agindo);
    // Levar tiro na subida corta pela metade o que subiu.
    for (int k = 0; k < 4; ++k) c.Raspou();
    c.Esquentar();
    CHECK(c.Ghz() == doctest::Approx(kMinimo + 2.0f * kPorRaspao));
    // O off-by-one: ele comeca um raspao adiante, ja e a cada volta.
    Clock combo;
    combo.ComecarDeUm();
    for (int vez = 0; vez < 2; ++vez) {
        CAPTURE(vez);
        int raspoes = 1;
        while (!combo.Raspou() && raspoes < 100) ++raspoes;
        CHECK(raspoes == precisa - 1);
        combo.Andar(Aprendizados::Raspoes::kDescanso);
    }
    // Camera lenta, e nao parada: na luta, o professor anda kLento dos quadros, sem ficar muito tempo parado - no
    // passo da tela e no da simulacao.
    for (const float passo : {1.0f / 60.0f, 0.016f}) {
        CAPTURE(passo);
        int andou = 0;
        int parado = 0;
        int maisParado = 0;
        for (int k = 0; k < 6000; ++k) {
            const bool anda = ProfessorAnda(static_cast<float>(k) * passo);
            andou += anda ? 1 : 0;
            parado = anda ? 0 : parado + 1;
            maisParado = std::max(maisParado, parado);
        }
        CHECK(static_cast<float>(andou) / 6000.0f == doctest::Approx(kLento).epsilon(0.05));
        CHECK(maisParado <= 5);
    }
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

TEST_CASE("Aprendizados: o neuronio soma os raspoes, mais pesados quanto mais rentes, e dispara no limiar") {
    using namespace Aprendizados::Neuronio;
    constexpr float kFaixa = 18.0f;
    // kMaior no terco de dentro, um a menos por terco para fora, e nunca menos de 1.
    CHECK(Peso(-3.0f, kFaixa) == kMaior);
    CHECK(Peso(0.0f, kFaixa) == kMaior);
    CHECK(Peso(5.9f, kFaixa) == kMaior);
    CHECK(Peso(6.1f, kFaixa) == kMaior - 1);
    CHECK(Peso(12.1f, kFaixa) == 1);
    CHECK(Peso(kFaixa, kFaixa) == 1);
    CHECK(Peso(50.0f, kFaixa) == 1);
    // Os tercos sao da faixa de quem raspou: na faixa mais larga, a mesma folga pesa mais.
    CHECK(Peso(6.1f, 1.5f * kFaixa) == kMaior);
    // No limiar, ele dispara e volta ao repouso; o que passou do limiar nao sobra.
    Corpo corpo;
    CHECK_FALSE(corpo.Somar(3));
    CHECK_FALSE(corpo.Somar(3));
    CHECK(corpo.Quanto() == 6);
    CHECK(corpo.Fracao() == doctest::Approx(6.0f / static_cast<float>(kLimiar)));
    CHECK(corpo.Somar(3));
    CHECK(corpo.Quanto() == 0);
    // O periodo refratario: ate ele passar, sinapse nenhuma soma.
    CHECK(corpo.Refratario());
    CHECK_FALSE(corpo.Somar(kLimiar));
    CHECK(corpo.Quanto() == 0);
    CHECK(corpo.NaGrade().agindo);
    corpo.Andar(Aprendizados::Raspoes::kDescanso);
    CHECK_FALSE(corpo.Refratario());
    // O off-by-one: o repouso e 1.
    corpo.ComecarDeUm();
    CHECK(corpo.Quanto() == 1);
    CHECK_FALSE(corpo.Somar(kLimiar - 2));
    CHECK(corpo.Somar(1));
    CHECK(corpo.Quanto() == 1);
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

TEST_CASE("Aprendizados: na alucinacao, um em cada cinco tiros e falso, e o falso desbota") {
    using namespace Aprendizados::Alucinacao;
    int falsos = 0;
    for (int n = 0; n < 30; ++n) falsos += Falso(n) ? 1 : 0;
    CHECK(falsos == 6);
    CHECK(Falso(0));
    CHECK_FALSE(Falso(1));
    CHECK_FALSE(Falso(4));
    CHECK(Falso(5));
    CHECK_FALSE(Falso(-5));
    CHECK(Opacidade(0.0f) == doctest::Approx(1.0f));
    CHECK(Opacidade(kDesbotar / 2.0f) == doctest::Approx((1.0f + kDesbotado) / 2.0f));
    CHECK(Opacidade(kDesbotar * 4.0f) == doctest::Approx(kDesbotado));
    // Transparente o bastante para nao parecer um tiro de verdade, mas nunca invisivel.
    CHECK(kDesbotado > 0.15f);
    CHECK(kDesbotado < 0.5f);
    CHECK(LuzDoContorno(0.0f) == doctest::Approx(1.0f));
    CHECK(LuzDoContorno(kPulso / 2.0f) == doctest::Approx(kPulsoFraco));
    CHECK(LuzDoContorno(kPulso) == doctest::Approx(1.0f));
    CHECK(kPulsoFraco > 0.1f);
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

TEST_CASE("Aprendizados: a arvore AVL desequilibra com raspao demais de um lado, e gira os tiros para longe") {
    namespace A = Aprendizados::Avl;
    A::Fator fator;
    // Um de cada lado: equilibrada. Dois a mais pela direita, gira para a esquerda (-1), e recomeca.
    CHECK(fator.Pesar(1) == 0);
    CHECK(fator.Pesar(-1) == 0);
    CHECK(fator.Quanto() == 0);
    CHECK(fator.Pesar(1) == 0);
    CHECK(fator.Pesar(1) == -1);
    CHECK(fator.Quanto() == 0);
    // Pela esquerda, para a direita (1).
    CHECK(fator.Pesar(-1) == 0);
    CHECK(fator.Pesar(-1) == 1);
    // O off-by-one: ela comeca em 1, ja pesando a direita, e a cada vez.
    fator.ComecarDeUm();
    CHECK(fator.Pesar(1) == -1);
    CHECK(fator.Quanto() == 1);
    // Depois de girar ela descansa, e raspao nenhum pesa.
    CHECK(fator.NaGrade().cheia == doctest::Approx(1.0f / static_cast<float>(A::kLimite)));
    fator.Girou();
    CHECK(fator.NaGrade().agindo);
    CHECK(fator.Pesar(1) == 0);
    CHECK(fator.Quanto() == 1);
    fator.Andar(Aprendizados::Raspoes::kDescanso);
    CHECK(fator.Pesar(1) == -1);

    // A rotacao sai de onde o tiro estava e da meia-volta. O y cresce para baixo: para a direita, no sentido
    // do relogio, quem esta a direita do aluno passa por baixo dele.
    const Vector2 desvio(100.0f, 0.0f);
    CHECK((A::Girar(desvio, 1, 0.0f) - desvio).Length() < 0.01f);
    CHECK((A::Girar(desvio, 1, 1.0f) + desvio).Length() < 0.01f);
    CHECK(A::Girar(desvio, 1, 0.5f).y == doctest::Approx(100.0f));
    CHECK(A::Girar(desvio, -1, 0.5f).y == doctest::Approx(-100.0f));
    // Em momento nenhum o tiro chega mais perto: o de dentro da folga e empurrado ate ela.
    for (const float longe : {0.0f, 10.0f, 40.0f, 80.0f, A::kAlcance}) {
        CAPTURE(longe);
        float antes = longe;
        for (int k = 0; k <= 20; ++k) {
            const float raio = A::Girar(Vector2(longe, 0.0f), 1, static_cast<float>(k) / 20.0f).Length();
            CHECK(raio >= antes - 0.01f);
            antes = raio;
        }
        CHECK(antes == doctest::Approx(std::max(longe, A::kFolga)));
    }
    // Na folga, nem o maior tiro de sempre da raspao: ela nao se alimenta sozinha.
    CHECK(A::kFolga - 20.0f > Raspao::kAlcance);
}

TEST_CASE("Aprendizados: o ORDER BY poe os tiros em colunas, com o aluno no meio de duas") {
    using namespace Aprendizados::OrderBy;
    constexpr float kAluno = 400.0f;
    constexpr float kRaio = 10.0f;
    // As duas de dentro ficam a meia coluna dele, uma de cada lado.
    CHECK(Coluna(kAluno - 1.0f, kAluno, kRaio) == doctest::Approx(kAluno - kColuna / 2.0f));
    CHECK(Coluna(kAluno + 1.0f, kAluno, kRaio) == doctest::Approx(kAluno + kColuna / 2.0f));
    for (float x = 101.0f; x < 700.0f; x += 7.0f) {
        CAPTURE(x);
        // Cada tiro vai para a mais perto, do lado em que ja estava, e nela fica.
        const float coluna = Coluna(x, kAluno, kRaio);
        CHECK((coluna > kAluno) == (x >= kAluno));
        CHECK(std::fabs(coluna - x) <= kColuna / 2.0f + 0.01f);
        CHECK(Coluna(coluna, kAluno, kRaio) == doctest::Approx(coluna));
        // E elas ficam a kColuna uma da outra.
        const float casas = (std::fabs(coluna - kAluno) - kColuna / 2.0f) / kColuna;
        CHECK(casas == doctest::Approx(std::round(casas)));
    }
    // Parado no meio, o aluno nao leva nenhum tiro delas, por maior que seja...
    for (float raio = 4.0f; raio <= 90.0f; raio += 2.0f) {
        CAPTURE(raio);
        CHECK(std::fabs(Coluna(kAluno + 1.0f, kAluno, raio) - kAluno) - raio >= kDoAluno);
    }
    // ... e leva raspao do de sempre.
    CHECK(Raspao::NaFaixa(Vector2(kAluno, 500.0f), 6.4f, Vector2(Coluna(kAluno + 1.0f, kAluno, kRaio), 500.0f), kRaio));
    // Esses raspoes caem no descanso: um ORDER BY nao paga o seguinte.
    CHECK(kAlcance / kCai < Aprendizados::Raspoes::kDescanso);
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
        for (const Aprendizados::Numero& n : d.numeros) CHECK_FALSE(TemLetraGrega(n.texto));
    }
}

TEST_CASE("Aprendizados: a previa de cada um tem desenho que se mexe o ciclo inteiro, dentro do campo") {
    for (const Aprendizados::Descricao& d : Aprendizados::Catalogo()) {
        // O combo nao tem carta, nem previa: vem junto com a terceira da classe (S12).
        if (Aprendizados::Combos::E(d.id)) continue;
        // O desenho do quadro, para saber se ele muda.
        const auto desenho = [&d](const float t) {
            const Aprendizados::Quadro q = Aprendizados::Previa(d.id, t);
            std::vector<float> xy;
            for (const auto& p : q.pontos) xy.insert(xy.end(), {static_cast<float>(p.marca), p.x, p.y});
            for (const auto& l : q.tracos) xy.insert(xy.end(), {static_cast<float>(l.cor), l.x0, l.y0, l.x1, l.y1});
            return xy;
        };
        bool mexeu = false;
        for (float t = 0.0f; t < Aprendizados::kCicloDaPrevia; t += 0.05f) {
            CAPTURE(d.chave);
            CAPTURE(t);
            const Aprendizados::Quadro q = Aprendizados::Previa(d.id, t);
            mexeu = mexeu || desenho(t) != desenho(0.0f);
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
        // A previa conta uma historia: o desenho muda no ciclo, e volta ao comeco no seguinte.
        CAPTURE(d.chave);
        CHECK(mexeu);
        const std::vector<float> antes = desenho(0.31f), depois = desenho(0.31f + Aprendizados::kCicloDaPrevia);
        REQUIRE(antes.size() == depois.size());
        for (std::size_t k = 0; k < antes.size(); ++k) CHECK(antes[k] == doctest::Approx(depois[k]).epsilon(0.001));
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
    for (const Tipo tipo : Aprendizados::kTipos) {
        CAPTURE(Lugar(tipo));
        CHECK(C::E(C::Do(tipo)));
        CHECK(Aprendizados::Da(C::Do(tipo)).tipo == tipo);
        CHECK(Aprendizados::Da(C::Do(tipo)).materia.empty());
    }
    CHECK(C::Do(Tipo::Tiro) == Id::Compilacao);
    CHECK(C::Do(Tipo::Raspao) == Id::OffByOne);
    CHECK(C::Do(Tipo::Defesa) == Id::Redundancia);
    CHECK(C::Do(Tipo::Campo) == Id::Interrupcao);
    CHECK(C::Do(Tipo::PontoExtra) == Id::Overflow);
    CHECK(C::Do(Tipo::Foco) == Id::ModoKernel);
    CHECK_FALSE(C::E(Id::Select));
    CHECK_FALSE(C::E(Id::Snapshot));

    Aprendizados::Caderno c;
    CHECK(C::Etiqueta(c, Tipo::Tiro) == "TIRO 0/3");
    // Dois de tiro e um de raspao: a etiqueta conta quantos o aluno ja tem.
    CHECK_FALSE(C::Aprender(c, Id::Select).has_value());
    CHECK_FALSE(C::Aprender(c, Id::OrderBy).has_value());
    CHECK_FALSE(C::Aprender(c, Id::Pipeline).has_value());
    CHECK(C::DaClasse(c, Tipo::Tiro) == 2);
    CHECK(C::DaClasse(c, Tipo::Raspao) == 1);
    CHECK(C::DaClasse(c, Tipo::Defesa) == 0);
    CHECK(C::Etiqueta(c, Tipo::Tiro) == "TIRO 2/3");
    CHECK(C::Etiqueta(c, Tipo::Raspao) == "RASPÃO 1/3");
    // A terceira de tiro fecha a classe; a de outra classe, a que ele ja tem e o combo, nao.
    CHECK(C::Fecha(c, Id::Agentes) == Id::Compilacao);
    CHECK(C::Fecha(c, Id::Predicao) == Id::Compilacao);
    CHECK_FALSE(C::Fecha(c, Id::Neuronio).has_value());
    CHECK_FALSE(C::Fecha(c, Id::Select).has_value());
    CHECK_FALSE(C::Fecha(c, Id::Compilacao).has_value());
    // Aprendida, o combo vem junto, logo depois dela - e nao conta na classe.
    CHECK(C::Aprender(c, Id::Agentes) == Id::Compilacao);
    CHECK(c.Itens() == std::vector<Id>{Id::Select, Id::OrderBy, Id::Pipeline, Id::Agentes, Id::Compilacao});
    CHECK(C::DaClasse(c, Tipo::Tiro) == 3);
    CHECK(C::Etiqueta(c, Tipo::Tiro) == "TIRO 3/3");
    // A quarta de tiro ja nao fecha nada, e a etiqueta para em 3/3.
    CHECK_FALSE(C::Fecha(c, Id::Predicao).has_value());
    CHECK_FALSE(C::Aprender(c, Id::Predicao).has_value());
    CHECK(c.Itens().size() == 6u);
    CHECK(C::DaClasse(c, Tipo::Tiro) == 4);
    CHECK(C::Etiqueta(c, Tipo::Tiro) == "TIRO 3/3");
    // O combo se escreve em chaves como os outros: a simulacao mede com e sem ele (S10).
    CHECK(Aprendizados::Chaves(c) == "select,orderby,pipeline,agentes,compilacao,predicao");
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
    Aprendizados::Caderno raspao = Aprendizados::LerChaves("orderby,avl");
    CHECK(C::Aprender(raspao, Id::Overclock) == Id::OffByOne);
    Aprendizados::Caderno pontoExtra = Aprendizados::LerChaves("trigger,realloc");
    CHECK(C::Etiqueta(pontoExtra, Tipo::PontoExtra) == "PONTO EXTRA 2/3");
    CHECK(C::Aprender(pontoExtra, Id::Dma) == Id::Overflow);
    Aprendizados::Caderno foco = Aprendizados::LerChaves("lote,polling");
    CHECK(C::Etiqueta(foco, Tipo::Foco) == "FOCO 2/3");
    CHECK(C::Aprender(foco, Id::Mutex) == Id::ModoKernel);
}

TEST_CASE("Aprendizados: as classes que cada plano de semestre deixa fechar") {
    namespace C = Aprendizados::Combos;
    using Aprendizados::Tipo;
    const std::vector<Tipo> todas(Aprendizados::kTipos.begin(), Aprendizados::kTipos.end());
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
    // A INF 451 tem todas as classes (passo 12): com outras duas, fecham todas.
    CHECK(C::Possiveis({"INF451", "INF220", "INF213", "INF110"}) == todas);
    CHECK(C::Possiveis({}).empty());
}

TEST_CASE("Aprendizados: a Duvida compilada vale uma por poder de tiro") {
    using Aprendizados::Caderno;
    // A compilacao vale uma Duvida por poder de tiro do caderno, e no minimo tres.
    CHECK(Aprendizados::Compilacao::Vale(Caderno{}) == 3);
    CHECK(Aprendizados::Compilacao::Vale(Aprendizados::LerChaves("select,pipeline,agentes,compilacao")) == 3);
    CHECK(Aprendizados::Compilacao::Vale(Aprendizados::LerChaves("select,pipeline,agentes,compilacao,predicao")) == 4);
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
    CHECK(sairam.size() == 6u);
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
        // Um de cada materia que tem: um dos sete da INF 213, da INF 250, da INF 420 e da INF 451 (o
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
    CHECK(Semestre::CartaDoMontador(Aprendizados::Caderno{}, {Id::Select, Id::OrderBy, Id::Rollback}) == 0);
    CHECK(Semestre::CartaDoMontador(LerChaves("agentes"), {Id::OrderBy, Id::Select, Id::Rollback}) == 1);
    // Dois de defesa e um de tiro: a de defesa.
    CHECK(Semestre::CartaDoMontador(LerChaves("agentes,lista,heap"), {Id::Select, Id::Rollback}) == 1);
    // No empate, a primeira; e o combo nao conta na classe.
    CHECK(Semestre::CartaDoMontador(LerChaves("agentes,neuronio"), {Id::OrderBy, Id::Select}) == 0);
    CHECK(Semestre::CartaDoMontador(LerChaves("compilacao,neuronio"), {Id::Select, Id::OrderBy}) == 1);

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
          "Aprendizados: overclock, árvore de busca, SELECT, agentes, linkagem (combo).");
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
    // Com tres, so os nomes: as pecas nao cabem na linha.
    d.Aprender(Id::Rpc);
    CHECK(QuadroDoSemestre::Conexoes(d) == "Conexões: desvio 301, dados de treino, proxy reverso.");
    using Aprendizados::Conexao;
    CHECK(QuadroDoSemestre::Nomes({Conexao::Desvio}) == "desvio 301");
    CHECK(QuadroDoSemestre::Nomes({Conexao::Desvio, Conexao::Await, Conexao::Finally}) == "desvio 301, await e finally");
    // E o plano da carta: as provas que vem, da mais proxima para a mais longe.
    CHECK(QuadroDoSemestre::Plano({}, Id::Redirecionado, {"INF310", "INF420"}, {}, 2) ==
          "Pode virar conexão: proxy reverso, com RPC (INF310); desvio 301, com guardrails (INF420).");
    CHECK(QuadroDoSemestre::Plano({}, Id::Redirecionado, {"INF310", "INF420"}, {}, 1) ==
          "Pode virar conexão: proxy reverso, com RPC (INF310).");
    CHECK(QuadroDoSemestre::Plano({}, Id::Redirecionado, {"INF451"}, {}, 2).empty());
}

TEST_CASE("Aprendizados: na escolha, a conexao lembra o que faz o outro poder") {
    using Aprendizados::Conexao;
    namespace C = Aprendizados::Conexoes;
    const auto daReturn = QuadroDoSemestre::RecadosDasConexoes(Id::TryCatch, {Conexao::Finally}, {}, 1);
    REQUIRE(daReturn.size() == 1);
    CHECK(daReturn[0].linha == "finally: Quando o try/catch salva você, a Dúvida do return é lançada na hora.");
    CHECK(daReturn[0].lembrete == "Você já tem return: Uma Dúvida especial acerta e volta. Pegue-a para lançar de novo.");
    // Em todas, com qualquer das duas pecas na mesa, o lembrete e o da outra.
    for (const C::Descricao& d : C::Lista()) {
        CAPTURE(d.nome);
        const auto comA = QuadroDoSemestre::RecadosDasConexoes(d.a, {d.id}, {}, 1);
        const auto comB = QuadroDoSemestre::RecadosDasConexoes(d.b, {}, {d.id}, 0);
        CHECK(comA.at(0).lembrete == "Você já tem " + Aprendizados::Da(d.b).nome + ": " + Aprendizados::Da(d.b).linha);
        CHECK(comB.at(0).lembrete == "J1 tem " + Aprendizados::Da(d.a).nome + ": " + Aprendizados::Da(d.a).linha);
    }
}

TEST_CASE("Aprendizados: os recados da carta se revezam") {
    const float vez = QuadroDoSemestre::kTempoDoRecado;
    CHECK(QuadroDoSemestre::RecadoDaVez(0, 100.0f) == 0);
    CHECK(QuadroDoSemestre::RecadoDaVez(1, 100.0f) == 0);
    CHECK(QuadroDoSemestre::RecadoDaVez(3, 0.0f) == 0);
    CHECK(QuadroDoSemestre::RecadoDaVez(3, vez * 0.9f) == 0);
    CHECK(QuadroDoSemestre::RecadoDaVez(3, vez * 1.1f) == 1);
    CHECK(QuadroDoSemestre::RecadoDaVez(3, vez * 2.1f) == 2);
    CHECK(QuadroDoSemestre::RecadoDaVez(3, vez * 3.1f) == 0);
}

//
// O Modo Foco no Modo Semestre (requisitos-semestre.md, D20 e 4.10): quem o libera, as contas que os poderes da
// classe dividem e as regras de cada um.
//

#include "doctest.h"

#include <cmath>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "../Source/Curso/Aprendizados/Aprendizados.h"

namespace F = Aprendizados::Foco;
using Aprendizados::Id;
using Aprendizados::LerChaves;

namespace {
    /// Os treze da classe, um por materia que da carta.
    std::vector<Id> DaClasse() {
        std::vector<Id> ids;
        for (const Aprendizados::Descricao& d : Aprendizados::Catalogo()) {
            if (d.tipo == Aprendizados::Tipo::Foco && !Aprendizados::Combos::E(d.id)) ids.push_back(d.id);
        }
        return ids;
    }
}

TEST_CASE("Foco: sem a classe ele e trancado; o primeiro dela, de qualquer materia, o libera") {
    // Nem os poderes de outras classes, nem um combo delas, o liberam.
    const Aprendizados::Caderno semEla = LerChaves("select,orderby,rollback,distinct,compilacao");
    CHECK_FALSE(F::Liberado({}));
    CHECK_FALSE(F::Liberado(semEla));

    const std::vector<Id> daClasse = DaClasse();
    CHECK(daClasse.size() == 13u);
    std::set<std::string> materias;
    for (const Id id : daClasse) {
        CAPTURE(Aprendizados::Da(id).chave);
        materias.insert(Aprendizados::Da(id).materia);
        CHECK(F::Libera({}, id));
        CHECK(F::Libera(semEla, id));
        Aprendizados::Caderno c = semEla;
        c.Aprender(id);
        CHECK(F::Liberado(c));
        // So a primeira libera: a segunda da classe, nao.
        for (const Id outra : daClasse) CHECK_FALSE(F::Libera(c, outra));
    }
    CHECK(materias.size() == daClasse.size());
    CHECK_FALSE(F::Libera({}, Id::Select));
    CHECK_FALSE(F::Libera({}, Id::Overflow));
}

TEST_CASE("Foco: a conta enche com o foco segurado, espera cheia e para onde esta quando ele solta") {
    F::Conta conta(2.0f);
    CHECK(conta.Fracao() == 0.0f);
    conta.Andar(0.5f);
    CHECK(conta.Segundos() == doctest::Approx(0.5f));
    CHECK(conta.Fracao() == doctest::Approx(0.25f));
    // Sem andar, ela nao perde nada; e o tempo nao volta.
    conta.Andar(0.0f);
    conta.Andar(-1.0f);
    CHECK(conta.Segundos() == doctest::Approx(0.5f));
    CHECK_FALSE(conta.Cheia());
    // Uma conexao da uma fracao dela.
    conta.Encher(0.5f);
    CHECK(conta.Segundos() == doctest::Approx(1.5f));
    conta.Andar(9.0f);
    CHECK(conta.Cheia());
    CHECK(conta.Fracao() == doctest::Approx(1.0f));
    CHECK(conta.Esvaziar() == doctest::Approx(2.0f));
    CHECK(conta.Segundos() == 0.0f);
    CHECK_FALSE(conta.Cheia());
}

TEST_CASE("Foco: o que dura enquanto ele segura abre e fecha aos poucos, sem passar dos limites") {
    F::Abertura a(0.5f);
    a.Andar(false, 1.0f);
    CHECK(a.Quanto() == 0.0f);
    a.Andar(true, 0.25f);
    CHECK(a.Quanto() == doctest::Approx(0.5f));
    a.Andar(true, 9.0f);
    CHECK(a.Quanto() == 1.0f);
    a.Andar(false, 0.125f);
    CHECK(a.Quanto() == doctest::Approx(0.75f));
    a.Andar(false, 9.0f);
    CHECK(a.Quanto() == 0.0f);
}

TEST_CASE("Foco: os numeros escritos na carta sao os das regras") {
    namespace A = Aprendizados;
    const auto carta = [](const Id id, const std::size_t k) { return A::Da(id).numeros.at(k).texto; };
    // "2", "1,5": como a carta escreve.
    const auto n = [](const float valor) {
        const long decimos = std::lround(10.0f * valor);
        return std::to_string(decimos / 10) + (decimos % 10 == 0 ? "" : "," + std::to_string(decimos % 10));
    };
    CHECK(carta(Id::Join, 0) == "a cada " + n(A::Join::kEntre) + " s no foco");
    CHECK(carta(Id::Recursao, 0) == n(1.0f / A::Recursao::kChamada) + " por segundo, até " + std::to_string(A::Recursao::kMaximo));
    CHECK(carta(Id::BuscaBinaria, 0) == "a cada " + n(A::BuscaBinaria::kPasso) + " s no foco");
    CHECK(carta(Id::Polling, 0) == "a cada " + n(A::Polling::kEntre) + " s no foco");
    CHECK(carta(Id::Gerador, 0) == "a cada " + n(A::Gerador::kEntre) + " s no foco");
    CHECK(carta(Id::While, 0) == n(1.0f / A::While::kVolta) + " por segundo");
    CHECK(carta(Id::While, 1) == "até " + std::to_string(A::While::kMaximo) + " Dúvidas");
    CHECK(carta(Id::Mutex, 0) == "após " + n(A::Mutex::kTranca) + " s");
    CHECK(carta(Id::Mutex, 2) == "volta em " + n(A::Mutex::kRecarga) + " s");
    CHECK(carta(Id::Lote, 0) == "até " + n(A::Lote::kSegundos) + " s no foco");
    CHECK(carta(Id::Lote, 1) == "até " + std::to_string(A::Lote::kMaximo) + " Dúvidas");
    CHECK(carta(Id::Amostragem, 0) == n(1.0f / A::Amostragem::kEntre) + " tiros por segundo");
    CHECK(carta(Id::Amostragem, 1) == "até " + std::to_string(A::Amostragem::kMaximo) + " tiros");
    CHECK(carta(Id::CodeFreeze, 0) == "a cada " + n(A::CodeFreeze::kRecarga) + " s");
    CHECK(carta(Id::CodeFreeze, 1) == "por " + n(A::CodeFreeze::kDura) + " s");
    CHECK(carta(Id::Sleep, 0) == "até " + n(A::Sleep::kMaximo) + " s no foco");
}

TEST_CASE("Foco: a INF 213 e a INF 340 - as ondas da recursao e a sequencia do gerador") {
    namespace R = Aprendizados::Recursao;
    // Cada retorno cobre o de dentro, e o ultimo nao passa do campo.
    for (int k = 1; k < R::kMaximo; ++k) CHECK(R::Onda(k) > R::Onda(k - 1));
    CHECK(R::Onda(0) == doctest::Approx(R::kOnda));
    CHECK(R::Onda(-4) == R::Onda(0));
    CHECK(R::Onda(99) == R::Onda(R::kMaximo - 1));

    namespace G = Aprendizados::Gerador;
    std::vector<int> sequencia;
    for (int n = 0; n < G::kTermos + 2; ++n) sequencia.push_back(G::Termo(n));
    CHECK(sequencia == std::vector<int>{1, 1, 2, 3, 5, 8, 1, 1});
    CHECK(G::Termo(-2) == 1);
}

TEST_CASE("Foco: a INF 331 - a palavra vazia encolhe a hitbox ate 3 px, e so conta o tiro que ela salvou") {
    namespace P = Aprendizados::PalavraVazia;
    constexpr float kInteiro = 6.4f;
    CHECK(P::Raio(kInteiro, 0.0f) == doctest::Approx(kInteiro));
    CHECK(P::Raio(kInteiro, 1.0f) == doctest::Approx(3.0f));
    CHECK(P::Raio(kInteiro, 0.5f) == doctest::Approx(4.7f));
    // Nunca menos que 3 px, nem quando a hitbox de sempre ja e pequena; e ela nao cresce.
    CHECK(P::Raio(kInteiro, 7.0f) == P::Raio(kInteiro, 1.0f));
    CHECK(P::Raio(3.5f, 1.0f) == doctest::Approx(3.0f));
    CHECK(P::Raio(2.0f, 1.0f) == doctest::Approx(2.0f));

    const float agora = P::Raio(kInteiro, 1.0f);
    constexpr float kTiro = 8.0f;
    CHECK(P::Salvou(kInteiro + kTiro - 0.5f, kTiro, kInteiro, agora));
    // Longe dos dois, ele nem encostaria; no meio, acerta mesmo encolhida.
    CHECK_FALSE(P::Salvou(kInteiro + kTiro + 0.5f, kTiro, kInteiro, agora));
    CHECK_FALSE(P::Salvou(agora + kTiro - 0.1f, kTiro, kInteiro, agora));
    // Aberta, nada muda.
    CHECK_FALSE(P::Salvou(kInteiro + kTiro - 0.5f, kTiro, kInteiro, kInteiro));
}

TEST_CASE("Foco: a INF 332 - a busca binaria descarta sempre a metade em que o aluno nao esta") {
    namespace B = Aprendizados::BuscaBinaria;
    constexpr float kEsquerda = 100.0f, kDireita = 900.0f;
    for (const float x : {110.0f, 499.0f, 500.0f, 640.0f, 890.0f}) {
        CAPTURE(x);
        B::Busca busca;
        CHECK(busca.Passos() == 0);
        float largura = kDireita - kEsquerda;
        for (int k = 1; k <= B::kPassos; ++k) {
            const B::Trecho antes = k == 1 ? B::Trecho{kEsquerda, kDireita} : busca.Resta();
            const B::Trecho fora = busca.Passo(x, kEsquerda, kDireita);
            largura /= 2.0f;
            CHECK(busca.Passos() == k);
            CHECK(busca.Resta().Tem(x));
            // As duas metades juntas sao o trecho de antes, sem buraco.
            CHECK(busca.Resta().hi - busca.Resta().lo == doctest::Approx(largura));
            CHECK(fora.hi - fora.lo == doctest::Approx(largura));
            CHECK(std::min(fora.lo, busca.Resta().lo) == doctest::Approx(antes.lo));
            CHECK(std::max(fora.hi, busca.Resta().hi) == doctest::Approx(antes.hi));
        }
        // Achou: o proximo passo comeca do campo inteiro.
        const B::Trecho fora = busca.Passo(x, kEsquerda, kDireita);
        CHECK(busca.Passos() == 1);
        CHECK(fora.hi - fora.lo == doctest::Approx((kDireita - kEsquerda) / 2.0f));
    }
    // Quem saiu do trecho e procurado de novo, do comeco; e uma conexao tambem recomeca.
    B::Busca busca;
    busca.Passo(150.0f, kEsquerda, kDireita);
    busca.Passo(150.0f, kEsquerda, kDireita);
    const B::Trecho fora = busca.Passo(850.0f, kEsquerda, kDireita);
    CHECK(busca.Passos() == 1);
    CHECK(fora.lo == doctest::Approx(kEsquerda));
    CHECK(fora.hi == doctest::Approx(500.0f));
    busca.Recomecar();
    CHECK(busca.Passos() == 0);
}

TEST_CASE("Foco: a INF 321 e a INF 110 - a resposta do servidor, e o laco que gira e barra") {
    CHECK(std::string(Aprendizados::Polling::Resposta(3)) == "200 OK");
    CHECK(std::string(Aprendizados::Polling::Resposta(0)) == "304");

    namespace W = Aprendizados::While;
    for (int n = 1; n <= W::kMaximo; ++n) {
        CAPTURE(n);
        for (int k = 0; k < n; ++k) {
            CHECK(W::Lugar(k, n, 0.37f).Length() == doctest::Approx(W::kRaio));
            // Uma volta inteira a cada kVolta.
            CHECK((W::Lugar(k, n, 0.37f + W::kVolta) - W::Lugar(k, n, 0.37f)).Length() < 0.1f);
        }
        // A mesma distancia de uma a outra.
        const float lado = (W::Lugar(1 % n, n, 0.0f) - W::Lugar(0, n, 0.0f)).Length();
        for (int k = 0; k < n; ++k) {
            CHECK((W::Lugar((k + 1) % n, n, 0.0f) - W::Lugar(k, n, 0.0f)).Length() == doctest::Approx(lado).epsilon(0.01));
        }
    }
    // A primeira entra em cima do aluno.
    CHECK(W::Lugar(0, 1, 0.0f).x == doctest::Approx(0.0f).epsilon(0.01));
    CHECK(W::Lugar(0, 1, 0.0f).y == doctest::Approx(-W::kRaio));
    CHECK(W::Encosta(Vector2(0.0f, 0.0f), Vector2(W::kRaioDaDuvida + 7.0f, 0.0f), 8.0f));
    CHECK_FALSE(W::Encosta(Vector2(0.0f, 0.0f), Vector2(W::kRaioDaDuvida + 9.0f, 0.0f), 8.0f));
}

TEST_CASE("Foco: a INF 420 - o lote enche aos poucos, e cada Duvida tem a sua casa na matriz") {
    namespace L = Aprendizados::Lote;
    CHECK(L::Quantas(0.0f) == 0);
    CHECK(L::Quantas(0.5f) == L::kMaximo / 2);
    CHECK(L::Quantas(1.0f) == L::kMaximo);
    CHECK(L::Quantas(-1.0f) == 0);
    CHECK(L::Quantas(3.0f) == L::kMaximo);
    for (int k = 1; k <= 100; ++k) CHECK(L::Quantas(0.01f * static_cast<float>(k)) >= L::Quantas(0.01f * static_cast<float>(k - 1)));
    // A matriz: cada uma na sua casa, e o centro no meio delas.
    std::set<std::pair<int, int>> casas;
    Vector2 soma(0.0f, 0.0f);
    for (int k = 0; k < L::kMaximo; ++k) {
        const Vector2 onde = L::Lugar(k);
        casas.insert({static_cast<int>(std::lround(onde.x * 10.0f)), static_cast<int>(std::lround(onde.y * 10.0f))});
        soma = soma + onde;
    }
    CHECK(casas.size() == static_cast<std::size_t>(L::kMaximo));
    CHECK(soma.Length() == doctest::Approx(0.0f).epsilon(0.01));
    CHECK(L::Lugar(0).x < 0.0f);
    CHECK(L::Lugar(0).y < 0.0f);
}

TEST_CASE("Foco: a INF 451 - quem dorme acorda com o que dormiu, ate o limite, e o toque no botao nao vale") {
    namespace S = Aprendizados::Sleep;
    S::Sono sono;
    sono.Dormir(0.5f * S::kMinimo);
    CHECK(sono.Acordar() == 0.0f);
    CHECK(sono.Guardados() == 0.0f);

    sono.Dormir(1.5f);
    CHECK(sono.Acordar() == doctest::Approx(1.5f));
    // Acordado, comeca de novo do zero.
    CHECK(sono.Guardados() == 0.0f);

    for (int k = 0; k < 1000; ++k) sono.Dormir(0.016f);
    CHECK(sono.Guardados() == doctest::Approx(S::kMaximo));
    // As conexoes passam do que o foco guarda, ate o teto delas, e o foco nao tira o que elas deram.
    sono.Somar(1.0f);
    CHECK(sono.Guardados() == doctest::Approx(S::kMaximo + 1.0f));
    sono.Dormir(0.016f);
    CHECK(sono.Guardados() == doctest::Approx(S::kMaximo + 1.0f));
    sono.Somar(99.0f);
    CHECK(sono.Acordar() == doctest::Approx(S::kTeto));
}

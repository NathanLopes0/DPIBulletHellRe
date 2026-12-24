//
// Os poderes que respondem ao que o aluno faz (requisitos-semestre.md, secao 7.8, leva 6): em vez de um
// relogio, o que os provoca e um acerto, uma corrida, um lugar do campo. Aqui, as regras puras deles.
//

#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

#include "../Source/Curso/Aprendizados/Alvos.h"
#include "../Source/Curso/Aprendizados/Poderes/INF110.h"
#include "../Source/Curso/Aprendizados/Poderes/INF220.h"
#include "../Source/Curso/Aprendizados/Poderes/INF221.h"
#include "../Source/Curso/Aprendizados/Poderes/INF310.h"
#include "../Source/Curso/Aprendizados/Poderes/INF425.h"
#include "../Source/Curso/Aprendizados/Poderes/INF451.h"

TEST_CASE("Reativos: a regressao melhora a cada epoca, ate toda Duvida, e tres erros seguidos a zeram") {
    namespace R = Aprendizados::Regressao;
    const auto miram = [](const R::Modelo& m) {
        int n = 0;
        for (int k = 0; k < 12; ++k) n += m.Mira(k) ? 1 : 0;
        return n;
    };
    R::Modelo modelo;
    CHECK_FALSE(modelo.Mira(-1));
    CHECK(miram(modelo) == 3);
    CHECK(modelo.Aprendeu() == 0.0f);
    std::vector<int> porEpoca;
    for (int epoca = 1; epoca < R::kDe; ++epoca) {
        for (int k = 1; k < R::kEpoca; ++k) CHECK_FALSE(modelo.Acertou());
        CHECK(modelo.Acertou());
        porEpoca.push_back(miram(modelo));
    }
    CHECK(porEpoca == std::vector<int>{4, 6, 12});
    CHECK(modelo.Aprendeu() == doctest::Approx(1.0f));
    CHECK_FALSE(modelo.Acertou());
    // Um acerto no meio, e os erros recomecam a contar; seguidos, zeram o modelo.
    for (int k = 1; k < R::kErros; ++k) CHECK_FALSE(modelo.Errou());
    modelo.Acertou();
    for (int k = 1; k < R::kErros; ++k) CHECK_FALSE(modelo.Errou());
    CHECK(miram(modelo) == 12);
    CHECK(modelo.Errou());
    CHECK(miram(modelo) == 3);
    CHECK(modelo.Aprendeu() == 0.0f);
    // Sem nada aprendido, nao ha o que perder.
    bool perdeu = false;
    for (int k = 0; k < 2 * R::kErros; ++k) perdeu = modelo.Errou() || perdeu;
    CHECK_FALSE(perdeu);
}

TEST_CASE("Reativos: a bala de prata sai carregada pelos acertos, e levar tiro tira metade da carga") {
    namespace B = Aprendizados::BalaDePrata;
    B::Carga carga;
    for (int k = 1; k < B::kCarga; ++k) carga.Acertou();
    CHECK_FALSE(carga.Sair());
    carga.Apanhou();
    CHECK(carga.Fracao() == doctest::Approx(static_cast<float>((B::kCarga - 1) / 2) / B::kCarga));
    for (int k = 0; k < 3 * B::kCarga; ++k) carga.Acertou();
    CHECK(carga.Fracao() == doctest::Approx(1.0f));
    // Sai uma, e a carga recomeca do zero.
    CHECK(carga.Sair());
    CHECK_FALSE(carga.Sair());
    CHECK(carga.Fracao() == 0.0f);
}

TEST_CASE("Reativos: os tiros mais perto, do mais perto ao mais longe, ate a quantia e o alcance") {
    using Aprendizados::Alvos::OsMaisPerto;
    const std::vector<Vector2> onde{Vector2(100.0f, 0.0f), Vector2(0.0f, 60.0f), Vector2(-60.0f, 0.0f), Vector2(0.0f, 10.0f)};
    // No empate, a ordem de antes.
    CHECK(OsMaisPerto(Vector2::Zero, onde, 500.0f, 10) == std::vector<std::size_t>{3, 1, 2, 0});
    CHECK(OsMaisPerto(Vector2::Zero, onde, 500.0f, 2) == std::vector<std::size_t>{3, 1});
    // O alcance vale na beira.
    CHECK(OsMaisPerto(Vector2::Zero, onde, 60.0f, 10) == std::vector<std::size_t>{3, 1, 2});
    CHECK(OsMaisPerto(Vector2::Zero, onde, 5.0f, 10).empty());
    CHECK(OsMaisPerto(Vector2::Zero, onde, 500.0f, 0).empty());
    CHECK(OsMaisPerto(Vector2::Zero, {}, 500.0f, 10).empty());
}

TEST_CASE("Reativos: o derrubavel mais perto, para o ponteiro, o agente que defende e a Duvida gulosa") {
    using Aprendizados::Alvos::MaisPerto;
    const std::vector<Vector2> onde{Vector2(100.0f, 0.0f), Vector2(0.0f, 60.0f), Vector2(-60.0f, 0.0f)};
    CHECK(MaisPerto(Vector2::Zero, onde, 500.0f) == 1);
    CHECK(MaisPerto(Vector2(90.0f, 0.0f), onde, 500.0f) == 0);
    // O alcance vale na beira; fora dele, nenhum.
    CHECK(MaisPerto(Vector2::Zero, onde, 60.0f) == 1);
    CHECK(MaisPerto(Vector2::Zero, onde, 59.0f) == -1);
    CHECK(MaisPerto(Vector2::Zero, {}, 500.0f) == -1);
}

TEST_CASE("Reativos: dois tiros que chegam juntos ao mesmo lugar se destroem, e os que se afastam nao") {
    namespace C = Aprendizados::CondicaoDeCorrida;
    const auto tiro = [](const float x, const float y, const float vx, const float vy) {
        return C::Tiro{Vector2(x, y), Vector2(vx, vy), 10.0f};
    };
    // Um contra o outro, encostados; a mesma distancia, indo embora - os pedacos de um que se abriu.
    CHECK(C::Cruzam(tiro(-9.0f, 0.0f, 100.0f, 100.0f), tiro(9.0f, 0.0f, -100.0f, 100.0f)));
    CHECK_FALSE(C::Cruzam(tiro(-9.0f, 0.0f, -100.0f, 100.0f), tiro(9.0f, 0.0f, 100.0f, 100.0f)));
    // Longe, ainda nao; a folga vale.
    CHECK_FALSE(C::Cruzam(tiro(-15.0f, 0.0f, 100.0f, 100.0f), tiro(15.0f, 0.0f, -100.0f, 100.0f)));
    CHECK(C::Cruzam(tiro(-11.5f, 0.0f, 100.0f, 100.0f), tiro(11.5f, 0.0f, -100.0f, 100.0f)));
    // Quase lado a lado, o de tras alcancando o da frente: os rumos sao os mesmos.
    CHECK_FALSE(C::Cruzam(tiro(0.0f, -9.0f, 0.0f, 200.0f), tiro(0.0f, 9.0f, 10.0f, 100.0f)));
    // Parado, nao ha rumo.
    CHECK_FALSE(C::Cruzam(tiro(-9.0f, 0.0f, 100.0f, 0.0f), tiro(9.0f, 0.0f, 0.0f, 0.0f)));

    // O par mais perto do aluno, e so no alcance.
    const std::vector<C::Tiro> tiros{tiro(-9.0f, 150.0f, 100.0f, 100.0f), tiro(9.0f, 150.0f, -100.0f, 100.0f),
                                     tiro(0.0f, 400.0f, 0.0f, 100.0f),
                                     tiro(41.0f, 0.0f, 100.0f, 100.0f), tiro(59.0f, 0.0f, -100.0f, 100.0f)};
    using Par = std::pair<std::size_t, std::size_t>;
    const auto perto = C::Par(Vector2::Zero, tiros);
    REQUIRE(perto.has_value());
    CHECK(*perto == Par{3, 4});
    CHECK(*C::Par(Vector2(0.0f, 200.0f), tiros) == Par{0, 1});
    CHECK_FALSE(C::Par(Vector2(900.0f, 0.0f), tiros).has_value());
    CHECK_FALSE(C::Par(Vector2::Zero, {}).has_value());
}

TEST_CASE("Reativos: o kill -9 escolhe o tiro que acerta primeiro, e nao o mais perto") {
    namespace K = Aprendizados::Kill9;
    CHECK(*K::Chega(Vector2(0.0f, -100.0f), Vector2(0.0f, 200.0f), 20.0f) == doctest::Approx(0.4f));
    CHECK(*K::Chega(Vector2(0.0f, -10.0f), Vector2(0.0f, -200.0f), 20.0f) == 0.0f);
    CHECK_FALSE(K::Chega(Vector2(0.0f, -100.0f), Vector2(0.0f, -200.0f), 20.0f).has_value());
    CHECK_FALSE(K::Chega(Vector2(30.0f, -100.0f), Vector2(0.0f, 200.0f), 20.0f).has_value());
    CHECK_FALSE(K::Chega(Vector2(0.0f, -100.0f), Vector2::Zero, 20.0f).has_value());

    const Vector2 aluno(500.0f, 500.0f);
    const float raio = 5.0f;
    const Vector2 parado = Vector2::Zero;
    const auto tiro = [&](const float dx, const float dy, const float vx, const float vy) {
        return K::Tiro{aluno + Vector2(dx, dy), Vector2(vx, vy), 8.0f};
    };
    // O mais perto passa do lado; dos dois que vem nele, o mais longe e mais rapido e chega antes.
    const std::vector<K::Tiro> tiros{tiro(-30.0f, 0.0f, 0.0f, 300.0f), tiro(0.0f, -50.0f, 0.0f, 150.0f),
                                     tiro(0.0f, 80.0f, 0.0f, -600.0f)};
    CHECK(K::Alvo(aluno, parado, raio, tiros) == 2u);
    CHECK(K::Alvo(aluno, parado, raio, {tiros[0], tiros[1]}) == 1u);
    CHECK_FALSE(K::Alvo(aluno, parado, raio, {tiros[0]}).has_value());
    // Andando para cima do que passaria do lado, e ele que acerta.
    CHECK(K::Alvo(aluno, Vector2(-300.0f, 0.0f), raio, {tiro(-30.0f, 0.0f, 0.0f, 0.0f)}) == 0u);
    // O que ainda demora mais que o horizonte nao conta.
    const float longe = raio + 8.0f + K::kFolga + 100.0f;
    CHECK(K::Alvo(aluno, parado, raio, {tiro(0.0f, -longe, 0.0f, 100.0f / (K::kHorizonte - 0.01f))}) == 0u);
    CHECK_FALSE(K::Alvo(aluno, parado, raio, {tiro(0.0f, -longe, 0.0f, 100.0f / (K::kHorizonte + 0.01f))}).has_value());
    CHECK_FALSE(K::Alvo(aluno, parado, raio, {}).has_value());
}

TEST_CASE("Reativos: a fila que o LIMIT deixou sai toda, aos poucos, antes da proxima vez") {
    using namespace Aprendizados::Limit;
    constexpr float kDt = 0.016f;
    CHECK(kEscoa < kRitmo.periodo - kRitmo.duracao);
    /// Em quanto tempo sai uma fila de 'n', e o maior punhado que sai num quadro.
    const auto sai = [&](const int n) {
        Vazao vazao;
        vazao.Comecar(n);
        int sairam = 0;
        int punhado = 0;
        float t = 0.0f;
        while (sairam < n && t < 60.0f) {
            const int agora = vazao.Andar(kDt);
            punhado = std::max(punhado, agora);
            sairam += agora;
            t += kDt;
        }
        return std::pair<float, int>{t, punhado};
    };
    CHECK(sai(5).first == doctest::Approx(5.0f * kSaida).epsilon(0.02));
    CHECK(sai(200).first == doctest::Approx(kEscoa).epsilon(0.02));
    CHECK(sai(5).second == 1);
    CHECK(sai(200).second == 1);
    CHECK(sai(0).first == 0.0f);
}

TEST_CASE("Reativos: tres erros travam o professor, com um tempo entre uma trava e a outra") {
    namespace E = Aprendizados::ErroDeCompilacao;
    E::Compilador c;
    // Derrubar vale um erro, e kAcertos acertos tambem.
    for (int k = 1; k < E::kAcertos; ++k) c.Acertou();
    CHECK(c.Erros() == 0);
    c.Acertou();
    CHECK(c.Erros() == 1);
    c.Derrubou();
    CHECK(c.Erros() == 2);
    CHECK(c.Fracao() == doctest::Approx(2.0f / 3.0f));
    CHECK_FALSE(c.Andar(0.01f));
    c.Derrubou();
    CHECK(c.Fracao() == doctest::Approx(1.0f));
    CHECK(c.Andar(0.01f));
    CHECK(c.Erros() == 0);
    CHECK_FALSE(c.Andar(0.01f));
    // Cheio de novo logo depois, ele espera; erro a mais nao se guarda.
    for (int k = 0; k < 3 * E::kErros; ++k) c.Derrubou();
    CHECK(c.Erros() == E::kErros);
    float espera = 0.0f;
    while (!c.Andar(0.01f) && espera < 60.0f) espera += 0.01f;
    CHECK(espera == doctest::Approx(E::kEntre).epsilon(0.01));
    CHECK_FALSE(c.Andar(E::kEntre));
}

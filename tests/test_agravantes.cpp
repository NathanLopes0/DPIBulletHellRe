//
// Os agravantes do semestre (requisitos-semestre.md, S7): as regras puras de Curso/Agravantes.
//

#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

#include "../Source/Curso/Agravantes/Agravantes.h"

TEST_CASE("Agravantes: cada materia com o dela, os niveis e os derrubaveis") {
    CHECK(Agravantes::DaMateria("INF420") == Agravantes::Id::MapaDeCalor);
    // As duas primeiras faceis nunca sao a terceira prova, e nao tem o delas.
    CHECK_FALSE(Agravantes::DaMateria("INF220").has_value());
    CHECK_FALSE(Agravantes::DaMateria("INF213").has_value());
    CHECK_FALSE(Agravantes::DaMateria("").has_value());
    CHECK(Agravantes::Nivel(0) == 1);
    CHECK(Agravantes::Nivel(2) == 2);
    CHECK(Agravantes::Nivel(7) == 3);
    // Um em cada tres e derrubavel: o terceiro, o sexto...
    CHECK_FALSE(Agravantes::Derrubavel(0));
    CHECK_FALSE(Agravantes::Derrubavel(1));
    CHECK(Agravantes::Derrubavel(2));
    CHECK(Agravantes::Derrubavel(5));
}

TEST_CASE("Agravantes: o mapa de calor aprende onde o aluno fica, e esquece aos poucos") {
    namespace M = Agravantes::MapaDeCalor;
    using Celulas = std::vector<std::pair<int, int>>;
    // Cada nivel fecha mais celulas, com mais tiros, mais rapidos.
    for (int n = 1; n < 3; ++n) {
        CHECK(M::Celulas(n + 1) > M::Celulas(n));
        CHECK(M::Tiros(n + 1) > M::Tiros(n));
        CHECK(M::Rapidez(n + 1) > M::Rapidez(n));
    }
    M::Mapa mapa;
    CHECK(mapa.MaisQuentes(3, 0.1f).empty());
    mapa.Aquecer(2, 3, 1.0f);
    CHECK(mapa.Calor(2, 3) == doctest::Approx(1.0f));
    CHECK(mapa.MaisQuentes(3, 0.1f) == Celulas{{2, 3}});
    // Uma meia-vida depois, o calor de antes caiu pela metade, e a celula nova e a mais quente.
    mapa.Aquecer(0, 0, M::kMeiaVida);
    CHECK(mapa.Calor(2, 3) == doctest::Approx(0.5f));
    CHECK(mapa.MaisQuentes(3, 0.1f) == Celulas{{0, 0}, {2, 3}});
    // Ate tantas, e so as que tem o calor pedido.
    CHECK(mapa.MaisQuentes(1, 0.1f) == Celulas{{0, 0}});
    CHECK(mapa.MaisQuentes(3, 0.6f) == Celulas{{0, 0}});
    // Fora da grade, nada aquece; e nada se le.
    mapa.Aquecer(M::kColunas, 0, 100.0f);
    CHECK(mapa.Calor(M::kColunas, 0) == 0.0f);
    CHECK(mapa.MaisQuentes(1, 0.0f) == Celulas{{0, 0}});
    // A celula de um ponto, presa dentro da grade.
    const Vector2 minimo(0.0f, 0.0f);
    const Vector2 maximo(800.0f, 600.0f);
    CHECK(M::Celula(Vector2(0.0f, 0.0f), minimo, maximo) == std::make_pair(0, 0));
    CHECK(M::Celula(Vector2(150.0f, 250.0f), minimo, maximo) == std::make_pair(1, 2));
    CHECK(M::Celula(Vector2(900.0f, -5.0f), minimo, maximo) == std::make_pair(M::kColunas - 1, 0));
    CHECK(M::Celula(Vector2(799.0f, 599.0f), minimo, maximo) == std::make_pair(M::kColunas - 1, M::kLinhas - 1));
}

TEST_CASE("Agravantes: o overfitting mira o caminho que o aluno acabou de fazer") {
    namespace O = Agravantes::Overfitting;
    CHECK(Agravantes::DaMateria("INF425") == Agravantes::Id::Overfitting);
    for (int n = 1; n < 3; ++n) {
        CHECK(O::Periodo(n + 1) < O::Periodo(n));
        CHECK(O::Tiros(n + 1) > O::Tiros(n));
        CHECK(O::Rapidez(n + 1) > O::Rapidez(n));
    }
    O::Caminho c;
    CHECK(c.Escolher(0.0f, 3).empty());
    // Um ponto a cada kPasso, so os do ultimo kJanela.
    for (int k = 0; k <= 40; ++k) c.Guardar(0.1f * static_cast<float>(k), Vector2(10.0f * static_cast<float>(k), 0.0f));
    CHECK(c.Tamanho() <= static_cast<std::size_t>(O::kJanela / O::kPasso) + 1);
    // Aos 4 s, contam os de 1 a 3 s: tres espalhados, do mais velho ao mais novo que conta.
    const std::vector<Vector2> tres = c.Escolher(4.0f, 3);
    REQUIRE(tres.size() == 3u);
    CHECK(tres.front().x >= 100.0f);
    CHECK(tres.back().x <= 300.0f);
    CHECK(tres.front().x < tres[1].x);
    CHECK(tres[1].x < tres.back().x);
    // Logo depois de chegar, nada conta ainda.
    O::Caminho novo;
    novo.Guardar(5.0f, Vector2(1.0f, 1.0f));
    CHECK(novo.Escolher(5.5f, 3).empty());
    CHECK(novo.Escolher(6.0f, 3).size() == 1u);
    // A parede mais perto; no meio, a da esquerda.
    CHECK(O::Parede(100.0f, 0.0f, 800.0f) == -1);
    CHECK(O::Parede(700.0f, 0.0f, 800.0f) == 1);
    CHECK(O::Parede(400.0f, 0.0f, 800.0f) == -1);
}

TEST_CASE("Agravantes: o deadlock fecha duas cortinas com corredores que nao batem") {
    namespace D = Agravantes::Deadlock;
    CHECK(Agravantes::DaMateria("INF310") == Agravantes::Id::Deadlock);
    for (int n = 1; n < 3; ++n) {
        CHECK(D::Periodo(n + 1) < D::Periodo(n));
        CHECK(D::Rapidez(n + 1) > D::Rapidez(n));
        CHECK(D::Corredores(n + 1) <= D::Corredores(n));
    }
    for (int nivel = 1; nivel <= 3; ++nivel) {
        for (int vez = 0; vez < 6; ++vez) {
            CAPTURE(nivel);
            CAPTURE(vez);
            const std::vector<int> esquerda = D::Vagas(nivel, -1, vez);
            const std::vector<int> direita = D::Vagas(nivel, 1, vez);
            // Cada corredor tem duas vagas livres.
            CHECK(esquerda.size() == static_cast<std::size_t>(D::kVagas - 2 * D::Corredores(nivel)));
            CHECK(direita.size() == esquerda.size());
            // Os corredores das duas nao batem: a vaga livre numa tem tiro na outra.
            int batem = 0;
            for (int v = 0; v < D::kVagas; ++v) {
                const bool livreE = std::find(esquerda.begin(), esquerda.end(), v) == esquerda.end();
                const bool livreD = std::find(direita.begin(), direita.end(), v) == direita.end();
                if (livreE && livreD) ++batem;
            }
            CHECK(batem == 0);
        }
    }
    // A cada vez, os corredores mudam.
    CHECK(D::Vagas(1, -1, 0) != D::Vagas(1, -1, 1));
}

TEST_CASE("Agravantes: a paginacao tira uma pagina da memoria de cada vez, em rodizio") {
    namespace P = Agravantes::Paginacao;
    CHECK(Agravantes::DaMateria("INF451") == Agravantes::Id::Paginacao);
    for (int n = 1; n < 3; ++n) {
        CHECK(P::Tiros(n + 1) >= P::Tiros(n));
        CHECK(P::Rapidez(n + 1) > P::Rapidez(n));
    }
    CHECK(P::Fora(0) == 0);
    CHECK(P::Fora(3) == 3);
    CHECK(P::Fora(4) == 0);
    CHECK(P::Fora(-2) == 0);
}

TEST_CASE("Agravantes: a convolucao varre o campo faixa a faixa com um kernel furado") {
    namespace C = Agravantes::Convolucao;
    CHECK(Agravantes::DaMateria("INF429") == Agravantes::Id::Convolucao);
    for (int n = 1; n < 3; ++n) {
        CHECK(C::Periodo(n + 1) < C::Periodo(n));
        CHECK(C::Rapidez(n + 1) > C::Rapidez(n));
    }
    CHECK(C::Faixa(0) == 0);
    CHECK(C::Faixa(5) == 1);
    CHECK(C::Faixa(-1) == 0);
    CHECK(C::DaEsquerda(0));
    CHECK_FALSE(C::DaEsquerda(1));
    constexpr int kCelulas = C::kLado * C::kLado;
    for (int vez = 0; vez < 12; ++vez) {
        const std::vector<int> um = C::Celulas(3, vez);
        const std::vector<int> dois = C::Celulas(1, vez);
        CHECK(um.size() == static_cast<std::size_t>(kCelulas - 1));
        CHECK(dois.size() == static_cast<std::size_t>(kCelulas - 2));
        CHECK(std::is_sorted(um.begin(), um.end()));
        CHECK(std::all_of(um.begin(), um.end(), [](const int c) { return c >= 0 && c < kCelulas; }));
    }
    // Na primeira vez o furo e o meio do kernel; depois ele anda.
    const std::vector<int> primeira = C::Celulas(3, 0);
    CHECK(std::find(primeira.begin(), primeira.end(), kCelulas / 2) == primeira.end());
    CHECK(C::Celulas(3, 1) != primeira);
}

TEST_CASE("Agravantes: o laco infinito traz de volta, pela borda oposta, parte dos tiros que saem") {
    namespace L = Agravantes::LacoInfinito;
    CHECK(Agravantes::DaMateria("INF110") == Agravantes::Id::LacoInfinito);
    CHECK(L::ACada(1) == 3);
    CHECK(L::ACada(3) == 1);
    CHECK_FALSE(L::Volta(1, 0));
    CHECK_FALSE(L::Volta(1, 1));
    CHECK(L::Volta(1, 2));
    CHECK(L::Volta(1, 5));
    CHECK(L::Volta(2, 1));
    CHECK(L::Volta(3, 0));
    CHECK_FALSE(L::Volta(3, -1));
    // O campo de (0, 0) a (800, 600).
    CHECK_FALSE(L::Dobrar(Vector2(400.0f, 300.0f), Vector2(100.0f, 0.0f), 0, 0, 800, 600).has_value());
    // Fora, mas voltando para dentro (um tiro que nasce fora do campo): nada.
    CHECK_FALSE(L::Dobrar(Vector2(-10.0f, 300.0f), Vector2(100.0f, 0.0f), 0, 0, 800, 600).has_value());
    const auto direita = L::Dobrar(Vector2(805.0f, 300.0f), Vector2(100.0f, 0.0f), 0, 0, 800, 600);
    REQUIRE(direita.has_value());
    CHECK(direita->x == doctest::Approx(5.0f));
    CHECK(direita->y == doctest::Approx(300.0f));
    const auto embaixo = L::Dobrar(Vector2(100.0f, 604.0f), Vector2(-20.0f, 80.0f), 0, 0, 800, 600);
    REQUIRE(embaixo.has_value());
    CHECK(embaixo->x == doctest::Approx(100.0f));
    CHECK(embaixo->y == doctest::Approx(4.0f));
    const auto canto = L::Dobrar(Vector2(-3.0f, -2.0f), Vector2(-50.0f, -50.0f), 0, 0, 800, 600);
    REQUIRE(canto.has_value());
    CHECK(canto->x == doctest::Approx(797.0f));
    CHECK(canto->y == doctest::Approx(598.0f));
}

TEST_CASE("Agravantes: o vazamento deixa parte dos tiros que saem boiando de volta no campo") {
    namespace V = Agravantes::Vazamento;
    CHECK(Agravantes::DaMateria("INF340") == Agravantes::Id::Vazamento);
    for (int n = 1; n < 3; ++n) {
        CHECK(V::ACada(n + 1) <= V::ACada(n));
        CHECK(V::Rapidez(n + 1) > V::Rapidez(n));
        CHECK(V::Maximo(n + 1) > V::Maximo(n));
    }
    CHECK_FALSE(V::Vaza(1, 0));
    CHECK(V::Vaza(1, 2));
    CHECK(V::Vaza(3, 1));
    CHECK_FALSE(V::Vaza(3, -1));
    // O campo de (0, 0) a (800, 600).
    const Vector2 dentro = V::Dentro(Vector2(812.0f, -4.0f), 0, 0, 800, 600);
    CHECK(dentro.x == doctest::Approx(800.0f - V::kDentro));
    CHECK(dentro.y == doctest::Approx(V::kDentro));
    const Vector2 boia = V::Boiar(Vector2(300.0f, -400.0f), 25.0f);
    CHECK(boia.x == doctest::Approx(-15.0f));
    CHECK(boia.y == doctest::Approx(20.0f));
    const Vector2 parado = V::Boiar(Vector2(0.0f, 0.0f), 25.0f);
    CHECK(parado.x == doctest::Approx(0.0f));
    CHECK(parado.y == doctest::Approx(0.0f));
}

TEST_CASE("Agravantes: a mutacao muda alguns tiros no ar, espalhados e em rodizio") {
    namespace M = Agravantes::Mutacao;
    CHECK(Agravantes::DaMateria("INF491") == Agravantes::Id::Mutacao);
    for (int n = 1; n < 3; ++n) {
        CHECK(M::Periodo(n + 1) < M::Periodo(n));
        CHECK(M::Quantos(n + 1) > M::Quantos(n));
    }
    CHECK(M::DaVez(0, 0) == M::Tipo::Maior);
    CHECK(M::DaVez(0, 1) == M::Tipo::MaisRapido);
    CHECK(M::DaVez(1, 1) == M::Tipo::Dividido);
    CHECK(M::DaVez(2, 1) == M::Tipo::Maior);
    CHECK(M::Escolher(0, 3).empty());
    CHECK(M::Escolher(2, 3) == std::vector<int>{0, 1});
    CHECK(M::Escolher(10, 4) == std::vector<int>{0, 2, 5, 7});
    const Vector2 girado = M::Girar(Vector2(100.0f, 0.0f), 90.0f);
    CHECK(girado.x == doctest::Approx(0.0f).epsilon(0.001));
    CHECK(girado.y == doctest::Approx(100.0f));
    CHECK(M::Girar(Vector2(30.0f, 40.0f), M::kAngulo).Length() == doctest::Approx(50.0f));
}

TEST_CASE("Agravantes: o scope creep repete, nas fases seguintes, as rajadas das anteriores") {
    namespace S = Agravantes::ScopeCreep;
    CHECK(Agravantes::DaMateria("INF221") == Agravantes::Id::ScopeCreep);
    CHECK(S::Periodo(3) < S::Periodo(1));
    const auto rajada = [](const float x, const int tiros) {
        return S::Rajada(static_cast<std::size_t>(tiros), S::Tiro{Vector2(x, 0.0f), Vector2(0.0f, 100.0f)});
    };
    S::Memoria memoria;
    // Na primeira fase, nada a repetir; nem sem nada guardado.
    CHECK(memoria.DaVez(0, 0) == nullptr);
    CHECK(memoria.DaVez(2, 0) == nullptr);
    memoria.Guardar(0, rajada(1.0f, 3));
    memoria.Guardar(0, rajada(2.0f, 40));
    memoria.Guardar(0, {});
    CHECK(memoria.Guardadas(0) == 2);
    CHECK(memoria.DaVez(0, 0) == nullptr);
    REQUIRE(memoria.DaVez(1, 0) != nullptr);
    CHECK(memoria.DaVez(1, 0)->front().deOnde.x == doctest::Approx(1.0f));
    CHECK(memoria.DaVez(1, 1)->front().deOnde.x == doctest::Approx(2.0f));
    CHECK(memoria.DaVez(1, 1)->size() == static_cast<std::size_t>(S::kTiros));
    // Na terceira fase, as duas anteriores em rodizio.
    memoria.Guardar(1, rajada(9.0f, 2));
    CHECK(memoria.DaVez(2, 0)->front().deOnde.x == doctest::Approx(1.0f));
    CHECK(memoria.DaVez(2, 1)->front().deOnde.x == doctest::Approx(9.0f));
    CHECK(memoria.DaVez(2, 2)->front().deOnde.x == doctest::Approx(2.0f));
    // Cheia, a nova toma o lugar da mais velha.
    for (int k = 0; k < S::kGuardadas; ++k) memoria.Guardar(1, rajada(10.0f + static_cast<float>(k), 1));
    CHECK(memoria.Guardadas(1) == S::kGuardadas);
    CHECK(memoria.DaVez(2, 1)->front().deOnde.x == doctest::Approx(17.0f));
}

TEST_CASE("Agravantes: a recursao divide a chamada ate o caso base, em leque") {
    namespace R = Agravantes::Recursao;
    CHECK(Agravantes::DaMateria("INF332") == Agravantes::Id::Recursao);
    for (int n = 1; n < 3; ++n) {
        CHECK(R::Periodo(n + 1) < R::Periodo(n));
        CHECK(R::Rapidez(n + 1) > R::Rapidez(n));
        CHECK(R::Profundidade(n + 1) >= R::Profundidade(n));
    }
    CHECK(R::Profundidade(3) > R::Profundidade(1));
    for (int nivel = 1; nivel <= 3; ++nivel) {
        CAPTURE(nivel);
        // A chamada encolhe a cada divisao, e o caso base tem o tamanho de sempre.
        for (int d = 0; d < R::Profundidade(nivel); ++d) CHECK(R::Tamanho(nivel, d + 1) < R::Tamanho(nivel, d));
        CHECK(R::Tamanho(nivel, R::Profundidade(nivel)) == doctest::Approx(1.0f));
        CHECK(R::Tamanho(nivel, 9) == doctest::Approx(1.0f));
        // As direcoes dos casos base, em graus: 2, 4 ou 8 delas, todas diferentes e a menos de 90 da vertical.
        std::vector<float> direcoes{0.0f};
        for (int d = 0; d < R::Profundidade(nivel); ++d) {
            std::vector<float> filhas;
            for (const float a : direcoes) {
                filhas.push_back(a - R::Abertura(d));
                filhas.push_back(a + R::Abertura(d));
            }
            direcoes = filhas;
        }
        std::sort(direcoes.begin(), direcoes.end());
        CHECK(direcoes.size() == static_cast<std::size_t>(1 << R::Profundidade(nivel)));
        for (std::size_t k = 1; k < direcoes.size(); ++k) CHECK(direcoes[k] - direcoes[k - 1] > 5.0f);
        CHECK(direcoes.back() < 90.0f);
    }
    // Dentro do campo, e nunca duas chamadas seguidas no mesmo lugar.
    for (int vez = 0; vez < 12; ++vez) {
        CHECK(R::Coluna(vez) > 0.0f);
        CHECK(R::Coluna(vez) < 1.0f);
        CHECK(R::Coluna(vez) != R::Coluna(vez + 1));
    }
}

TEST_CASE("Agravantes: a fita tem os 1 do nivel, e a cabeca a le de ponta a ponta") {
    namespace F = Agravantes::Fita;
    CHECK(Agravantes::DaMateria("INF331") == Agravantes::Id::Fita);
    for (int n = 1; n < 3; ++n) {
        CHECK(F::Periodo(n + 1) < F::Periodo(n));
        CHECK(F::Uns(n + 1) > F::Uns(n));
        CHECK(F::Rapidez(n + 1) > F::Rapidez(n));
    }
    for (int nivel = 1; nivel <= 3; ++nivel) {
        // Uma fita some antes da seguinte.
        CHECK(F::kVida < F::Periodo(nivel));
        for (int vez = 0; vez < 10; ++vez) {
            CAPTURE(nivel);
            CAPTURE(vez);
            const auto escrita = F::Escrita(nivel, vez);
            CHECK(escrita.size() == static_cast<std::size_t>(F::kCasas));
            CHECK(std::count(escrita.begin(), escrita.end(), true) == F::Uns(nivel));
            CHECK(escrita != F::Escrita(nivel, vez + 1));
        }
    }
    // No aviso, nada lido; depois, uma casa por vez, e todas antes de a fita sumir.
    CHECK(F::Lidas(0.0f) == 0);
    CHECK(F::Lidas(F::kAntes - 0.01f) == 0);
    CHECK(F::Lidas(F::kAntes + 0.01f) == 1);
    CHECK(F::Lidas(F::kAntes + F::kPorCasa + 0.01f) == 2);
    CHECK(F::Lidas(F::kVida) == F::kCasas);
    // Uma vez da esquerda para a direita, a outra de volta.
    CHECK(F::Casa(0, 0) == 0);
    CHECK(F::Casa(0, F::kCasas - 1) == F::kCasas - 1);
    CHECK(F::Casa(1, 0) == F::kCasas - 1);
    CHECK(F::Casa(1, F::kCasas - 1) == 0);
}

TEST_CASE("Agravantes: o pop-up se abre em cima do aluno, inteiro no campo, e so o x o fecha") {
    namespace P = Agravantes::PopUp;
    CHECK(Agravantes::DaMateria("INF321") == Agravantes::Id::PopUp);
    for (int n = 1; n < 3; ++n) {
        CHECK(P::Periodo(n + 1) < P::Periodo(n));
        CHECK(P::Janelas(n + 1) >= P::Janelas(n));
        CHECK(P::Rapidez(n + 1) > P::Rapidez(n));
    }
    // A moldura: todas as celulas menos a do meio, com a do x entre elas.
    const auto moldura = P::Moldura();
    CHECK(moldura.size() == static_cast<std::size_t>(P::kLado * P::kLado - 1));
    CHECK(std::count(moldura.begin(), moldura.end(), P::kLado * P::kLado / 2) == 0);
    CHECK(std::count(moldura.begin(), moldura.end(), P::kFechar) == 1);
    // A primeira em cima do aluno, menos no canto, onde ela fica inteira no campo.
    const float meia = P::kEspaco * static_cast<float>(P::kLado) / 2.0f;
    CHECK(P::Onde(0, 1, 500.0f, 0.0f, 1200.0f) == doctest::Approx(500.0f));
    CHECK(P::Onde(0, 1, 3.0f, 0.0f, 1200.0f) == doctest::Approx(meia));
    CHECK(P::Onde(0, 1, 1199.0f, 0.0f, 1200.0f) == doctest::Approx(1200.0f - meia));
    // A segunda, longe da primeira e tambem inteira.
    for (const float aluno : {0.0f, 300.0f, 600.0f, 900.0f, 1200.0f}) {
        CAPTURE(aluno);
        const float a = P::Onde(0, 2, aluno, 0.0f, 1200.0f);
        const float b = P::Onde(1, 2, aluno, 0.0f, 1200.0f);
        CHECK(std::abs(a - b) > 4.0f * meia);
        CHECK(b >= meia);
        CHECK(b <= 1200.0f - meia);
    }
}

TEST_CASE("Agravantes: o barramento desce um byte por vez, no ritmo do clock") {
    namespace B = Agravantes::Barramento;
    CHECK(Agravantes::DaMateria("INF250") == Agravantes::Id::Barramento);
    for (int n = 1; n < 3; ++n) {
        CHECK(B::Periodo(n + 1) < B::Periodo(n));
        CHECK(B::Clock(n + 1) < B::Clock(n));
        CHECK(B::Uns(n + 1) > B::Uns(n));
    }
    for (int nivel = 1; nivel <= 3; ++nivel) {
        for (int vez = 0; vez < 9; ++vez) {
            CAPTURE(nivel);
            CAPTURE(vez);
            auto byte = B::Byte(nivel, vez);
            CHECK(byte.size() == static_cast<std::size_t>(B::Uns(nivel)));
            CHECK(byte != B::Byte(nivel, vez + 1));
            // Linhas do campo, sem repetir.
            CHECK(std::adjacent_find(byte.begin(), byte.end()) == byte.end());
            CHECK(byte.front() >= 0);
            CHECK(byte.back() < B::kLinhas);
        }
        // Anda so no comeco de cada batida.
        CHECK(B::Subindo(nivel, 0.0f));
        CHECK_FALSE(B::Subindo(nivel, B::kSubida + 0.01f));
        CHECK_FALSE(B::Subindo(nivel, B::Clock(nivel) - 0.01f));
        CHECK(B::Subindo(nivel, B::Clock(nivel) + 0.01f));
    }
}

TEST_CASE("Agravantes: o plano de corte desce de um canto por vez, inclinado e com um vao") {
    namespace P = Agravantes::PlanoDeCorte;
    CHECK(Agravantes::DaMateria("INF281") == Agravantes::Id::PlanoDeCorte);
    CHECK(Agravantes::Projetil(Agravantes::Id::PlanoDeCorte) == "Restricao");
    for (int n = 1; n < 3; ++n) {
        CHECK(P::Periodo(n + 1) < P::Periodo(n));
        CHECK(P::Casas(n + 1) > P::Casas(n));
        CHECK(P::Rapidez(n + 1) > P::Rapidez(n));
    }
    for (int nivel = 1; nivel <= 3; ++nivel) {
        const int casas = P::Casas(nivel);
        // A reta toda sai antes da seguinte, e nao fecha o campo.
        CHECK(P::kDegrau * static_cast<float>(casas) < P::Periodo(nivel));
        CHECK(P::X(0, casas - 1, 0.0f, 1200.0f) < 800.0f);
        for (int vez = 0; vez < 12; ++vez) {
            CAPTURE(nivel);
            CAPTURE(vez);
            // As pontas existem, e entre elas falta um pedaco so, de kVao casas.
            CHECK(P::Tem(nivel, vez, 0));
            CHECK(P::Tem(nivel, vez, casas - 1));
            CHECK_FALSE(P::Tem(nivel, vez, -1));
            CHECK_FALSE(P::Tem(nivel, vez, casas));
            int faltam = 0, trocas = 0;
            bool mudou = false;
            for (int c = 0; c < casas; ++c) {
                if (!P::Tem(nivel, vez, c)) ++faltam;
                if (c > 0 && P::Tem(nivel, vez, c) != P::Tem(nivel, vez, c - 1)) ++trocas;
                mudou = mudou || P::Tem(nivel, vez, c) != P::Tem(nivel, vez + 1, c);
            }
            CHECK(faltam == P::kVao);
            CHECK(trocas == 2);
            CHECK(mudou);
        }
    }
    // Um canto por vez, e a casa 0 e a do canto.
    CHECK(P::X(0, 0, 0.0f, 1200.0f) < P::X(0, 1, 0.0f, 1200.0f));
    CHECK(P::X(0, 0, 0.0f, 1200.0f) < 60.0f);
    CHECK(P::X(1, 0, 0.0f, 1200.0f) > 1140.0f);
}

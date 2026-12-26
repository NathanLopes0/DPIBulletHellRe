// Para onde a selecao vai quando alguem aperta uma seta.

#include "doctest.h"

#include "../Source/Entrada/Navegacao.h"

#include <algorithm>
#include <vector>

namespace {

    // Col 0 col 1 col 2 col 3 col 4. INF110 (0) INF213 (1) INF250 (2) INF420 (6) TCC (10).
    Navegacao::Grade GradeDeHoje() {
        return { {0}, {1}, {2,3,4,5}, {6,7,8,9}, {10} };
    }

    constexpr size_t INF110 = 0, INF213 = 1, INF250 = 2, INF220 = 3,
                     INF340 = 4, INF331 = 5, INF420 = 6, INF310 = 9, TCC = 10;
}

// ---- Os dois casos relatados ----

TEST_CASE("Navegacao: do INF 110 a direita cai no INF 213, e nao pula para o INF 250") {

    const auto grade = GradeDeHoje();
    CHECK(Navegacao::Direita(grade, INF110) == INF213);
}

TEST_CASE("Navegacao: descer no INF 250 percorre a coluna dele, sem passar pelo INF 213") {

    const auto grade = GradeDeHoje();

    size_t onde = INF250;
    onde = Navegacao::Baixo(grade, onde);   CHECK(onde == INF220);
    onde = Navegacao::Baixo(grade, onde);   CHECK(onde == INF340);
    onde = Navegacao::Baixo(grade, onde);   CHECK(onde == INF331);
    onde = Navegacao::Baixo(grade, onde);   CHECK(onde == INF250);   // deu a volta na coluna

    // E o INF 213 nao aparece em nenhum momento dessa descida.
    onde = INF250;
    for (int i = 0; i < 12; ++i) {
        onde = Navegacao::Baixo(grade, onde);
        CAPTURE(i);
        CHECK(onde != INF213);
    }
}

// ---- A regra, caso a caso ----

TEST_CASE("Navegacao: cima e baixo nunca saem da coluna") {

    const auto grade = GradeDeHoje();

    for (const auto& coluna : grade) {
        for (const size_t indice : coluna) {
            const size_t cima  = Navegacao::Cima(grade, indice);
            const size_t baixo = Navegacao::Baixo(grade, indice);
            CAPTURE(indice);
            CHECK(std::find(coluna.begin(), coluna.end(), cima)  != coluna.end());
            CHECK(std::find(coluna.begin(), coluna.end(), baixo) != coluna.end());
        }
    }
}

TEST_CASE("Navegacao: coluna de um item so nao se move na vertical") {

    // Senao o botao solitario piscaria para si mesmo a cada toque.
    const auto grade = GradeDeHoje();
    CHECK(Navegacao::Cima(grade, INF110)  == INF110);
    CHECK(Navegacao::Baixo(grade, INF110) == INF110);
    CHECK(Navegacao::Cima(grade, INF213)  == INF213);
    CHECK(Navegacao::Baixo(grade, TCC)    == TCC);
}

TEST_CASE("Navegacao: subir do topo vai para o fim da coluna") {

    const auto grade = GradeDeHoje();
    CHECK(Navegacao::Cima(grade, INF250) == INF331);
    CHECK(Navegacao::Cima(grade, INF220) == INF250);
}

TEST_CASE("Navegacao: a linha e mantida ao andar de lado") {

    // Entre as duas colunas de quatro, a selecao anda na horizontal mesmo.
    const auto grade = GradeDeHoje();
    CHECK(Navegacao::Direita(grade, INF250)  == 6);   // linha 0 -> linha 0
    CHECK(Navegacao::Direita(grade, INF220)  == 7);
    CHECK(Navegacao::Direita(grade, INF340)  == 8);
    CHECK(Navegacao::Direita(grade, INF331)  == 9);
    CHECK(Navegacao::Esquerda(grade, INF310) == INF331);
}

TEST_CASE("Navegacao: indo para uma coluna menor, a linha e limitada") {

    // Da linha 3 para uma coluna de um item so.
    const auto grade = GradeDeHoje();
    CHECK(Navegacao::Direita(grade, INF310) == TCC);
    CHECK(Navegacao::Esquerda(grade, INF331) == INF213);
    CHECK(Navegacao::Esquerda(grade, INF250) == INF213);

    // E o recorte propriamente dito, com uma grade feita para isso.
    const Navegacao::Grade desigual = { {0,1,2,3}, {4,5} };
    CHECK(Navegacao::Direita(desigual, 3) == 5);   // linha 3 -> ultima, que e 1
    CHECK(Navegacao::Direita(desigual, 2) == 5);   // linha 2 -> ultima tambem
    CHECK(Navegacao::Direita(desigual, 1) == 5);   // linha 1 existe dos dois lados
    CHECK(Navegacao::Direita(desigual, 0) == 4);
}

TEST_CASE("Navegacao: saindo de um botao solitario, cai no meio da coluna") {

    // A linha de quem esta sozinho e sempre 0, mas o botao aparece centrado na tela.
    const auto grade = GradeDeHoje();
    CHECK(Navegacao::Direita(grade, INF213) == INF220);   // meio da coluna de 4
    CHECK(Navegacao::Esquerda(grade, TCC)   == 7);        // meio da outra de 4
}

TEST_CASE("Navegacao: as laterais dao a volta nos dois sentidos") {

    const auto grade = GradeDeHoje();
    CHECK(Navegacao::Esquerda(grade, INF110) == TCC);     // primeira -> ultima
    CHECK(Navegacao::Direita(grade, TCC)     == INF110);  // ultima -> primeira
}

TEST_CASE("Navegacao: toda seta leva a um botao que existe") {

    // Varre a grade inteira nas quatro direcoes.
    const auto grade = GradeDeHoje();

    std::vector<size_t> todos;
    for (const auto& c : grade) for (const size_t i : c) todos.push_back(i);

    for (const size_t onde : todos) {
        for (const auto mover : {Navegacao::Cima, Navegacao::Baixo,
                                 Navegacao::Esquerda, Navegacao::Direita}) {
            const size_t destino = mover(grade, onde);
            CAPTURE(onde);
            CHECK(std::find(todos.begin(), todos.end(), destino) != todos.end());
        }
    }
}

// ---- Grades estranhas ----

TEST_CASE("Navegacao: grade vazia nao quebra") {

    const Navegacao::Grade vazia;
    CHECK(Navegacao::Cima(vazia, 0) == 0);
    CHECK(Navegacao::Direita(vazia, 0) == 0);
}

TEST_CASE("Navegacao: indice fora da grade fica onde esta") {

    const auto grade = GradeDeHoje();
    CHECK(Navegacao::Baixo(grade, 999) == 999);
    CHECK(Navegacao::Esquerda(grade, 999) == 999);
}

TEST_CASE("Navegacao: coluna vazia no meio e pulada, nao vira destino") {

    // Pode acontecer se uma coluna de materias.json ficar sem materia.
    const Navegacao::Grade comBuraco = { {0}, {}, {1,2} };
    CHECK(Navegacao::Direita(comBuraco, 0) == 1);
    CHECK(Navegacao::Esquerda(comBuraco, 1) == 0);
}

TEST_CASE("Navegacao: uma coluna so, de lado nao mexe") {

    const Navegacao::Grade unica = { {0,1,2} };
    CHECK(Navegacao::Direita(unica, 1) == 1);
    CHECK(Navegacao::Esquerda(unica, 1) == 1);
    CHECK(Navegacao::Baixo(unica, 1) == 2);
}

TEST_CASE("Navegacao: a grade antiga tambem funciona, se um dia voltar") {

    // A regra nao conhece materia nenhuma, entao vale para qualquer forma que materias.json descreva.
    const Navegacao::Grade antiga = { {0}, {1,2,3,4}, {5,6,7,8}, {9} };
    CHECK(Navegacao::Direita(antiga, 0) == 2);    // solitario -> meio
    CHECK(Navegacao::Baixo(antiga, 4) == 1);      // volta na coluna
    CHECK(Navegacao::Direita(antiga, 8) == 9);
}

TEST_CASE("Navegacao: para baixo das optativas esta a secreta, e dela se volta") {

    // Uma obrigatoria, tres colunas de optativas (a primeira com duas) e a secreta separada embaixo delas.
    const Navegacao::Grade grade = { {0}, {1,2}, {3}, {4}, {5} };
    const std::vector<float> lados = { 100, 300, 300, 500, 700, 480 };
    const Navegacao::Separados separados{ {1,2,3}, {5} };
    CHECK(Navegacao::DescerComSeparados(grade, 1, separados, lados) == 2);   // ainda ha uma na coluna
    CHECK(Navegacao::DescerComSeparados(grade, 2, separados, lados) == 5);
    CHECK(Navegacao::DescerComSeparados(grade, 4, separados, lados) == 5);
    CHECK(Navegacao::SubirComSeparados(grade, 3, separados, lados) == 5);    // a volta
    CHECK(Navegacao::SubirComSeparados(grade, 5, separados, lados) == 3);    // a mais perto
    CHECK(Navegacao::DescerComSeparados(grade, 5, separados, lados) == 3);
    CHECK(Navegacao::DescerComSeparados(grade, 0, separados, lados) == 0);   // a obrigatoria nao esta em cima dela
    // sem secreta a vista, como sempre
    CHECK(Navegacao::DescerComSeparados(grade, 2, {}, lados) == 1);
    CHECK(Navegacao::DescerComSeparados(grade, 3, {}, lados) == 3);
}

TEST_CASE("Navegacao: com as alturas, a seta do lado vai para o mais perto na tela") {

    // A coluna de quatro e a de dois sao centradas: as linhas nao se alinham.
    const Navegacao::Grade grade = { {0,1,2,3}, {4,5}, {6} };
    const std::vector<float> alturas = { 211, 329, 447, 565, 329, 447, 388 };
    CHECK(Navegacao::Direita(grade, 0, alturas) == 4);
    CHECK(Navegacao::Direita(grade, 1, alturas) == 4);
    CHECK(Navegacao::Direita(grade, 2, alturas) == 5);
    CHECK(Navegacao::Direita(grade, 3, alturas) == 5);
    CHECK(Navegacao::Esquerda(grade, 5, alturas) == 2);
    CHECK(Navegacao::Esquerda(grade, 6, alturas) == 4);   // no empate, o de cima
    CHECK(Navegacao::Direita(grade, 6, alturas) == 1);    // e a volta continua valendo
}

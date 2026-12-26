//
// Um eixo do manche (Source/Entrada/EixoDoManche.h).
//

#include "doctest.h"

#include "../Source/Entrada/EixoDoManche.h"

TEST_CASE("EixoDoManche: um lado so, ou nenhum") {
    EixoDoManche e;
    CHECK(e.Ler(false, false) == 0);
    CHECK(e.Ler(true, false) == -1);
    CHECK(e.Ler(false, false) == 0);
    CHECK(e.Ler(false, true) == 1);
}

TEST_CASE("EixoDoManche: com os dois, vale o ultimo - e o que ficou volta a valer") {
    EixoDoManche e;
    CHECK(e.Ler(true, false) == -1);
    CHECK(e.Ler(true, true) == 1);    // a direita chegou depois
    CHECK(e.Ler(true, true) == 1);    // segurar os dois nao alterna
    CHECK(e.Ler(true, false) == -1);  // soltou a direita
    CHECK(e.Ler(true, true) == 1);
    CHECK(e.Ler(false, true) == 1);   // soltou a esquerda
    CHECK(e.Ler(true, true) == -1);   // agora a esquerda e a nova
}

TEST_CASE("EixoDoManche: os dois no mesmo quadro") {
    EixoDoManche e;
    CHECK(e.Ler(true, true) == -1);
    CHECK(e.Ler(true, true) == -1);
}

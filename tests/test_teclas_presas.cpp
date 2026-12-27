//
// As teclas que fecharam as opcoes, escondidas da tela de baixo ate serem soltas.
//

#include "doctest.h"

#include <array>

#include "../Source/Entrada/TeclasPresas.h"

TEST_CASE("TeclasPresas: a tecla presa some ate ser solta, e as outras valem na hora") {
    TeclasPresas p;
    std::array<std::uint8_t, 4> t{0, 1, 0, 0};
    p.Prender(t.data(), 4);
    CHECK(p.Filtrar(t.data(), 4)[1] == 0);

    // Outra, apertada enquanto a presa continua segurada.
    t[2] = 1;
    CHECK(p.Filtrar(t.data(), 4)[1] == 0);
    CHECK(p.Filtrar(t.data(), 4)[2] == 1);

    // Solta e apertada de novo: vale.
    t[1] = 0;
    CHECK(p.Filtrar(t.data(), 4)[1] == 0);
    t[1] = 1;
    CHECK(p.Filtrar(t.data(), 4)[1] == 1);
}

TEST_CASE("TeclasPresas: sem nenhuma presa, o teclado passa como esta") {
    TeclasPresas p;
    const std::array<std::uint8_t, 3> t{1, 0, 1};
    CHECK(p.Filtrar(t.data(), 3) == t.data());
}

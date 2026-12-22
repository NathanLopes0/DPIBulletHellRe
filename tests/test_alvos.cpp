//
// Em quais projeteis do professor os poderes do aluno mexem.
//

#include <initializer_list>

#include "doctest.h"

#include "../Source/Curso/Aprendizados/Alvos.h"

using namespace Aprendizados::Alvos;

TEST_CASE("Aprendizados: o pedaco do cenario e perigo, mas os poderes nao o contam nem o apagam") {
    Marcas tiro;
    CHECK(Solto(tiro));
    CHECK(Perigo(tiro));

    Marcas daDiv;
    daDiv.cenario = true;
    CHECK_FALSE(Solto(daDiv));
    CHECK(Perigo(daDiv));
}

TEST_CASE("Aprendizados: o posto, o enfeite, o abrigo e o falso nao sao tiro solto nem perigo") {
    for (bool Marcas::* marca : {&Marcas::emPosto, &Marcas::enfeite, &Marcas::abrigo, &Marcas::falso}) {
        Marcas m;
        m.*marca = true;
        CHECK_FALSE(Solto(m));
        CHECK_FALSE(Perigo(m));
    }
}

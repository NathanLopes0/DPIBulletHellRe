//
// O contorno de quem o tiro do aluno destroi.
//

#include "doctest.h"

#include "../Source/Regras/Destrutivel.h"

using namespace Destrutivel;

TEST_CASE("Destrutivel: so o derrubavel sem blindagem, abrigo ou enfeite tem contorno") {
    CHECK(Pode(true, false, false, false));
    CHECK_FALSE(Pode(false, false, false, false));   // a bala comum: o tiro passa
    CHECK_FALSE(Pode(true, true, false, false));     // blindado: o tiro so some
    CHECK_FALSE(Pode(true, false, true, false));     // abrigo: come o tiro e fica
    CHECK_FALSE(Pode(true, false, false, true));     // enfeite: o tiro o atravessa
}

TEST_CASE("Destrutivel: o tiro para no derrubavel, no blindado e no abrigo; passa pela bala comum e pelo enfeite") {
    CHECK(Para(true, false, false, false));          // derruba
    CHECK(Para(false, true, false, false));          // some no blindado
    CHECK(Para(false, false, true, false));          // o abrigo come o tiro
    CHECK_FALSE(Para(false, false, false, false));   // a bala comum: o tiro passa
    CHECK_FALSE(Para(true, false, false, true));     // o enfeite: o tiro o atravessa (o cursor)
    // ...a nao ser o enfeite blindado: a pilha de Hanoi nao machuca o aluno, mas tapa o professor.
    CHECK(Para(false, true, false, true));
    CHECK_FALSE(Pode(false, true, false, true));     // e nao se derruba
}

TEST_CASE("Destrutivel: a silhueta e opaca ou nada, com o limiar no meio da borda") {
    CHECK(AlfaDaSilhueta(0) == 0);
    CHECK(AlfaDaSilhueta(kLimiarDaSilhueta - 1) == 0);
    CHECK(AlfaDaSilhueta(kLimiarDaSilhueta) == 255);
    CHECK(AlfaDaSilhueta(255) == 255);
}

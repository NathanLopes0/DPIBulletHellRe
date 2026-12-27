//
// A batida de um botao.
//

#include "doctest.h"

#include "../Source/Entrada/Borda.h"
#include "../Source/Entrada/Repeticao.h"

TEST_CASE("Borda: conta o aperto uma vez, e nao o tempo segurado") {
    Borda b;
    CHECK(b.Bateu(true));
    CHECK_FALSE(b.Bateu(true));    // segurado
    CHECK_FALSE(b.Bateu(false));
    CHECK(b.Bateu(true));          // soltou e apertou de novo
}

TEST_CASE("Borda: o botao que ja vinha apertado nao conta") {
    Borda b(true);
    CHECK_FALSE(b.Bateu(true));
    CHECK_FALSE(b.Bateu(false));
    CHECK(b.Bateu(true));
}

TEST_CASE("Borda: Segurar faz o que esta apertado agora nao contar") {
    Borda b;
    b.Bateu(false);
    b.Segurar();
    CHECK_FALSE(b.Bateu(true));
    CHECK(b.Bateu(false) == false);
    CHECK(b.Bateu(true));
}

TEST_CASE("Repeticao: segurado, o botao espera e depois repete depressa") {
    Repeticao r;
    CHECK(r.Bateu(true, 10.0f));
    CHECK_FALSE(r.Bateu(true, 10.0f + 0.9f * Repeticao::kEspera));
    CHECK(r.Bateu(true, 10.0f + 1.01f * Repeticao::kEspera));
    CHECK_FALSE(r.Bateu(true, 10.0f + 1.01f * Repeticao::kEspera + 0.5f * Repeticao::kEntre));
    CHECK(r.Bateu(true, 10.0f + 1.01f * Repeticao::kEspera + 1.01f * Repeticao::kEntre));
    // Soltou e apertou: bate na hora, e espera de novo.
    CHECK_FALSE(r.Bateu(false, 10.5f));
    CHECK(r.Bateu(true, 10.51f));
    CHECK_FALSE(r.Bateu(true, 10.6f));
}

TEST_CASE("Repeticao: o botao que ja vinha apertado nao conta nem repete, ate soltar") {
    Repeticao r(true);
    CHECK_FALSE(r.Bateu(true, 0.0f));
    CHECK_FALSE(r.Bateu(true, 5.0f));
    CHECK_FALSE(r.Bateu(false, 5.1f));
    CHECK(r.Bateu(true, 5.2f));
}

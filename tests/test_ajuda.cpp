//
// O medidor da dupla: cada ajuda enche um lado, e cheio ele solta o estudo em grupo.
//

#include "doctest.h"

#include "../Source/Regras/Ajuda.h"

using Ajuda::Medidor;
using Ajuda::Tipo;

TEST_CASE("Ajuda: cada lado cresce com as ajudas do dono, e cheio o medidor solta o estudo e volta vazio") {
    Medidor m;
    CHECK_FALSE(m.Somar(0, 3.0f));
    CHECK(m.Lado(0) == doctest::Approx(3.0f));
    CHECK(m.Lado(1) == doctest::Approx(0.0f));
    CHECK_FALSE(m.Somar(1, 3.0f));
    CHECK_FALSE(m.Somar(0, 3.0f));
    CHECK(m.Fracao(0) == doctest::Approx(6.0f / Ajuda::kCapacidade));
    CHECK(m.Fracao(1) == doctest::Approx(3.0f / Ajuda::kCapacidade));
    // A ajuda que completa a capacidade solta o estudo em grupo, e o medidor recomeca do zero.
    CHECK(m.Somar(1, 1.0f));
    CHECK(m.Lado(0) == doctest::Approx(0.0f));
    CHECK(m.Lado(1) == doctest::Approx(0.0f));
}

TEST_CASE("Ajuda: o que passa da capacidade nao fica guardado, e nada enche sem um aluno ou sem pontos") {
    Medidor m;
    CHECK_FALSE(m.Somar(0, 9.5f));
    CHECK(m.Somar(1, 3.0f));
    CHECK(m.Lado(0) + m.Lado(1) == doctest::Approx(0.0f));
    // Um aluno so tambem enche: o medidor e da dupla, mas a ajuda pode ser toda de um.
    CHECK_FALSE(m.Somar(0, Ajuda::kCapacidade - 0.5f));
    CHECK(m.Somar(0, 0.5f));
    // Fora das duas posicoes, ou sem pontos, nada muda.
    CHECK_FALSE(m.Somar(2, 5.0f));
    CHECK_FALSE(m.Somar(0, 0.0f));
    CHECK_FALSE(m.Somar(0, -1.0f));
    CHECK(m.Lado(0) + m.Lado(1) == doctest::Approx(0.0f));
}

TEST_CASE("Ajuda: as ajudas decisivas valem um terco do medidor, e as do dia a dia, um pouco") {
    const float decisiva = Ajuda::Pontos(Tipo::Explicacao);
    // Tres decisivas quase enchem; a quarta enche.
    CHECK(3.0f * decisiva < Ajuda::kCapacidade);
    CHECK(4.0f * decisiva >= Ajuda::kCapacidade);
    for (const Tipo t : {Tipo::Sincronia, Tipo::Cadeado, Tipo::Cerco}) CHECK(Ajuda::Pontos(t) == doctest::Approx(decisiva));
    for (const Tipo t : {Tipo::Cobertura, Tipo::Corte, Tipo::Turma}) {
        CHECK(Ajuda::Pontos(t) > 0.0f);
        CHECK(Ajuda::Pontos(t) < decisiva);
    }
    // A turma acerta varias vezes por segundo (uns 6, com os dois juntos): nem 20 s seguidos dela
    // enchem o medidor, que continua sendo o das ajudas.
    CHECK(Ajuda::kCapacidade / Ajuda::Pontos(Tipo::Turma) > 6.0f * 20.0f);
    // O premio vale a pena: as Duvidas em dobro, por um tempo.
    CHECK(Ajuda::kFatorDoEstudo > 1.0f);
    CHECK(Ajuda::kDuracaoDoEstudo > 0.0f);
}

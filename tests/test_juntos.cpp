//
// O fio da explicacao e a turma: o que a dupla faz junta e de perto.
//

#include "doctest.h"

#include "../Source/Regras/Juntos.h"

using Juntos::Cruza;
using Juntos::DeTurma;
using Juntos::FioLigado;

TEST_CASE("Juntos: o fio so liga com os dois em foco, e ate kAlcanceDoFio") {
    const Vector2 a(100.0f, 400.0f);
    const Vector2 perto(100.0f + Juntos::kAlcanceDoFio - 1.0f, 400.0f);
    const Vector2 longe(100.0f + Juntos::kAlcanceDoFio + 1.0f, 400.0f);
    CHECK(FioLigado(true, true, a, perto));
    CHECK_FALSE(FioLigado(true, false, a, perto));
    CHECK_FALSE(FioLigado(false, true, a, perto));
    CHECK_FALSE(FioLigado(false, false, a, perto));
    CHECK_FALSE(FioLigado(true, true, a, longe));
    // Na diagonal, conta a distancia de centro a centro, e nao cada eixo.
    const float lado = Juntos::kAlcanceDoFio * 0.75f;
    CHECK_FALSE(FioLigado(true, true, a, a + Vector2(lado, lado)));
    // Encostados, nao sobra fio entre os corpos: e a turma.
    CHECK_FALSE(FioLigado(true, true, a, a + Vector2(2.0f * Juntos::kPontaDoFio - 1.0f, 0.0f)));
    CHECK(FioLigado(true, true, a, a + Vector2(2.0f * Juntos::kPontaDoFio + 1.0f, 0.0f)));
}

TEST_CASE("Juntos: o fio vai de borda a borda, e a questao mirada no aluno chega nele antes") {
    const Vector2 um(500.0f, 690.0f), outro(700.0f, 490.0f);
    const Juntos::Trecho t = Juntos::Aparado(um, outro);
    CHECK((t.de - um).Length() == doctest::Approx(Juntos::kPontaDoFio));
    CHECK((t.ate - outro).Length() == doctest::Approx(Juntos::kPontaDoFio));
    // Continua na mesma reta, entre os dois.
    CHECK((t.de - um).x > 0.0f);
    CHECK((t.ate - outro).x < 0.0f);
    // Uma questao de raio 10 descendo bem em cima do aluno de cima nao toca o fio antes dele.
    for (float y = 300.0f; y <= outro.y; y += 2.0f) {
        CHECK_FALSE(Cruza(t.de, t.ate, Vector2(outro.x, y), 10.0f));
    }
    // A que passa entre os dois, sim.
    CHECK(Cruza(t.de, t.ate, (um + outro) * 0.5f + Vector2(5.0f, 5.0f), 10.0f));
    // Encostados, o fio vira um ponto no meio.
    const Juntos::Trecho junto = Juntos::Aparado(um, um + Vector2(20.0f, 0.0f));
    CHECK(junto.de.x == doctest::Approx(510.0f));
    CHECK(junto.ate.x == doctest::Approx(510.0f));
}

TEST_CASE("Juntos: o fio e o segmento entre os dois, e nao a reta") {
    const Vector2 de(0.0f, 0.0f), ate(200.0f, 0.0f);
    // No meio, dentro do raio de um lado e do outro.
    CHECK(Cruza(de, ate, Vector2(100.0f, 9.0f), 10.0f));
    CHECK(Cruza(de, ate, Vector2(100.0f, -9.0f), 10.0f));
    CHECK_FALSE(Cruza(de, ate, Vector2(100.0f, 11.0f), 10.0f));
    // Nas pontas, e um pouco alem delas, ate o raio.
    CHECK(Cruza(de, ate, Vector2(0.0f, 0.0f), 10.0f));
    CHECK(Cruza(de, ate, Vector2(-9.0f, 0.0f), 10.0f));
    CHECK(Cruza(de, ate, Vector2(209.0f, 0.0f), 10.0f));
    // Alem das pontas, na mesma reta, nao: o fio acaba nos alunos.
    CHECK_FALSE(Cruza(de, ate, Vector2(-11.0f, 0.0f), 10.0f));
    CHECK_FALSE(Cruza(de, ate, Vector2(260.0f, 0.0f), 10.0f));
    // Perto da ponta, mas na diagonal: conta a distancia a ponta.
    CHECK_FALSE(Cruza(de, ate, Vector2(208.0f, 8.0f), 10.0f));
    // Um fio inclinado: o ponto mais perto e a projecao.
    CHECK(Cruza(Vector2(0.0f, 0.0f), Vector2(100.0f, 100.0f), Vector2(55.0f, 45.0f), 10.0f));
    CHECK_FALSE(Cruza(Vector2(0.0f, 0.0f), Vector2(100.0f, 100.0f), Vector2(60.0f, 40.0f), 10.0f));
    // Os dois no mesmo lugar: o fio vira um ponto.
    CHECK(Cruza(de, de, Vector2(5.0f, 5.0f), 10.0f));
    CHECK_FALSE(Cruza(de, de, Vector2(10.0f, 10.0f), 10.0f));
}

TEST_CASE("Juntos: a turma e de perto, e vale mais") {
    const Vector2 a(600.0f, 500.0f);
    CHECK(DeTurma(a, a));
    CHECK(DeTurma(a, a + Vector2(0.0f, Juntos::kAlcanceDaTurma - 1.0f)));
    CHECK_FALSE(DeTurma(a, a + Vector2(0.0f, Juntos::kAlcanceDaTurma + 1.0f)));
    // A turma e mais perto que o fio, e o fio e para quem esta afastado.
    CHECK(Juntos::kAlcanceDaTurma < Juntos::kAlcanceDoFio);
    CHECK(Juntos::kFatorDaTurma > 1.0f);
    CHECK(Juntos::kEscalaDaTurma > 1.0f);
}

TEST_CASE("Juntos: o fio de um ataque desfaz todos, nenhum ou um em cada N, pela conta") {
    // 0: nenhum, por mais que o ataque solte.
    for (int i = 0; i < 10; ++i) CHECK_FALSE(Juntos::NoFio(0, i));
    // 1: todos.
    for (int i = 0; i < 10; ++i) CHECK(Juntos::NoFio(1, i));
    // 3: o primeiro, o quarto, o setimo - um em cada tres, a comecar pelo primeiro.
    int desfeitos = 0;
    for (int i = 0; i < 9; ++i) {
        if (Juntos::NoFio(3, i)) ++desfeitos;
    }
    CHECK(desfeitos == 3);
    CHECK(Juntos::NoFio(3, 0));
    CHECK_FALSE(Juntos::NoFio(3, 1));
    CHECK_FALSE(Juntos::NoFio(3, 2));
    CHECK(Juntos::NoFio(3, 3));
    // O que nao e conta de verdade nao desfaz nada.
    CHECK_FALSE(Juntos::NoFio(-2, 0));
    CHECK_FALSE(Juntos::NoFio(2, -2));
}

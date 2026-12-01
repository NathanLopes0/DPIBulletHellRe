//
// O cadeado duplo: cada aluno abre a sua metade, e so o dono acende as marcas dela.
//

#include "doctest.h"

#include "../Source/Regras/Cadeado.h"

using Cadeado::Estado;
using Cadeado::Fim;

namespace {
    constexpr float kQuadro = 0.016f;

    /// Passa o aviso, quadro a quadro, sem deixar o cadeado acabar.
    void PassarOAviso(Estado& e) {
        for (float t = 0.0f; t < Cadeado::kAviso + kQuadro; t += kQuadro) CHECK(e.Avancar(kQuadro) == Fim::Nao);
        CHECK(e.Valendo());
    }
}

TEST_CASE("Cadeado: a metade e a esquerda do professor para o aluno 1, a direita para o 2") {
    CHECK(Cadeado::Metade(100.0f, 600.0f) == 0);
    CHECK(Cadeado::Metade(599.0f, 600.0f) == 0);
    CHECK(Cadeado::Metade(600.0f, 600.0f) == 1);
    CHECK(Cadeado::Metade(900.0f, 600.0f) == 1);
}

TEST_CASE("Cadeado: no aviso nada acende; valendo, so o dono acende a sua metade, ate encher") {
    Estado e;
    CHECK_FALSE(e.Fechado());
    CHECK_FALSE(e.Acertar(0, 0));
    e.Fechar(Cadeado::kMarcas);
    CHECK(e.Fechado());
    CHECK(e.EmAviso());
    CHECK_FALSE(e.Acertar(0, 0));
    PassarOAviso(e);
    // A metade do outro nao conta.
    CHECK_FALSE(e.Acertar(0, 1));
    CHECK_FALSE(e.Acertar(1, 0));
    CHECK(e.Acesas(0) == 0);
    CHECK(e.Acesas(1) == 0);
    // O dono acende ate a metade encher, e a que sobra nao conta.
    for (int k = 0; k < Cadeado::kMarcas; ++k) CHECK(e.Acertar(0, 0));
    CHECK(e.Cheia(0));
    CHECK_FALSE(e.Acertar(0, 0));
    CHECK(e.Acesas(0) == Cadeado::kMarcas);
    // Uma metade so nao abre: falta a do outro.
    CHECK(e.Avancar(kQuadro) == Fim::Nao);
    // Fora da lista, nada.
    CHECK_FALSE(e.Acertar(2, 0));
    CHECK_FALSE(e.Acertar(0, 2));
}

TEST_CASE("Cadeado: as duas metades acesas abrem, mesmo no ultimo quadro; o tempo acabando o desfaz") {
    Estado e;
    e.Fechar(Cadeado::kMarcasNoDificil);
    PassarOAviso(e);
    for (int k = 0; k < Cadeado::kMarcasNoDificil; ++k) {
        CHECK(e.Acertar(0, 0));
        CHECK(e.Acertar(1, 1));
    }
    CHECK(e.Avancar(kQuadro) == Fim::Aberto);
    CHECK_FALSE(e.Fechado());

    // Sem abrir, o tempo acaba: desfeito, uma vez so.
    e.Fechar(Cadeado::kMarcas);
    PassarOAviso(e);
    CHECK(e.Acertar(1, 1));
    Fim fim = Fim::Nao;
    float t = 0.0f;
    while (fim == Fim::Nao && t < Cadeado::kTempo + 1.0f) {
        fim = e.Avancar(kQuadro);
        t += kQuadro;
    }
    CHECK(fim == Fim::Desfeito);
    CHECK(t == doctest::Approx(Cadeado::kTempo).epsilon(0.01));
    CHECK_FALSE(e.Fechado());
    CHECK(e.Avancar(kQuadro) == Fim::Nao);

    // Cheio no ultimo quadro: as marcas contam antes do tempo.
    e.Fechar(1);
    PassarOAviso(e);
    // Sobra no maximo um quadro: o proximo Avancar acaba com o tempo, e as marcas tem de vir antes.
    while (e.Resto() * Cadeado::kTempo > kQuadro) CHECK(e.Avancar(kQuadro) == Fim::Nao);
    CHECK(e.Resto() > 0.0f);
    CHECK(e.Acertar(0, 0));
    CHECK(e.Acertar(1, 1));
    CHECK(e.Avancar(kQuadro) == Fim::Aberto);
}

TEST_CASE("Cadeado: cancelar some sem premio, e o Dificil pede mais marcas") {
    Estado e;
    e.Fechar(Cadeado::kMarcas);
    PassarOAviso(e);
    CHECK(e.Acertar(0, 0));
    e.Cancelar();
    CHECK_FALSE(e.Fechado());
    CHECK(e.Acesas(0) == 0);
    CHECK(e.Avancar(kQuadro) == Fim::Nao);
    CHECK(Cadeado::kMarcasNoDificil > Cadeado::kMarcas);
    // Mesmo pedindo zero, o cadeado tem uma marca: senao abriria sozinho.
    e.Fechar(0);
    CHECK(e.Marcas() == 1);
}

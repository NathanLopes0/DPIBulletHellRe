//
// Os momentos da dupla: o cadeado duplo, sorteado da semente.
//

#include "doctest.h"

#include "../Source/Regras/Momentos.h"

using Momentos::DaFase;
using Momentos::Tipo;

TEST_CASE("Momentos: so nas materias comuns - nem o TCC, nem a secreta, nem o tutorial") {
    CHECK(Momentos::Cabem(false, false, false));
    CHECK_FALSE(Momentos::Cabem(true, false, false));
    CHECK_FALSE(Momentos::Cabem(false, true, false));
    CHECK_FALSE(Momentos::Cabem(false, false, true));
}

TEST_CASE("Momentos: as fases regulares tem ordem; a prova final, nao") {
    CHECK(Momentos::Ordem("StateOne") == 1);
    CHECK(Momentos::Ordem("StateTwo") == 2);
    CHECK(Momentos::Ordem("StateThree") == 3);
    CHECK(Momentos::Ordem("StateFinal") == 0);
    CHECK(Momentos::Ordem("") == 0);
}

TEST_CASE("Momentos: o cadeado sempre na primeira, em metade das lutas na terceira, nunca na segunda") {
    int cadeados = 0, nenhum = 0;
    for (std::uint32_t semente = 1; semente <= 200; ++semente) {
        CHECK(DaFase(semente, 1, 0).tipo == Tipo::Cadeado);
        CHECK(DaFase(semente, 2, 0).tipo == Tipo::Nenhum);
        CHECK(DaFase(semente, 0, 0).tipo == Tipo::Nenhum);
        CHECK(DaFase(semente, 4, 0).tipo == Tipo::Nenhum);
        const Momentos::Plano terceira = DaFase(semente, 3, 0);
        (terceira.tipo == Tipo::Cadeado ? cadeados : nenhum) += 1;
        for (int ordem = 1; ordem <= 3; ++ordem) {
            const Momentos::Plano p = DaFase(semente, ordem, 0);
            CHECK(p.quando >= Momentos::kComeco);
            CHECK(p.quando < Momentos::kComeco + Momentos::kFolga);
        }
    }
    // Na terceira, mais ou menos meio a meio.
    CHECK(cadeados > 60);
    CHECK(nenhum > 60);
}

TEST_CASE("Momentos: a mesma semente da os mesmos momentos; outra volta da luta, outros") {
    const Momentos::Plano a = DaFase(42, 3, 0), b = DaFase(42, 3, 0);
    CHECK(a.tipo == b.tipo);
    CHECK(a.quando == b.quando);
    // A luta volta a primeira fase depois da final: a segunda volta tem outro instante.
    int diferentes = 0;
    for (std::uint32_t semente = 1; semente <= 50; ++semente) {
        if (DaFase(semente, 1, 0).quando != DaFase(semente, 1, 1).quando) ++diferentes;
    }
    CHECK(diferentes > 45);
    // O que vale cada Duvida com o professor sem resposta, e por quanto tempo.
    CHECK(Momentos::kFatorSemResposta > 1.0f);
    CHECK(Momentos::kSemResposta > 0.0f);
}

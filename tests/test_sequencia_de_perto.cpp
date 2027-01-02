//
// O acerto de perto e o dano: o som da sequencia, a luz da barra e o tremor da tela.
//

#include <algorithm>
#include <cmath>

#include "doctest.h"

#include "../Source/Interface/BarraDaNota.h"
#include "../Source/Interface/SequenciaDePerto.h"
#include "../Source/Interface/TremorDoDano.h"

TEST_CASE("SequenciaDePerto: um toque a cada tantos acertos, mais agudo ate o ultimo tom") {
    SequenciaDePerto::Estado e;
    for (const int tom : {1, 2, 3, 4, 4}) {
        CHECK(SequenciaDePerto::Acertar(e) == tom);
        for (int k = 1; k < SequenciaDePerto::kAcertosPorToque; ++k) CHECK(SequenciaDePerto::Acertar(e) == 0);
    }
}

TEST_CASE("SequenciaDePerto: sem acertos por um tempo, recomeca do tom mais grave") {
    SequenciaDePerto::Estado e;
    for (int k = 0; k < SequenciaDePerto::kAcertosPorToque; ++k) SequenciaDePerto::Acertar(e);
    SequenciaDePerto::Avancar(e, SequenciaDePerto::kEspera - 0.1f);
    CHECK(SequenciaDePerto::Acertar(e) == 2);     // ainda a mesma
    SequenciaDePerto::Avancar(e, SequenciaDePerto::kEspera);
    CHECK(SequenciaDePerto::Acertar(e) == 1);
}

TEST_CASE("BarraDaNota: o acerto de perto acende a ponta, e ela se apaga sozinha") {
    BarraDaNota::Estado e = BarraDaNota::Comecar(50.0f);
    BarraDaNota::Avancar(e, 51.0f, 0.016f);
    CHECK(e.dourado == 0.0f);               // o ganho de longe nao acende
    BarraDaNota::Dourar(e);
    CHECK(e.dourado == doctest::Approx(1.0f));
    BarraDaNota::Avancar(e, 51.0f, 0.1f);
    CHECK(e.dourado > 0.8f);                // entre um acerto e outro, quase nao cai
    BarraDaNota::Avancar(e, 51.0f, 1.0f);
    CHECK(e.dourado == 0.0f);
}

TEST_CASE("TremorDoDano: pouco, curto, e a tela volta ao lugar") {
    const auto tamanho = [](const float t) { return TremorDoDano::Deslocamento(t).Length(); };
    CHECK(tamanho(-1.0f) == 0.0f);
    CHECK(tamanho(TremorDoDano::kDuracao) == 0.0f);
    CHECK(tamanho(0.0f) > 2.0f);            // o primeiro quadro ja treme
    float cedo = 0.0f, tarde = 0.0f;
    for (float t = 0.0f; t < TremorDoDano::kDuracao; t += 0.001f) {
        CHECK(std::fabs(TremorDoDano::Deslocamento(t).x) <= TremorDoDano::kForca);
        CHECK(std::fabs(TremorDoDano::Deslocamento(t).y) <= TremorDoDano::kForca);
        float& maior = t < TremorDoDano::kDuracao / 2.0f ? cedo : tarde;
        maior = std::max(maior, tamanho(t));
    }
    CHECK(tarde < cedo / 2.0f);
}

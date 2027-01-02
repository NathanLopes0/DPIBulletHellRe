//
// O acerto de perto e o dano: o numero que cresce, a luz da barra e o tremor da tela.
//

#include <algorithm>
#include <cmath>

#include "doctest.h"

#include "../Source/Interface/BarraDaNota.h"
#include "../Source/Interface/SomaDePerto.h"
#include "../Source/Interface/TremorDoDano.h"

TEST_CASE("SomaDePerto: os acertos seguidos viram um numero so") {
    SomaDePerto::Estado e;
    CHECK_FALSE(SomaDePerto::Visivel(e));
    CHECK(SomaDePerto::Escala(e) == 0.0f);
    SomaDePerto::Somar(e, 0.7f);
    CHECK(SomaDePerto::Visivel(e));
    CHECK(SomaDePerto::Escala(e) == doctest::Approx(1.0f));
    SomaDePerto::Avancar(e, 0.3f);
    CHECK(SomaDePerto::Escala(e) == doctest::Approx(SomaDePerto::kParado));
    SomaDePerto::Somar(e, 0.5f);
    CHECK(e.total == doctest::Approx(1.2f));
}

TEST_CASE("SomaDePerto: some quando os acertos param, e recomeca do zero") {
    SomaDePerto::Estado e;
    SomaDePerto::Somar(e, 5.0f);
    SomaDePerto::Avancar(e, SomaDePerto::kEspera - 0.01f);
    CHECK(SomaDePerto::Escala(e) == doctest::Approx(SomaDePerto::kParado));
    SomaDePerto::Avancar(e, 0.1f);
    CHECK(SomaDePerto::Visivel(e));
    CHECK(SomaDePerto::Escala(e) < SomaDePerto::kParado);
    SomaDePerto::Avancar(e, SomaDePerto::kSome);
    CHECK_FALSE(SomaDePerto::Visivel(e));
    SomaDePerto::Somar(e, 0.5f);
    CHECK(e.total == doctest::Approx(0.5f));
}

TEST_CASE("SomaDePerto: a nota que nao sobe nao mostra numero nem toca") {
    SomaDePerto::Estado e;
    CHECK(SomaDePerto::Somar(e, 0.0f) == 0);
    CHECK_FALSE(SomaDePerto::Visivel(e));
}

TEST_CASE("SomaDePerto: o som toca no primeiro acerto e a cada tantos pontos, mais agudo ate o ultimo tom") {
    SomaDePerto::Estado e;
    CHECK(SomaDePerto::Somar(e, 1.0f) == 1);
    CHECK(SomaDePerto::Somar(e, 0.3f) == 0);
    CHECK(SomaDePerto::Somar(e, 0.3f) == 2);
    // Duas marcas de uma vez: um som so.
    CHECK(SomaDePerto::Somar(e, 2.0f * SomaDePerto::kEntreToques) == SomaDePerto::kTons);
    CHECK(SomaDePerto::Somar(e, 0.1f) == 0);
    CHECK(SomaDePerto::Somar(e, 10.0f * SomaDePerto::kEntreToques) == SomaDePerto::kTons);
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

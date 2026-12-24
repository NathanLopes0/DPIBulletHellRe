//
// As contas pequenas que varios arquivos dividem: as etapas de uma fase (Source/Attacks/Etapas.h), a nota
// escrita (Nota::ComDuasCasas) e a leitura dos campos do JSON (LeituraDeJson).
//

#include "doctest.h"

#include <array>

#include "../Source/Attacks/Etapas.h"
#include "../Source/Motor/JsonDeDados.h"
#include "../Source/Regras/Nota.h"

TEST_CASE("Etapas: a do tempo, que troca no fim exato de cada uma e fica na ultima") {
    constexpr std::array<float, 3> duracoes{2.0f, 1.0f, 4.0f};
    CHECK(Etapas::NoTempo(duracoes, 0.0f) == 0);
    CHECK(Etapas::NoTempo(duracoes, 1.99f) == 0);
    CHECK(Etapas::NoTempo(duracoes, 2.0f) == 1);
    CHECK(Etapas::NoTempo(duracoes, 3.0f) == 2);
    CHECK(Etapas::NoTempo(duracoes, 100.0f) == 2);
}

TEST_CASE("Etapas: cada uma comeca onde a de antes acaba") {
    constexpr std::array<float, 3> duracoes{2.0f, 1.0f, 4.0f};
    CHECK(Etapas::ComecoDa(duracoes, 0) == 0.0f);
    CHECK(Etapas::ComecoDa(duracoes, 1) == 2.0f);
    CHECK(Etapas::ComecoDa(duracoes, 2) == 3.0f);
}

TEST_CASE("Nota: escrita com duas casas") {
    CHECK(Nota::ComDuasCasas(100.0f) == "100.00");
    CHECK(Nota::ComDuasCasas(59.97f) == "59.97");
    CHECK(Nota::ComDuasCasas(0.0f) == "0.00");
}

TEST_CASE("LeituraDeJson: o campo que falta, ou de outro tipo, da o padrao") {
    const nlohmann::json j = LerJsonDeDados(R"({"nome": "Hugo", "raio": 2.5, "vezes": 3, "gira": true})");
    CHECK(LeituraDeJson::Texto(j, "nome") == "Hugo");
    CHECK(LeituraDeJson::Texto(j, "raio", "x") == "x");
    CHECK(LeituraDeJson::Numero(j, "raio", 1.0f) == 2.5f);
    CHECK(LeituraDeJson::Numero(j, "vezes", 1.0f) == 3.0f);
    CHECK(LeituraDeJson::Numero(j, "nada", 1.0f) == 1.0f);
    CHECK(LeituraDeJson::Inteiro(j, "vezes", 7) == 3);
    CHECK(LeituraDeJson::Inteiro(j, "raio", 7) == 7);
    CHECK(LeituraDeJson::Booleano(j, "gira", false));
    CHECK_FALSE(LeituraDeJson::Booleano(j, "vezes", false));
}

#include "doctest.h"

#include <set>
#include <string>

#include "../Source/Attacks/JogosDigitais.h"
#include "../Source/Regras/PoseDoFerreira.h"

using PoseDoFerreira::Prova;
using Plataforma::Lado;

TEST_CASE("PoseDoFerreira: cada etapa da barra tem o comando dela") {
    CHECK(PoseDoFerreira::Comando(Prova::Barra, HudHostil::kEtapaDaAbertura) == "Abertura");
    CHECK(PoseDoFerreira::Comando(Prova::Barra, HudHostil::kEtapaDaBarraDeitada) == "BarraSobe");
    CHECK(PoseDoFerreira::Comando(Prova::Barra, HudHostil::kEtapaDaBarraDePe) == "BarraJoga");
    CHECK(PoseDoFerreira::Comando(Prova::Barra, -1).empty());
    CHECK(PoseDoFerreira::Comando(Prova::Barra, static_cast<int>(HudHostil::kDuracoes.size())).empty());
}

TEST_CASE("PoseDoFerreira: na fisica, a animacao e a do lado da gravidade") {
    CHECK(PoseDoFerreira::Comando(Prova::Fisica, 0, Lado::Baixo) == "GravidadeBaixo");
    CHECK(PoseDoFerreira::Comando(Prova::Fisica, 1, Lado::Esquerda) == "GravidadeEsquerda");
    CHECK(PoseDoFerreira::Comando(Prova::Fisica, 2, Lado::Cima) == "GravidadeCima");
    CHECK(PoseDoFerreira::Comando(Prova::Fisica, 3, Lado::Direita) == "GravidadeDireita");
    CHECK(PoseDoFerreira::Comando(Prova::Fisica, static_cast<int>(Gravidade::kDuracoes.size()), Lado::Baixo).empty());
}

TEST_CASE("PoseDoFerreira: as provas sem etapas tem um comando so; os poderes, nenhum") {
    CHECK(PoseDoFerreira::Comando(Prova::Camera) == "Camera");
    CHECK(PoseDoFerreira::Comando(Prova::FogoAmigo) == "FogoAmigo");
    CHECK(PoseDoFerreira::Comando(Prova::Fps) == "Fps");
    CHECK(PoseDoFerreira::Comando(Prova::Save) == "SaveLoad");
    CHECK(PoseDoFerreira::Comando(Prova::Creditos) == "Creditos");
    CHECK(PoseDoFerreira::Comando(Prova::Poderes).empty());
    // Uma etapa que nao existe, numa prova sem etapas: as poses de sempre.
    CHECK(PoseDoFerreira::Comando(Prova::Camera, 1).empty());
    CHECK(PoseDoFerreira::Comando(Prova::Creditos, -1).empty());
}

TEST_CASE("PoseDoFerreira: os comandos sao todos diferentes, e o ritmo e o de cada um") {
    std::set<std::string> nomes;
    int comandos = 0;
    for (int e = 0; e < 3; ++e) {
        nomes.insert(PoseDoFerreira::Comando(Prova::Barra, e));
        ++comandos;
    }
    for (const Prova p : {Prova::Camera, Prova::FogoAmigo, Prova::Fps, Prova::Save, Prova::Creditos}) {
        nomes.insert(PoseDoFerreira::Comando(p));
        ++comandos;
    }
    for (const Lado l : {Lado::Baixo, Lado::Esquerda, Lado::Cima, Lado::Direita}) {
        nomes.insert(PoseDoFerreira::Comando(Prova::Fisica, 0, l));
        ++comandos;
    }
    CHECK(comandos == 12);
    CHECK(nomes.size() == 12u);
    CHECK(nomes.count("") == 0u);
    CHECK(PoseDoFerreira::Ritmo("Fps") > PoseDoFerreira::Ritmo("Camera"));
    CHECK(PoseDoFerreira::Ritmo("Camera") == doctest::Approx(PoseDoFerreira::kRitmo));
}

#include "doctest.h"

#include <set>
#include <string>

#include "../Source/Attacks/JogosDigitais.h"
#include "../Source/Regras/PoseDoFerreira.h"

using PoseDoFerreira::Prova;
using Plataforma::Lado;

TEST_CASE("PoseDoFerreira: cada etapa da interface tem o comando dela") {
    CHECK(PoseDoFerreira::Comando(Prova::Interface, HudHostil::kEtapaDaAbertura) == "Abertura");
    CHECK(PoseDoFerreira::Comando(Prova::Interface, HudHostil::kEtapaDaBarraDeitada) == "BarraSobe");
    CHECK(PoseDoFerreira::Comando(Prova::Interface, HudHostil::kEtapaDaBarraDePe) == "BarraJoga");
    CHECK(PoseDoFerreira::Comando(Prova::Interface, HudHostil::kEtapaDaMusica) == "Musica");
    CHECK(PoseDoFerreira::Comando(Prova::Interface, HudHostil::kEtapaDaCamera) == "Camera");
    CHECK(PoseDoFerreira::Comando(Prova::Interface, HudHostil::kEtapaDoInimigo) == "Inimigo");
    CHECK(PoseDoFerreira::Comando(Prova::Interface, static_cast<int>(HudHostil::kDuracoes.size())).empty());
}

TEST_CASE("PoseDoFerreira: na fisica, a animacao e a do lado da gravidade") {
    CHECK(PoseDoFerreira::Comando(Prova::Fisica, 0, Lado::Baixo) == "GravidadeBaixo");
    CHECK(PoseDoFerreira::Comando(Prova::Fisica, 1, Lado::Esquerda) == "GravidadeEsquerda");
    CHECK(PoseDoFerreira::Comando(Prova::Fisica, 2, Lado::Cima) == "GravidadeCima");
    CHECK(PoseDoFerreira::Comando(Prova::Fisica, 3, Lado::Direita) == "GravidadeDireita");
    CHECK(PoseDoFerreira::Comando(Prova::Fisica, static_cast<int>(Gravidade::kDuracoes.size()), Lado::Baixo).empty());
}

TEST_CASE("PoseDoFerreira: as regras e o lancamento") {
    CHECK(PoseDoFerreira::Comando(Prova::Regras, RegrasTrocadas::kEtapaDaInversao) == "Inversao");
    CHECK(PoseDoFerreira::Comando(Prova::Regras, RegrasTrocadas::kEtapaDoFogoAmigo) == "FogoAmigo");
    CHECK(PoseDoFerreira::Comando(Prova::Regras, RegrasTrocadas::kEtapaDoFps) == "Fps");
    CHECK(PoseDoFerreira::Comando(Prova::Regras, RegrasTrocadas::kEtapaDoSave) == "SaveLoad");
    CHECK(PoseDoFerreira::Comando(Prova::Lancamento, 0) == "Hitbox");
    CHECK(PoseDoFerreira::Comando(Prova::Lancamento, 1) == "Crash");
    CHECK(PoseDoFerreira::Comando(Prova::Lancamento, 2) == "Frota");
    CHECK(PoseDoFerreira::Comando(Prova::Lancamento, 3) == "Creditos");
    CHECK(PoseDoFerreira::Comando(Prova::Lancamento, -1).empty());
    CHECK(PoseDoFerreira::Comando(Prova::Lancamento, static_cast<int>(Lancamento::kDuracoes.size())).empty());
}

TEST_CASE("PoseDoFerreira: os comandos sao todos diferentes, e o ritmo e o de cada um") {
    std::set<std::string> nomes;
    int etapas = 0;
    for (const Prova p : {Prova::Interface, Prova::Regras, Prova::Lancamento}) {
        for (int e = 0; e < 6; ++e) {
            const std::string n = PoseDoFerreira::Comando(p, e);
            if (n.empty()) continue;
            nomes.insert(n);
            ++etapas;
        }
    }
    for (const Lado l : {Lado::Baixo, Lado::Esquerda, Lado::Cima, Lado::Direita}) {
        nomes.insert(PoseDoFerreira::Comando(Prova::Fisica, 0, l));
        ++etapas;
    }
    CHECK(etapas == 18);
    CHECK(nomes.size() == 18u);
    CHECK(PoseDoFerreira::Ritmo("Crash") < PoseDoFerreira::Ritmo("Musica"));
    CHECK(PoseDoFerreira::Ritmo("Fps") > PoseDoFerreira::Ritmo("Musica"));
    CHECK(PoseDoFerreira::Ritmo("Musica") == doctest::Approx(PoseDoFerreira::kRitmo));
}

// A pausa da batalha, no computador.

#include "doctest.h"

#include <set>
#include <string>

#include "../Source/Interface/Pausa.h"

using namespace Pausa;

TEST_CASE("Pausa: no computador e no gabinete, so com a luta valendo") {
    CHECK(PodePausar(false, true));
    CHECK(PodePausar(true, true));           // o gabinete tem o botao PAUSA
    CHECK_FALSE(PodePausar(false, false));   // carregando, ou na tela de fim
    CHECK_FALSE(PodePausar(true, false));
}

TEST_CASE("Pausa: o menu abre no Continuar, e da a volta nas pontas") {
    Menu m;
    CHECK_FALSE(m.aberto);
    Abrir(m);
    CHECK(m.aberto);
    CHECK(Escolhida(m) == Opcao::Continuar);

    Mover(m, 1);
    CHECK(Escolhida(m) == Opcao::Opcoes);
    Mover(m, 1);
    CHECK(Escolhida(m) == Opcao::Recomecar);
    Mover(m, 1);
    CHECK(Escolhida(m) == Opcao::Sair);
    Mover(m, 1);
    CHECK(Escolhida(m) == Opcao::Continuar);
    Mover(m, -1);
    CHECK(Escolhida(m) == Opcao::Sair);

    // Fechar e abrir de novo volta ao Continuar.
    Fechar(m);
    CHECK_FALSE(m.aberto);
    Abrir(m);
    CHECK(Escolhida(m) == Opcao::Continuar);

    // Com as linhas do chefe depois das de sempre (a INF 216), a volta passa por elas.
    Mover(m, -1, kQuantas + 1);
    CHECK(m.selecionada == kQuantas);
    CHECK(Escolhida(m) == Opcao::Continuar);   // a linha dele nao e uma das de sempre
    Mover(m, 1, kQuantas + 1);
    CHECK(m.selecionada == 0);
}

TEST_CASE("Pausa: cada opcao tem um texto, e nenhum se repete") {
    std::set<std::string> vistos;
    for (const Opcao o : kOpcoes) {
        const std::string t = Texto(o);
        CHECK_FALSE(t.empty());
        vistos.insert(t);
    }
    CHECK(static_cast<int>(vistos.size()) == kQuantas);
    CHECK(std::string(Texto(Opcao::Opcoes)) == "Opções");
    CHECK(std::string(Texto(Opcao::Recomecar)) == "Recomeçar a fase");
}

TEST_CASE("Pausa: a volta conta 3, 2, 1 e entao a luta segue") {
    CHECK(Contagem(kRetomada) == 3);
    CHECK(Contagem(2.5f) == 3);
    CHECK(Contagem(2.0f) == 2);
    CHECK(Contagem(1.01f) == 2);
    CHECK(Contagem(0.4f) == 1);
    CHECK(Contagem(0.0f) == 0);
    CHECK(Contagem(-0.1f) == 0);
    CHECK(Contagem(9.0f) == 3);   // nunca mostra mais que o comeco
}

TEST_CASE("Pausa: perder o foco pausa nas mesmas condicoes do ESC, e so uma vez") {
    CHECK(PausaAoPerderOFoco(false, true, false));
    CHECK_FALSE(PausaAoPerderOFoco(true, true, false));    // no gabinete, nunca
    CHECK_FALSE(PausaAoPerderOFoco(false, false, false));  // carregando ou no fim
    CHECK_FALSE(PausaAoPerderOFoco(false, true, true));    // ja estava pausada
}

//
// A tela de resultado da batalha: o resumo e o que fazer em seguida.
//

#include "doctest.h"

#include "../Source/Interface/Resultado.h"

using namespace Resultado;

TEST_CASE("Resultado: o menu abre no Voltar, com o Tentar de novo na outra ponta, e da a volta") {
    // Quem aperta o botao logo que a fase acaba volta para as materias, e nao entra na mesma fase.
    CHECK(kOpcoes[0] == Opcao::Voltar);
    CHECK(kOpcoes[kQuantas - 1] == Opcao::TentarDeNovo);
    CHECK(Mover(0, 1) == 1);
    CHECK(Mover(1, 1) == 0);
    CHECK(Mover(0, -1) == kQuantas - 1);
    CHECK(std::string(Texto(Opcao::TentarDeNovo)) != Texto(Opcao::Voltar));
}

TEST_CASE("Resultado: recorde novo so para quem tem ficha, e por mais que o arredondamento") {
    Resumo r;
    r.temFicha = true;
    r.recordeAntes = 61.5f;
    r.nota = 72.0f;
    CHECK(NovoRecorde(r));
    r.nota = 61.5f;
    CHECK_FALSE(NovoRecorde(r));     // empatar nao e bater
    r.nota = 61.504f;
    CHECK_FALSE(NovoRecorde(r));     // na tela as duas sao 61.50
    r.temFicha = false;
    r.nota = 99.0f;
    CHECK_FALSE(NovoRecorde(r));     // o visitante nao tem recorde
}

TEST_CASE("Resultado: as linhas dizem a nota, o recorde, as fases limpas e os acertos") {
    Resumo r;
    r.nota = 63.256f;
    r.aprovado = true;
    r.temFicha = true;
    r.recordeAntes = 80.0f;
    r.fasesLimpas = 2;
    r.acertosSofridos = 7;
    const auto l = Linhas(r);
    REQUIRE(l.size() == 4u);   // com ficha, as quatro de sempre
    CHECK(l[0] == "Nota final: 63.26");
    CHECK(l[1] == "Recorde: 80.00");
    CHECK(l[2] == "Fases limpas: 2");
    CHECK(l[3] == "Acertos sofridos: 7");

    CHECK(LinhaEmDestaque(r) == -1);

    r.recordeAntes = 40.0f;
    CHECK(Linhas(r)[1] == "NOVO RECORDE!");
    CHECK(LinhaEmDestaque(r) == 1);   // a dourada e a do recorde

    r.temFicha = false;   // o visitante: sem linha de recorde
    CHECK(Linhas(r).size() == 3u);
    CHECK(LinhaEmDestaque(r) == -1);
    CHECK(std::string(Titulo(true)) == "APROVADE!");
    CHECK(std::string(Titulo(false)) == "REPROVADE");
}

TEST_CASE("Resultado: quem reprovou ve a devolutiva - a fase e, numa linha so dela, o que mais acertou") {
    Resumo r;
    r.nota = 31.0f;
    r.aprovado = false;
    r.temFicha = true;
    r.recordeAntes = 50.0f;
    Devolutiva::Fase f;
    f.ordem = 2;
    f.anuncio = "h(k) = k mod m";
    f.perdido = 18.0f;
    f.acertos = 3;
    r.piorFase = f;
    r.causas = {{"Chave", 12.0f, 2}, {"Bloco", 6.0f, 1}};
    const auto l = Linhas(r);
    REQUIRE(l.size() == 6u);
    CHECK(l[4] == "Onde a nota mais caiu: fase 2, h(k) = k mod m (-18.00)");
    CHECK(l[5].empty());               // a linha dos desenhos
    CHECK(LinhaDasCausas(r) == 5);
    CHECK(LinhaDaParte(r, 0) == -1);   // sozinho, nao ha justica

    // Quem passou nao ve a devolutiva, mesmo que a nota tenha caido em alguma fase.
    r.aprovado = true;
    r.nota = 70.0f;
    CHECK(Linhas(r).size() == 4u);
    CHECK(LinhaDasCausas(r) == -1);

    // Sem ficha, a linha do recorde nao existe, e as outras sobem.
    r.aprovado = false;
    r.temFicha = false;
    CHECK(Linhas(r)[3] == "Onde a nota mais caiu: fase 2, h(k) = k mod m (-18.00)");
    CHECK(LinhaDasCausas(r) == 4);
}

TEST_CASE("Resultado: na dupla, uma linha por aluno com a parte dele - depois da devolutiva") {
    Resumo r;
    r.nota = 75.0f;
    r.aprovado = true;
    r.temFicha = true;
    r.recordeAntes = 80.0f;
    r.partes = {{"89384", 120, 8, 3}, {"Visitante", 95, 2, 5}};
    auto l = Linhas(r);
    REQUIRE(l.size() == 6u);
    CHECK(l[4] == "89384: 120 acertos, 8 coberturas, 3 sofridos");
    CHECK(l[5] == "Visitante: 95 acertos, 2 coberturas, 5 sofridos");
    CHECK(LinhaDaParte(r, 0) == 4);
    CHECK(LinhaDaParte(r, 1) == 5);
    CHECK(LinhaDaParte(r, 2) == -1);

    // A dupla que reprova ve tudo: e o maior resumo que ha.
    r.aprovado = false;
    r.nota = 30.0f;
    Devolutiva::Fase f;
    f.ordem = 1;
    f.perdido = 6.0f;
    f.acertos = 1;
    r.piorFase = f;
    r.causas = {{"Bloco", 6.0f, 1}};
    l = Linhas(r);
    CHECK(l.size() == 8u);
    CHECK(LinhaDasCausas(r) == 5);
    CHECK(LinhaDaParte(r, 0) == 6);
    CHECK(LinhaDaParte(r, 1) == 7);

    // Com os titulos, e o maior resumo de quem reprovou.
    r.titulos = {"quem mais cobriu", "quem mais desviou"};
    l = Linhas(r);
    CHECK(l.size() == 10u);
    CHECK(l.size() <= static_cast<size_t>(kLinhasNoMaximo));
}

TEST_CASE("Resultado: com os titulos, a parte de cada aluno e o titulo e, embaixo, os numeros") {
    Resumo r;
    r.nota = 75.0f;
    r.aprovado = true;
    r.temFicha = true;
    r.recordeAntes = 80.0f;
    r.partes = {{"89384", 120, 8, 3}, {"Estudante 2", 95, 2, 5}};
    r.titulos = {"quem mais cobriu", "fez 95 perguntas"};
    const auto l = Linhas(r);
    REQUIRE(l.size() == 8u);
    CHECK(LinhasPorParte(r) == 2);
    CHECK(l[4] == "89384, quem mais cobriu");
    CHECK(l[5] == "120 acertos, 8 coberturas, 3 sofridos");
    CHECK(l[6] == "Estudante 2, fez 95 perguntas");
    CHECK(l[7] == "95 acertos, 2 coberturas, 5 sofridos");
    CHECK(LinhaDaParte(r, 0) == 4);
    CHECK(LinhaDaParte(r, 1) == 6);

    // Sem eles (sem-titulos), uma linha por aluno, como antes.
    r.titulos.clear();
    CHECK(LinhasPorParte(r) == 1);
    CHECK(Linhas(r).size() == 6u);
    CHECK(LinhaDaParte(r, 1) == 5);
}

TEST_CASE("Resultado: quem se formou ve FORMADE! e que ganhou o chapeu de formatura") {
    Resumo r;
    r.nota = 72.0f;
    r.aprovado = true;
    r.temFicha = true;
    r.recordeAntes = 50.0f;
    CHECK_FALSE(Formou(r));
    CHECK(std::string(Titulo(r)) == "APROVADE!");
    CHECK(LinhaDaFormatura(r) == -1);

    r.formados = {"89384"};
    r.formaturaGravada = true;
    CHECK(Formou(r));
    CHECK(std::string(Titulo(r)) == "FORMADE!");
    auto l = Linhas(r);
    REQUIRE(l.size() == 5u);
    CHECK(l[4] == "Você ganhou o chapéu de formatura, para sempre.");
    CHECK(LinhaDaFormatura(r) == 4);
    CHECK(LinhaEmDestaque(r) == 1);   // o recorde novo continua dourado

    // O visitante se forma so enquanto a sessao dura: nada de "para sempre".
    r.temFicha = false;
    r.formaturaGravada = false;
    l = Linhas(r);
    REQUIRE(l.size() == 4u);
    CHECK(l[3] == "Você ganhou o chapéu de formatura.");
    CHECK(LinhaDaFormatura(r) == 3);

    // Quem reprovou nao se forma, diga a lista o que disser.
    r.aprovado = false;
    CHECK_FALSE(Formou(r));
    CHECK(std::string(Titulo(r)) == "REPROVADE");
    CHECK(LinhaDaFormatura(r) == -1);
}

TEST_CASE("Resultado: na dupla, a formatura diz quem se formou, antes da parte de cada um") {
    Resumo r;
    r.nota = 75.0f;
    r.aprovado = true;
    r.temFicha = true;
    r.recordeAntes = 80.0f;
    r.partes = {{"89384", 120, 8, 3}, {"Estudante 2", 95, 2, 5}};
    r.formados = {"89384", "Estudante 2"};
    auto l = Linhas(r);
    REQUIRE(l.size() == 7u);
    CHECK(l[4] == "A dupla ganhou o chapéu de formatura.");
    CHECK(l[5] == "89384: 120 acertos, 8 coberturas, 3 sofridos");
    CHECK(LinhaDaFormatura(r) == 4);
    CHECK(LinhaDaParte(r, 0) == 5);
    CHECK(LinhaDaParte(r, 1) == 6);
    CHECK(l.size() <= static_cast<size_t>(kLinhasNoMaximo));

    // So um se formou agora: o outro ja tinha o capelo.
    r.formados = {"89384"};
    r.formaturaGravada = true;
    CHECK(Linhas(r)[4] == "89384 ganhou o chapéu de formatura, para sempre.");
    r.formados = {"Estudante 2"};
    r.formaturaGravada = false;
    CHECK(Linhas(r)[4] == "Estudante 2 ganhou o chapéu de formatura.");
}

TEST_CASE("Resultado: so o gabinete volta sozinho, e so depois da espera") {
    CHECK_FALSE(VoltaSozinha(true, 0.0f));
    CHECK_FALSE(VoltaSozinha(true, kEsperaNoGabinete - 0.1f));
    CHECK(VoltaSozinha(true, kEsperaNoGabinete));
    CHECK_FALSE(VoltaSozinha(false, 10.0f * kEsperaNoGabinete));   // no computador, nunca
    // A espera tem de passar da trava do menu.
    CHECK(kEsperaNoGabinete > kTravaDoMenu);
}

TEST_CASE("Resultado: a luta que abriu o Modo Semestre volta sozinha em qualquer lugar, depois de se ler a nota") {
    for (const bool arcade : {false, true}) {
        CHECK_FALSE(VoltaSozinha(arcade, kEsperaDaRevelacao - 0.1f, true));
        CHECK(VoltaSozinha(arcade, kEsperaDaRevelacao, true));
    }
    CHECK(kEsperaDaRevelacao < kEsperaNoGabinete);
    CHECK(kEsperaDaRevelacao > kTravaDoMenu);
}

TEST_CASE("Resultado: as mencoes novas ganham uma linha, depois da formatura e antes da parte de cada um") {
    Resumo r;
    r.nota = 85.0f;
    r.aprovado = true;
    r.temFicha = true;
    r.recordeAntes = 70.0f;
    CHECK(LinhaDasMencoes(r) == -1);
    const size_t sem = Linhas(r).size();

    r.mencoes = "Nova menção: prata";
    auto l = Linhas(r);
    REQUIRE(l.size() == sem + 1);
    CHECK(LinhaDasMencoes(r) == 4);
    CHECK(l[4] == r.mencoes);

    // Com a formatura, vem logo depois dela; e a parte de cada um desce uma linha.
    r.formados = {"89384"};
    r.partes = {{"89384", 120, 8, 3}, {"Estudante 2", 95, 2, 5}};
    r.titulos = {"quem mais perguntou", "quem mais cobriu"};
    l = Linhas(r);
    CHECK(LinhaDaFormatura(r) == 4);
    CHECK(LinhaDasMencoes(r) == 5);
    CHECK(l[5] == r.mencoes);
    CHECK(LinhaDaParte(r, 0) == 6);
    CHECK(LinhaDaParte(r, 1) == 8);
    // O lugar na prova da semana vai ao lado da nota.
    r.provaDaSemana = "2º de 5";
    l = Linhas(r);
    CHECK(l[0] == "Nota final: 85.00  ·  prova da semana: 2º de 5");
    CHECK(LinhaDaParte(r, 0) == 6);
    // O rival da turma vem por ultimo, antes da parte de cada um.
    r.rival = "Você passou 90112: agora está em 2º na turma";
    l = Linhas(r);
    CHECK(LinhaDoRival(r) == 6);
    CHECK(l[6] == r.rival);
    CHECK(LinhaDaParte(r, 0) == 7);
    CHECK(l.size() == static_cast<size_t>(kLinhasNoMaximo));   // o resumo mais cheio que existe ainda cabe
    r.mencoes.clear();
    CHECK(LinhaDoRival(r) == 5);                               // sem as mencoes, sobe uma
    r.rival.clear();
    r.provaDaSemana.clear();
    r.mencoes = "Nova menção: prata";

    // Quem reprovou nao ganha mencao, diga o campo o que disser.
    r.aprovado = false;
    CHECK(LinhaDasMencoes(r) == -1);
}

TEST_CASE("Resultado: quem reprovou ve o rival antes da devolutiva") {
    Resumo r;
    r.nota = 52.0f;
    r.temFicha = true;
    r.piorFase = Devolutiva::Fase{};
    r.causas = {Devolutiva::Causa{}};
    r.rival = "Faltaram 2.00 para passar 88001";
    const auto l = Linhas(r);
    CHECK(LinhaDoRival(r) == 4);
    CHECK(l[4] == r.rival);
    CHECK(LinhaDasCausas(r) == 6);
    CHECK(l.size() <= static_cast<size_t>(kLinhasNoMaximo));
    r.rival.clear();
    CHECK(LinhaDoRival(r) == -1);
    CHECK(LinhaDasCausas(r) == 5);
}

TEST_CASE("Resultado: o que a prova do semestre deu vem antes da devolutiva, dourado") {
    Resumo r;
    r.nota = 82.0f;
    r.aprovado = true;
    CHECK(LinhaDoSemestre(r) == -1);
    r.semestre = "+3 h complementares.";
    CHECK(LinhaDoSemestre(r) == 3);   // o semestre nao tem a linha do recorde
    CHECK(Linhas(r)[3] == r.semestre);

    // Quem reprovou a ve do mesmo jeito, e a devolutiva desce uma.
    r.aprovado = false;
    r.nota = 41.0f;
    r.piorFase = Devolutiva::Fase{};
    r.causas = {Devolutiva::Causa{}};
    auto l = Linhas(r);
    CHECK(l[3] == r.semestre);
    CHECK(LinhaDasCausas(r) == 5);
    CHECK(l[5].empty());

    // Na dupla, com a frase do professor e os titulos, o resumo mais cheio do semestre ainda cabe.
    r.fraseDoFim = "Você destruiu a sua própria nota.";
    r.partes = {{"89384", 120, 8, 3}, {"Estudante 2", 95, 2, 5}};
    r.titulos = {"quem mais perguntou", "quem mais cobriu"};
    l = Linhas(r);
    CHECK(LinhaDaFraseDoFim(r) == 4);
    CHECK(l[4] == r.fraseDoFim);
    CHECK(LinhaDaParte(r, 0) == 6);
    CHECK(LinhaDaParte(r, 1) == 8);
    CHECK(l.size() <= static_cast<size_t>(kLinhasNoMaximo));
}

TEST_CASE("Resultado: a frase do chefe toma o lugar da devolutiva, com ou sem a fase") {
    Resumo r;
    r.nota = 0.0f;
    r.temFicha = true;
    r.piorFase = Devolutiva::Fase{};
    r.causas = {Devolutiva::Causa{}};
    r.fraseDoFim = "Você destruiu a sua própria nota.";
    auto l = Linhas(r);
    CHECK(LinhaDaFraseDoFim(r) == 4);
    CHECK(l[4] == r.fraseDoFim);
    CHECK(LinhaDasCausas(r) == 5);
    CHECK(l[5].empty());
    // Sem a devolutiva ligada (Experimento.h), a frase vem do mesmo jeito.
    r.piorFase.reset();
    r.causas.clear();
    l = Linhas(r);
    CHECK(LinhaDaFraseDoFim(r) == 4);
    CHECK(l.size() == 5u);
    CHECK(l.back() == r.fraseDoFim);
    // Com o rival, ela desce uma.
    r.rival = "Faltaram 60.00 para passar 88001";
    CHECK(LinhaDaFraseDoFim(r) == 5);
    CHECK(Linhas(r)[5] == r.fraseDoFim);
    // Na dupla, a parte de cada um vem depois dela.
    r.partes = {Devolutiva::Parte{}, Devolutiva::Parte{}};
    CHECK(LinhaDaParte(r, 0) == 6);
    // E quem passou nunca a ve.
    r.aprovado = true;
    CHECK(LinhaDaFraseDoFim(r) == -1);
}

TEST_CASE("Resultado: entre dois 100, a nota extra maior e o recorde novo, e aparece ao lado da nota") {
    Resultado::Resumo r;
    r.temFicha = true;
    r.aprovado = true;
    r.nota = 100.0f;
    r.recordeAntes = 100.0f;
    r.extra = 20.0f;
    r.extraAntes = 12.0f;
    CHECK(Resultado::NovoRecorde(r));
    r.extra = 12.0f;
    CHECK_FALSE(Resultado::NovoRecorde(r));   // empatar nao e bater
    const auto linhas = Resultado::Linhas(r);
    REQUIRE_FALSE(linhas.empty());
    CHECK(linhas[0].find("+12.0") != std::string::npos);
    CHECK(linhas[1].find("+12.0") != std::string::npos);   // o recorde de antes, tambem com a dela
}

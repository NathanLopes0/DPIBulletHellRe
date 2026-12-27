//
// A conta da nota de uma batalha: o bonus de fase limpa, o acerto sofrido e o Ponto Extra.
//

#include "doctest.h"

#include "../Source/Regras/ContaDaNota.h"
#include "../Source/Regras/PontoExtra.h"

TEST_CASE("Conta: comeca na nota dada, sem acertos e sem fases limpas") {
    const Nota::Conta conta(40.0f, 2);
    CHECK(conta.Valor() == doctest::Approx(40.0f));
    CHECK(conta.AcertosSofridos() == 0);
    CHECK(conta.FasesLimpas() == 0);
}

TEST_CASE("Conta: a primeira fase fechada e a entrada na primeira fase, e nao paga") {
    Nota::Conta conta(40.0f);
    CHECK_FALSE(conta.FecharFase());
    CHECK(conta.Valor() == doctest::Approx(40.0f));
    CHECK(conta.FasesLimpas() == 0);
}

TEST_CASE("Conta: a fase sem acerto paga o bonus inteiro, sozinho e na dupla") {
    for (const std::size_t jogadores : {std::size_t{1}, std::size_t{2}}) {
        CAPTURE(jogadores);
        Nota::Conta conta(40.0f, jogadores);
        conta.FecharFase();
        CHECK(conta.FecharFase());
        CHECK(conta.Valor() == doctest::Approx(Nota::Somar(40.0f, Nota::kBonusDeFaseLimpa, 0)));
        CHECK(conta.FasesLimpas() == 1);
    }
}

TEST_CASE("Conta: um acerto tira o bonus da fase dele, e a fase seguinte comeca do zero") {
    Nota::Conta conta(50.0f);
    conta.FecharFase();
    conta.Descer();
    const float depoisDoAcerto = conta.Valor();
    CHECK_FALSE(conta.FecharFase());
    CHECK(conta.Valor() == doctest::Approx(depoisDoAcerto));
    CHECK(conta.FecharFase());
    CHECK(conta.FasesLimpas() == 1);
}

TEST_CASE("Conta: o acerto sofrido conta, e Descer devolve quanto a nota caiu") {
    Nota::Conta conta(50.0f);
    const float perda = conta.Descer();
    CHECK(perda == doctest::Approx(Nota::PerdaPorJogador(Nota::kPerdaPorAcerto, 1)));
    CHECK(conta.Valor() == doctest::Approx(50.0f - perda));
    CHECK(conta.AcertosSofridos() == 1);

    // Perto do zero, cai so o que havia.
    Nota::Conta quase(2.0f);
    CHECK(quase.Descer() == doctest::Approx(2.0f));
    CHECK(quase.Valor() == doctest::Approx(0.0f));
}

TEST_CASE("Conta: o multiplicador da perda multiplica o que cai") {
    Nota::Conta um(50.0f), dois(50.0f);
    CHECK(dois.Descer(2.0f) == doctest::Approx(2.0f * um.Descer(1.0f)));
}

TEST_CASE("Conta: na dupla o ganho de um e dividido, e a perda e dividida e aliviada") {
    Nota::Conta conta(50.0f, 2);
    CHECK(conta.PorJogador(1.0f) == doctest::Approx(Nota::PorJogador(1.0f, 2)));
    CHECK(conta.Descer() == doctest::Approx(Nota::PerdaPorJogador(Nota::kPerdaPorAcerto, 2)));
}

TEST_CASE("Conta: o teto cai com os acertos sofridos") {
    Nota::Conta conta(90.0f);
    for (int i = 0; i < Nota::kAcertosQuePerdemACheia; ++i) conta.Descer();
    conta.Subir(100.0f);
    CHECK(conta.Valor() <= doctest::Approx(Nota::TetoCom(Nota::kAcertosQuePerdemACheia)));
    CHECK_FALSE(Nota::ECheia(conta.Valor()));
}

TEST_CASE("Conta: o acerto perdoado pelo Atestado nao tira nota nem o 100, mas conta como sofrido") {
    Nota::Conta conta(80.0f);
    for (int i = 0; i < Nota::kAcertosQuePerdemACheia; ++i) conta.Perdoar();
    CHECK(conta.Valor() == doctest::Approx(80.0f));
    CHECK(conta.AcertosSofridos() == Nota::kAcertosQuePerdemACheia);
    CHECK(conta.AcertosQueContam() == 0);

    // Com os perdoados e um a menos que o limite, o 100 ainda vem; o seguinte o tira.
    for (int i = 0; i < Nota::kAcertosQuePerdemACheia - 1; ++i) conta.Descer();
    Nota::Conta ferida = conta;
    for (int i = 0; i < 1000; ++i) conta.Subir(1.0f);
    CHECK(Nota::ECheia(conta.Valor()));
    ferida.Descer();
    for (int i = 0; i < 1000; ++i) ferida.Subir(1.0f);
    CHECK_FALSE(Nota::ECheia(ferida.Valor()));
}

TEST_CASE("Conta: o ROLLBACK desfaz tambem os perdoados desde a marca") {
    Nota::Conta conta(60.0f);
    conta.Perdoar();
    const Nota::Conta::Marca marca = conta.Marcar();
    conta.Perdoar();
    conta.Descer();
    CHECK(conta.Desfazer(marca));
    CHECK(conta.AcertosSofridos() == 1);
    CHECK(conta.AcertosQueContam() == 0);
}

TEST_CASE("Conta: o Ponto Extra vale os acertos da sobrecarga, repartidos") {
    for (const std::size_t jogadores : {std::size_t{1}, std::size_t{2}}) {
        CAPTURE(jogadores);
        Nota::Conta conta(40.0f, jogadores);
        conta.GastarPontoExtra();
        CHECK(conta.Valor() == doctest::Approx(PontoExtra::NotaDepois(
                                   40.0f, 0, Nota::PorJogador(Nota::kGanhoPorAcerto, jogadores),
                                   PontoExtra::TirosNaSobrecarga())));
        CHECK(conta.Valor() > 40.0f);
    }
}

TEST_CASE("Conta: os acertos a mais do acumulador pagam como tiros no professor, pela curva") {
    Nota::Conta conta(75.0f), umAUm(75.0f);
    conta.PagarAcertos(7);
    for (int k = 0; k < 7; ++k) umAUm.Subir(Nota::kGanhoPorAcerto);
    CHECK(conta.Valor() == doctest::Approx(umAUm.Valor()));
    // O Ponto Extra sao os da sobrecarga; com mais alguns, vale mais.
    Nota::Conta deSempre(75.0f), somado(75.0f);
    deSempre.GastarPontoExtra();
    somado.GastarPontoExtra();
    somado.PagarAcertos(12);
    CHECK(somado.Valor() > deSempre.Valor());
    const float antes = conta.Valor();
    conta.PagarAcertos(0);
    CHECK(conta.Valor() == antes);
}

TEST_CASE("Conta: a transacao - ROLLBACK se a nota caiu (e os acertos deixam de contar), COMMIT se nao") {
    // Caiu: volta a nota, o teto e a fase limpa.
    Nota::Conta c(60.0f);
    c.FecharFase();                      // a entrada na primeira fase
    const Nota::Conta::Marca marca = c.Marcar();
    c.Descer();
    c.Descer();
    CHECK(c.Valor() < 60.0f);
    CHECK(c.AcertosSofridos() == 2);
    CHECK(c.Desfazer(marca));
    CHECK(c.Valor() == doctest::Approx(60.0f));
    CHECK(c.AcertosSofridos() == 0);
    CHECK(c.FecharFase());               // sem acerto que conte: a fase paga o bonus
    CHECK(c.FasesLimpas() == 1);

    // Os acertos de antes do BEGIN continuam contando.
    Nota::Conta d(60.0f);
    d.FecharFase();
    d.Descer();
    const Nota::Conta::Marca depoisDeUm = d.Marcar();
    d.Descer();
    CHECK(d.Desfazer(depoisDeUm));
    CHECK(d.Valor() == doctest::Approx(depoisDeUm.nota));
    CHECK(d.AcertosSofridos() == 1);
    CHECK_FALSE(d.FecharFase());

    // Nao caiu: COMMIT, e nada muda - nem os acertos que a nota ja recuperou.
    Nota::Conta e(60.0f);
    const Nota::Conta::Marca antes = e.Marcar();
    e.Descer();
    for (int i = 0; i < 400; ++i) e.Subir(Nota::kGanhoPorAcerto);
    const float subiu = e.Valor();
    REQUIRE(subiu > 60.0f);
    CHECK_FALSE(e.Desfazer(antes));
    CHECK(e.Valor() == doctest::Approx(subiu));
    CHECK(e.AcertosSofridos() == 1);
}

// ---- A nota extra, escondida depois do 100 ----

TEST_CASE("Conta: a nota extra junta o que passaria do 100, e nao muda a nota") {
    Nota::Conta conta(99.0f);
    conta.Subir(30.0f);
    CHECK(Nota::ECheia(conta.Valor()));
    const float naChegada = conta.Extra();
    CHECK(naChegada > 0.0f);
    CHECK(naChegada == doctest::Approx(99.0f + Nota::Ganho(99.0f, 30.0f) - 100.0f));   // so o que passou
    conta.Subir(3.0f);
    CHECK(conta.Valor() == doctest::Approx(100.0f));
    CHECK(conta.Extra() == doctest::Approx(naChegada + 3.0f));   // ja na cheia, o ganho inteiro
}

TEST_CASE("Conta: longe do 100 nao ha extra, e quem perdeu a cheia nao junta mais") {
    Nota::Conta conta(50.0f);
    conta.Subir(5.0f);
    CHECK(conta.Extra() == doctest::Approx(0.0f));

    Nota::Conta ferido(100.0f);
    for (int i = 0; i < Nota::kAcertosQuePerdemACheia; ++i) ferido.Descer();
    for (int i = 0; i < 200; ++i) ferido.Subir(5.0f);
    CHECK_FALSE(Nota::ECheia(ferido.Valor()));
    CHECK(ferido.Extra() == doctest::Approx(0.0f));
}

TEST_CASE("Conta: o acerto sofrido tira da extra o mesmo que da nota, sem passar de zero") {
    Nota::Conta conta(100.0f);
    conta.Subir(10.0f);
    REQUIRE(conta.Extra() == doctest::Approx(10.0f));
    conta.Descer();
    CHECK(conta.Extra() == doctest::Approx(10.0f - Nota::kPerdaPorAcerto));
    conta.Descer();
    CHECK(conta.Extra() == doctest::Approx(0.0f));
}

TEST_CASE("Conta: o ROLLBACK devolve a extra da marca") {
    Nota::Conta conta(100.0f);
    conta.Subir(10.0f);
    const Nota::Conta::Marca marca = conta.Marcar();
    conta.Descer();
    CHECK(conta.Desfazer(marca));
    CHECK(conta.Extra() == doctest::Approx(10.0f));
}

TEST_CASE("Nota: a extra aparece com uma casa e o sinal") {
    CHECK(Nota::TextoDaExtra(37.46f) == "+37.5");
    CHECK(Nota::TextoDaExtra(0.0f) == "+0.0");
    CHECK(Nota::TextoDaExtra(120.04f) == "+120.0");
}

TEST_CASE("Conta: o fator do ganho vale para tudo o que sobe a nota, e nao para o que ela perde") {
    Nota::Conta conta(40.0f, 2);
    conta.DefinirGanho(0.6f);
    conta.Subir(5.0f);
    CHECK(conta.Valor() == doctest::Approx(43.0f));
    conta.FecharFase();
    conta.FecharFase();   // o bonus de fase limpa
    CHECK(conta.Valor() == doctest::Approx(43.0f + 0.6f * Nota::kBonusDeFaseLimpa));
    const float antes = conta.Valor();
    conta.PagarAcertos(10);
    CHECK(conta.Valor() == doctest::Approx(PontoExtra::NotaDepois(antes, 0, 0.6f * Nota::kGanhoPorAcerto / 2.0f, 10)));
    Nota::Conta cheia(100.0f, 2);
    cheia.DefinirGanho(0.6f);
    cheia.Subir(5.0f);
    CHECK(cheia.Extra() == doctest::Approx(3.0f));
    CHECK(cheia.Descer() == doctest::Approx(Nota::PerdaPorJogador(Nota::kPerdaPorAcerto, 2)));
}

TEST_CASE("Conta: com os ganhos guardados, so o que o professor entrega sobe a nota") {
    Nota::Conta conta(40.0f);
    conta.GuardarOsGanhos();
    conta.FecharFase();
    conta.Subir(1.0f);
    CHECK(conta.FecharFase());   // a fase foi limpa, e conta como limpa
    conta.PagarAcertos(2);
    CHECK(conta.Valor() == doctest::Approx(40.0f));
    const float guardado = 1.0f + Nota::kBonusDeFaseLimpa + 2.0f * Nota::kGanhoPorAcerto;
    CHECK(conta.Guardado() == doctest::Approx(guardado));

    CHECK_FALSE(conta.Resgatar(guardado + 1.0f));
    CHECK(conta.Guardado() == doctest::Approx(guardado));
    CHECK(conta.Resgatar(10.0f));
    CHECK(conta.Guardado() == doctest::Approx(guardado - 10.0f));
    CHECK(conta.Valor() == doctest::Approx(40.0f));   // resgatar nao paga: quem paga e a bala pega

    conta.Entregar(5.0f);
    CHECK(conta.Valor() == doctest::Approx(45.0f));
    conta.Descer();   // o acerto sofrido cobra como sempre
    CHECK(conta.Valor() == doctest::Approx(45.0f - Nota::kPerdaPorAcerto));
}

TEST_CASE("Conta: sem guardar, Subir paga na hora e nada fica guardado") {
    Nota::Conta conta(40.0f);
    conta.Subir(5.0f);
    CHECK(conta.Valor() == doctest::Approx(45.0f));
    CHECK(conta.Guardado() == 0.0f);
}

// A atualizacao ao abrir: quando procurar, e o que conta como versao nova.

#include "doctest.h"

#include "../Source/Motor/Atualizacao.h"

using Atualizacao::Versao;

TEST_CASE("Atualizacao: so procura quem abre o jogo para jogar") {

    CHECK(Atualizacao::DeveProcurar({}));
    CHECK(Atualizacao::DeveProcurar({"--semestre"}));

    // O gabinete nao tem rede.
    CHECK_FALSE(Atualizacao::DeveProcurar({"--arcade"}));
    CHECK_FALSE(Atualizacao::DeveProcurar({"--arcade", "--semestre"}));
    // As simulacoes e os experimentos ficam na versao que tem.
    CHECK_FALSE(Atualizacao::DeveProcurar({"--semestre", "--etapa", "4"}));
    CHECK_FALSE(Atualizacao::DeveProcurar({"--condicao", "x"}));
    // Quem acabou de passar pelo atualizador nao procura de novo.
    CHECK_FALSE(Atualizacao::DeveProcurar({Atualizacao::kSemAtualizar}));
    CHECK_FALSE(Atualizacao::DeveProcurar({"--semestre", Atualizacao::kSemAtualizar}));
}

TEST_CASE("Atualizacao: le o versao.txt da pasta e o publicado") {

    // O da pasta vem em CRLF, conforme quem o gravou, e sem o tamanho do zip.
    const Versao daPasta = Atualizacao::Ler("2.30\r\n25/12/2026 10:00\r\ncommit: 1c73019\r\njogo: 27000000\r\n");
    CHECK(daPasta.numero == "2.30");
    CHECK(daPasta.download == 0);

    const Versao publicada = Atualizacao::Ler("2.31\n25/12/2026 12:00\ncommit: abcdef0\njogo: 27000000\ndownload: 18454938\n");
    CHECK(publicada.numero == "2.31");
    CHECK(publicada.download == 18454938);

    CHECK(Atualizacao::Ler("").numero.empty());
}

TEST_CASE("Atualizacao: ha versao nova quando a publicada e outra") {

    CHECK(Atualizacao::HaNova({"2.30", 0, 0}, {"2.31", 100, 0}));
    CHECK_FALSE(Atualizacao::HaNova({"2.31", 0, 0}, {"2.31", 100, 0}));
    // Antes dos numeros, a versao era o commit.
    CHECK(Atualizacao::HaNova({"d5787b5", 0, 0}, {"2.31", 100, 0}));
}

TEST_CASE("Atualizacao: uma resposta que nao e um versao.txt nao atualiza nada") {

    const Versao daPasta{"2.30", 0, 0};
    CHECK_FALSE(Atualizacao::HaNova(daPasta, Atualizacao::Ler("")));
    CHECK_FALSE(Atualizacao::HaNova(daPasta, Atualizacao::Ler("<!DOCTYPE html>\ndownload: 100\n")));
    // Sem o tamanho do zip nao ha como mostrar o andamento nem conferir o que veio.
    CHECK_FALSE(Atualizacao::HaNova(daPasta, Atualizacao::Ler("2.31\n")));
}

TEST_CASE("Atualizacao: o andamento do download") {

    CHECK(Atualizacao::Fracao(0, 100) == doctest::Approx(0.0f));
    CHECK(Atualizacao::Fracao(25, 100) == doctest::Approx(0.25f));
    CHECK(Atualizacao::Fracao(120, 100) == doctest::Approx(1.0f));
    CHECK(Atualizacao::Fracao(10, 0) == doctest::Approx(0.0f));

    constexpr long long MB = 1024 * 1024;
    CHECK(Atualizacao::Andamento(8 * MB + MB / 5, 17 * MB + 6 * MB / 10) == "8,2 de 17,6 MB");
    CHECK(Atualizacao::Andamento(0, 2 * MB) == "0,0 de 2,0 MB");
}

TEST_CASE("Atualizacao: com a ordem dos commits, so a mais nova conta") {

    // O pacote do Linux segue a master. Um feito a mao, de um commit que ela ainda nao tem, fica.
    CHECK(Atualizacao::HaNova({"2.0", 0, 900}, {"2.1", 100, 910}));
    CHECK_FALSE(Atualizacao::HaNova({"abc1234", 0, 1200}, {"2.1", 100, 910}));
    CHECK_FALSE(Atualizacao::HaNova({"abc1234", 0, 910}, {"2.1", 100, 910}));

    CHECK(Atualizacao::Ler("2.1\ncommit: abc\nordem: 910\ndownload: 100\n").ordem == 910);
}

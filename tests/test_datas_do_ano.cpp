// As datas do ano: a conta da Pascoa, o que cai em cada dia, e quando o jogo se enfeita.

#include "doctest.h"

#include <algorithm>
#include <array>
#include <string>

#include "../Source/Regras/DatasDoAno.h"

using namespace DatasDoAno;

namespace {
    bool Tem(const Dia& d, const Festa f) {
        const auto festas = Do(d);
        return std::find(festas.begin(), festas.end(), f) != festas.end();
    }

    /// Se a festa vale exatamente de 'de' a 'ate' naquele ano, e em nenhum outro dia dele.
    void SoEntre(const Festa f, const Dia& de, const Dia& ate) {
        CAPTURE(Nome(f));
        for (Dia d{de.ano, 1, 1}; d.ano == de.ano; d = Somar(d, 1)) {
            CAPTURE(d.mes);
            CAPTURE(d.dia);
            CHECK(Tem(d, f) == (Numero(d) >= Numero(de) && Numero(d) <= Numero(ate)));
        }
    }
}

// ---- As contas de calendario ----

TEST_CASE("DatasDoAno: a Pascoa de anos conhecidos, das mais cedo as mais tarde") {
    CHECK(Pascoa(2024) == Dia{2024, 3, 31});
    CHECK(Pascoa(2026) == Dia{2026, 4, 5});
    CHECK(Pascoa(2027) == Dia{2027, 3, 28});
    CHECK(Pascoa(2028) == Dia{2028, 4, 16});
    CHECK(Pascoa(2029) == Dia{2029, 4, 1});
    CHECK(Pascoa(2030) == Dia{2030, 4, 21});
    // Os extremos: 22 de marco e 25 de abril.
    CHECK(Pascoa(1818) == Dia{1818, 3, 22});
    CHECK(Pascoa(2038) == Dia{2038, 4, 25});
}

TEST_CASE("DatasDoAno: a Pascoa e sempre num domingo") {
    // 3 de janeiro de 2027 foi um domingo.
    const int domingo = Numero(Dia{2027, 1, 3});
    for (int ano = 2000; ano <= 2100; ++ano) {
        CAPTURE(ano);
        CHECK((Numero(Pascoa(ano)) - domingo) % 7 == 0);
    }
}

TEST_CASE("DatasDoAno: somar dias vira o mes, o ano e o fevereiro bissexto") {
    CHECK(Somar(Dia{2027, 12, 31}, 1) == Dia{2028, 1, 1});
    CHECK(Somar(Dia{2028, 1, 1}, -1) == Dia{2027, 12, 31});
    CHECK(Somar(Dia{2028, 2, 28}, 1) == Dia{2028, 2, 29});
    CHECK(Somar(Dia{2027, 2, 28}, 1) == Dia{2027, 3, 1});
    CHECK(Numero(Somar(Dia{2027, 1, 1}, 400)) - Numero(Dia{2027, 1, 1}) == 400);
}

TEST_CASE("DatasDoAno: o dia do ano") {
    CHECK(DoAno(Dia{2027, 1, 1}) == 1);
    CHECK(DoAno(Dia{2027, 12, 31}) == 365);
    CHECK(DoAno(Dia{2028, 12, 31}) == 366);
}

TEST_CASE("DatasDoAno: ler o dia da linha de comando") {
    REQUIRE(Ler("2027-06-23"));
    CHECK(*Ler("2027-06-23") == Dia{2027, 6, 23});
    CHECK(Ler("2028-02-29"));
    for (const char* ruim : {"", "2027", "2027-13-01", "2027-02-29", "2027-06-31", "2027-06-00", "23/06/2027", "2027-06-23x"}) {
        CAPTURE(ruim);
        CHECK_FALSE(Ler(ruim));
    }
}

// ---- O que cai em cada dia ----

TEST_CASE("DatasDoAno: as datas que mudam com o ano") {
    // Em 2027 a terca de Carnaval e 9 de fevereiro; em 2028, dia 29.
    SoEntre(Festa::Carnaval, Dia{2027, 1, 29}, Dia{2027, 2, 10});
    SoEntre(Festa::Carnaval, Dia{2028, 2, 18}, Dia{2028, 3, 1});
    SoEntre(Festa::Pascoa, Dia{2027, 3, 21}, Dia{2027, 3, 28});
    SoEntre(Festa::Pascoa, Dia{2028, 4, 9}, Dia{2028, 4, 16});
}

TEST_CASE("DatasDoAno: as datas fixas") {
    SoEntre(Festa::PrimeiroDeAbril, Dia{2027, 4, 1}, Dia{2027, 4, 1});
    SoEntre(Festa::FestaJunina, Dia{2027, 6, 1}, Dia{2027, 6, 30});
    SoEntre(Festa::Turing, Dia{2027, 6, 23}, Dia{2027, 6, 23});
    SoEntre(Festa::Ufv, Dia{2027, 8, 25}, Dia{2027, 8, 31});
    SoEntre(Festa::Professor, Dia{2027, 10, 11}, Dia{2027, 10, 17});
    SoEntre(Festa::Natal, Dia{2027, 12, 1}, Dia{2027, 12, 31});
}

TEST_CASE("DatasDoAno: o Halloween ocupa as duas ultimas semanas de outubro") {
    SoEntre(Festa::Halloween, Dia{2027, 10, 18}, Dia{2027, 10, 31});
    CHECK(Numero(Dia{2027, 10, 31}) - Numero(Dia{2027, 10, 18}) + 1 == 14);
}

TEST_CASE("DatasDoAno: o dia 256 e 13 de setembro, ou 12 no ano bissexto") {
    SoEntre(Festa::Programador, Dia{2027, 9, 13}, Dia{2027, 9, 13});
    SoEntre(Festa::Programador, Dia{2028, 9, 12}, Dia{2028, 9, 12});
}

TEST_CASE("DatasDoAno: o Ano-Novo atravessa a virada") {
    CHECK_FALSE(Tem(Dia{2027, 12, 30}, Festa::AnoNovo));
    CHECK(Tem(Dia{2027, 12, 31}, Festa::AnoNovo));
    CHECK(Tem(Dia{2028, 1, 1}, Festa::AnoNovo));
    CHECK(Tem(Dia{2028, 1, 6}, Festa::AnoNovo));
    CHECK_FALSE(Tem(Dia{2028, 1, 7}, Festa::AnoNovo));
}

TEST_CASE("DatasDoAno: a data de um dia so manda na que esta em volta dela") {
    CHECK(Do(Dia{2027, 6, 23}) == std::vector<Festa>{Festa::Turing, Festa::FestaJunina});
    // Em 2029 a Pascoa cai em 1o de abril.
    CHECK(Do(Dia{2029, 4, 1}) == std::vector<Festa>{Festa::PrimeiroDeAbril, Festa::Pascoa});
    CHECK(Do(Dia{2027, 12, 31}) == std::vector<Festa>{Festa::AnoNovo, Festa::Natal});
}

TEST_CASE("DatasDoAno: num dia comum, nada") {
    for (const Dia& d : {Dia{2027, 1, 15}, Dia{2027, 3, 10}, Dia{2027, 5, 20}, Dia{2027, 7, 1}, Dia{2027, 9, 14}, Dia{2027, 11, 2}}) {
        CHECK(Do(d).empty());
    }
}

TEST_CASE("DatasDoAno: todo ano tem todas as datas, com o mesmo tamanho, ate o ano 3000") {
    // O jogo fica no DPI: nenhuma data depende de uma tabela que acabe. O Windows conta os dias ate o ano 3000.
    constexpr std::size_t kFestas = static_cast<std::size_t>(Festa::Natal) + 1;
    std::array<int, kFestas> esperado{};
    const auto dias = [&esperado](const Festa f) -> int& { return esperado[static_cast<std::size_t>(f)]; };
    dias(Festa::AnoNovo) = 7;
    dias(Festa::Carnaval) = 13;
    dias(Festa::Pascoa) = 8;
    dias(Festa::PrimeiroDeAbril) = 1;
    dias(Festa::FestaJunina) = 30;
    dias(Festa::Turing) = 1;
    dias(Festa::Ufv) = 7;
    dias(Festa::Programador) = 1;
    dias(Festa::Professor) = 7;
    dias(Festa::Halloween) = 14;
    dias(Festa::Natal) = 31;

    for (int ano = 2027; ano <= 3000; ++ano) {
        std::array<int, kFestas> vistos{};
        for (Dia d{ano, 1, 1}; d.ano == ano; d = Somar(d, 1)) {
            for (const Festa f : Do(d)) ++vistos[static_cast<std::size_t>(f)];
        }
        CAPTURE(ano);
        REQUIRE(vistos == esperado);
        // Na virada, o ano da saudacao e um so: o que comeca.
        REQUIRE(Frase(Festa::AnoNovo, Dia{ano, 12, 31}) == "Feliz " + std::to_string(ano + 1) + ", DPI!");
        REQUIRE(Frase(Festa::AnoNovo, Dia{ano + 1, 1, 1}) == "Feliz " + std::to_string(ano + 1) + ", DPI!");
    }
}

// ---- Quando o jogo se enfeita ----

TEST_CASE("DatasDoAno: a simulacao fica sem enfeite, a nao ser que peca o dia ou o Natal") {
    const Dia junho{2027, 6, 10}, dezembro{2027, 12, 10}, julho{2027, 7, 10};
    CHECK(Ativas(junho, false, std::nullopt, false) == std::vector<Festa>{Festa::FestaJunina});
    CHECK(Ativas(junho, false, std::nullopt, true).empty());
    CHECK(Ativas(junho, true, std::nullopt, true) == std::vector<Festa>{Festa::FestaJunina});
    CHECK(Ativas(dezembro, false, std::nullopt, false) == std::vector<Festa>{Festa::Natal});
    CHECK(Ativas(dezembro, false, std::nullopt, true).empty());
    CHECK(Ativas(julho, false, true, true) == std::vector<Festa>{Festa::Natal});
}

TEST_CASE("DatasDoAno: o --sem-natal tira so o Natal") {
    CHECK(Ativas(Dia{2027, 12, 10}, false, false, false).empty());
    CHECK(Ativas(Dia{2027, 12, 31}, false, false, false) == std::vector<Festa>{Festa::AnoNovo});
    CHECK(Ativas(Dia{2027, 6, 10}, false, false, false) == std::vector<Festa>{Festa::FestaJunina});
}

TEST_CASE("DatasDoAno: sem relogio no sistema, sem enfeite") {
    CHECK(Ativas(Dia{}, false, std::nullopt, false).empty());
    // O do gabinete, sem a pilha, volta para um ano velho: nada de "Feliz 2000".
    CHECK(Ativas(Dia{2000, 1, 1}, false, std::nullopt, false).empty());
    CHECK(Ativas(Dia{2000, 1, 1}, true, std::nullopt, false) == std::vector<Festa>{Festa::AnoNovo});
    CHECK(Ativas(Dia{2026, 12, 31}, false, std::nullopt, false) == std::vector<Festa>{Festa::AnoNovo, Festa::Natal});
}

TEST_CASE("DatasDoAno: as frases com conta") {
    CHECK(Frase(Festa::AnoNovo, Dia{2027, 12, 31}) == "Feliz 2028, DPI!");
    CHECK(Frase(Festa::AnoNovo, Dia{2028, 1, 1}) == "Feliz 2028, DPI!");
    CHECK(Frase(Festa::Ufv, Dia{2027, 8, 28}) == "Parabéns, UFV! 101 anos!");
    CHECK(Frase(Festa::Turing, Dia{2027, 6, 23}) == "Alan Turing, 115 anos!");
}

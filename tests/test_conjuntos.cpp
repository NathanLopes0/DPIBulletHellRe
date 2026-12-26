//
// Os conjuntos do Pascal na fase 2 do Luizinho.
//

#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include "../Source/Attacks/Conjuntos.h"

using namespace Conjuntos;

namespace {
    /// As colunas em que chove, escritas: "xxx...xxx".
    std::string Desenho(const Colunas& c) {
        std::string s;
        for (const bool chove : c) s += chove ? 'x' : '.';
        return s;
    }
}

TEST_CASE("Conjuntos: o vetor comeca em 1, em 'a' ou em 60") {
    CHECK(Escrito(Indice::Numeros, 0) == "1");
    CHECK(Escrito(Indice::Numeros, 8) == "9");
    CHECK(Escrito(Indice::Letras, 0) == "'a'");
    CHECK(Escrito(Indice::Letras, 8) == "'i'");
    CHECK(Escrito(Indice::Notas, 0) == "60");
    CHECK(Escrito(Indice::Notas, 8) == "68");
    CHECK(Cara(Indice::Numeros, 3) == "Numero4");
    CHECK(Cara(Indice::Letras, 3) == "LetraD");
    CHECK(Cara(Indice::Notas, 3) == "Nota63");
    CHECK(Escrito(Indice::Letras, Intervalo{0, 2}) == "'a'..'c'");
    CHECK(Escrito(Indice::Numeros, Intervalo{4, 4}) == "5");
}

TEST_CASE("Conjuntos: cada forma chove onde o Pascal diz que a condicao vale") {
    // Conferido no Free Pascal 3.2.2, com x de 1 a 9.
    CHECK(Desenho(Avaliar({Forma::Pertence, Indice::Numeros, {0, 2}, {6, 8}})) == "xxx...xxx");
    CHECK(Desenho(Avaliar({Forma::Uniao, Indice::Numeros, {0, 1}, {4, 8}})) == "xx..xxxxx");
    CHECK(Desenho(Avaliar({Forma::Diferenca, Indice::Numeros, {0, 8}, {3, 5}})) == "xxx...xxx");
    CHECK(Desenho(Avaliar({Forma::Intersecao, Indice::Numeros, {0, 5}, {2, 8}})) == "..xxxx...");
    CHECK(Desenho(Avaliar({Forma::Negacao, Indice::Numeros, {3, 5}, {}})) == "xxx...xxx");
    CHECK(Desenho(Avaliar({Forma::Subintervalo, Indice::Numeros, {3, 5}, {}})) == "xxx...xxx");
}

TEST_CASE("Conjuntos: os textos sao Pascal") {
    CHECK(Condicao({Forma::Pertence, Indice::Letras, {0, 2}, {6, 8}}) == "x in ['a'..'c', 'g'..'i']");
    CHECK(Condicao({Forma::Uniao, Indice::Numeros, {0, 2}, {6, 8}}) == "x in [1..3] + [7..9]");
    CHECK(Condicao({Forma::Diferenca, Indice::Notas, {0, 8}, {3, 5}}) == "x in [60..68] - [63..65]");
    CHECK(Condicao({Forma::Intersecao, Indice::Numeros, {0, 5}, {2, 8}}) == "x in [1..6] * [3..9]");
    CHECK(Condicao({Forma::Negacao, Indice::Numeros, {3, 5}, {}}) == "not (x in [4..6])");
    CHECK(Linha({Forma::Negacao, Indice::Numeros, {3, 5}, {}}, false) ==
          "if not (x in [4..6]) then nota := nota - 1;");
    const Comando sub{Forma::Subintervalo, Indice::Numeros, {3, 5}, {}};
    CHECK(Linha(sub, false) == "{$R+} var x: 4..6;  x := n;");
    CHECK(Linha(sub, true) == "Runtime error 201: Range check error");
}

TEST_CASE("Conjuntos: todo comando chove no aluno e deixa um abrigo largo a ate duas colunas dele") {
    std::set<std::string> desenhos;
    for (int f = 0; f < kFormas; ++f) {
        for (int coluna = 0; coluna < kColunas; ++coluna) {
            for (std::uint32_t s = 0; s < 40; ++s) {
                const Comando c = Proximo(static_cast<Forma>(f), Indice::Numeros, coluna, s * 2654435761u);
                const Colunas chove = Avaliar(c);
                CAPTURE(Condicao(c));
                CAPTURE(coluna);
                CHECK(Vale(chove, coluna));
                // So a intersecao, que e um pedaco so, nao serve a quem esta perto da borda.
                const bool naBorda = coluna < 2 || coluna > kColunas - 3;
                CHECK(c.forma == (static_cast<Forma>(f) == Forma::Intersecao && naBorda ? Forma::Negacao
                                                                                       : static_cast<Forma>(f)));
                desenhos.insert(Desenho(chove));
            }
        }
    }
    CHECK(desenhos.size() > 15u);
}

TEST_CASE("Conjuntos: o que nao vale - o aluno no seco, o abrigo estreito e o abrigo longe") {
    const auto colunas = [](const std::string& s) {
        Colunas c{};
        for (size_t i = 0; i < c.size(); ++i) c[i] = s[i] == 'x';
        return c;
    };
    CHECK(Vale(colunas("xxx...xxx"), 0) == false);   // o abrigo fica a tres colunas
    CHECK(Vale(colunas("xxx...xxx"), 1));
    CHECK_FALSE(Vale(colunas("xxx...xxx"), 4));      // o aluno ja esta no seco
    CHECK_FALSE(Vale(colunas("xxxx.xx.."), 3));      // um abrigo de uma coluna so
    CHECK_FALSE(Vale(colunas("xxxxxxxxx"), 4));
    CHECK_FALSE(Vale(colunas("......xxx"), 7));      // chove em poucas
}

TEST_CASE("Conjuntos: a luta abre com o conjunto escrito, fecha com o subintervalo e troca de indice no meio") {
    std::set<std::vector<Forma>> ordens;
    for (std::uint32_t semente = 0; semente < 300; ++semente) {
        Variacao::Sorteio s = Variacao::SorteioDa(semente, kFaseDosConjuntos);
        const auto ordem = OrdemDaLuta(s);
        REQUIRE(ordem.size() == static_cast<size_t>(kComandos));
        CHECK(ordem.front() == Forma::Pertence);
        CHECK(ordem.back() == Forma::Subintervalo);
        CHECK(std::set<Forma>(ordem.begin(), ordem.end()).size() == static_cast<size_t>(kFormas));
        ordens.insert(ordem);
        const auto indices = IndicesDaLuta(s);
        REQUIRE(indices.size() == static_cast<size_t>(kComandos));
        CHECK(indices.front() != indices.back());
        CHECK(std::set<Indice>(indices.begin(), indices.end()).size() == 2u);
    }
    CHECK(ordens.size() > 100u);
}

TEST_CASE("Conjuntos: a chuva fica dentro da coluna dela") {
    constexpr float largura = 1200.0f;
    for (int i = 0; i < kColunas; ++i) CHECK(ColunaDe(MeioDaColuna(i, largura), largura) == i);
    CHECK(ColunaDe(-5.0f, largura) == 0);
    CHECK(ColunaDe(largura, largura) == kColunas - 1);
    for (int linha = 0; linha < kLinhas; ++linha) {
        const auto xs = DesviosDaLinha(linha);
        CHECK(xs.size() == static_cast<size_t>(kPorLinha));
        for (const float x : xs) CHECK(std::fabs(x) + kLadoDoChip / 2.0f < largura / kColunas / 2.0f);
    }
    CHECK(DesviosDaLinha(0) != DesviosDaLinha(1));
}

TEST_CASE("Conjuntos: os comandos cabem na fase, e a chuva acaba antes do seguinte") {
    CHECK(kPrimeiro + static_cast<float>(kComandos) * kPorComando == doctest::Approx(Fase::kDuracao));
    CHECK(kAviso + kEntreLinhas * static_cast<float>(kLinhas) < kMenorIntervalo);
    CHECK(kAtribuicao < kMenorIntervalo);
    // O primeiro comando e so a chuva: o ":=" vem num sim e noutro nao.
    CHECK_FALSE(TemAtribuicao(0));
    CHECK(TemAtribuicao(1));
    CHECK_FALSE(TemAtribuicao(2));
    // Da tempo de andar ate o abrigo mais longe: o aluno faz 300 px/s, e o tiro cai de kTopoDaChuva ate o
    // pe do campo.
    const float caminho = (static_cast<float>(kMaisLonge) - 0.5f + 0.2f) * 1200.0f / kColunas;
    CHECK(caminho / 300.0f < kAviso + 400.0f / (kVelocidadeDaChuva * 1.1f));
    std::set<int> segundos;
    for (std::uint32_t s = 0; s < 200; ++s) {
        const auto h = Horarios(s);
        REQUIRE(static_cast<int>(h.size()) == kComandos);
        CHECK(h.front() == doctest::Approx(kPrimeiro));
        for (size_t k = 1; k < h.size(); ++k) CHECK(h[k] - h[k - 1] >= kMenorIntervalo - 0.001f);
        CHECK(h.back() + kMenorIntervalo <= Fase::kDuracao + 0.01f);
        segundos.insert(static_cast<int>(h[3] * 10.0f));
    }
    CHECK(segundos.size() > 5u);
}

TEST_CASE("Conjuntos: o Dificil cai mais rapido, e o Normal e o de sempre") {
    const Degrau n = DegrauDo(Dificuldade::Nivel::Normal);
    const Degrau d = DegrauDo(Dificuldade::Nivel::Dificil);
    CHECK(n.rapidez == 1.0f);
    CHECK(d.rapidez > n.rapidez);
}

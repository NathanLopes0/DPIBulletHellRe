//
// O lugar dos desenhos dos poderes em volta do aluno: os andares, as estrelas do bolso e a conferencia dos desenhos
// presos a ele. O jogo inteiro, com todos os poderes, quem confere e o Ferramentas/desenhos-no-lugar.sh.
//

#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <random>
#include <vector>

#include "../Source/Curso/Aprendizados/Andares.h"
#include "../Source/Curso/Aprendizados/DesenhosPresos.h"
#include "../Source/Interface/EstrelasDoBolso.h"

using Aprendizados::Andares;
using Aprendizados::DesenhosPresos;
using Vez = Andares::Vez;

TEST_CASE("Andares: os desenhos pequenos dividem a fileira, lado a lado, e o que nao cabe nela sobe") {
    Andares andares(38.0f, 130.0f, 170.0f);
    CHECK(andares.Topo() == doctest::Approx(38.0f));
    const int cadeado = andares.Reservar(22.0f, 27.0f, Vez::Sempre);
    REQUIRE(andares.Onde(cadeado));
    CHECK(andares.Onde(cadeado)->meio == doctest::Approx(0.0f));
    CHECK(andares.Onde(cadeado)->pe == doctest::Approx(38.0f));

    // O segundo entra ao lado, com um vao, e os dois ficam centrados no aluno.
    const int vetor = andares.Reservar(84.0f, 20.0f, Vez::Sempre);
    REQUIRE(andares.Onde(vetor));
    CHECK(andares.Onde(cadeado)->pe == doctest::Approx(38.0f));
    CHECK(andares.Onde(vetor)->pe == doctest::Approx(38.0f));
    CHECK(andares.Onde(cadeado)->meio == doctest::Approx(-46.0f));
    CHECK(andares.Onde(vetor)->meio == doctest::Approx(15.0f));
    CHECK(andares.Topo() == doctest::Approx(65.0f));

    // O terceiro nao cabe na largura: vai para a fileira de cima, depois do mais alto da de baixo.
    const int bits = andares.Reservar(86.0f, 12.0f, Vez::Sempre);
    REQUIRE(andares.Onde(bits));
    CHECK(andares.Onde(bits)->pe == doctest::Approx(65.0f));
    CHECK(andares.Onde(bits)->meio == doctest::Approx(0.0f));
}

TEST_CASE("Andares: perto do aluno fica quem solta Duvidas, depois o que esta sempre la, e depois o que so aparece agindo") {
    Andares andares(38.0f, 200.0f, 170.0f);
    const int leque = andares.Reservar(80.0f, 26.0f, Vez::SoAoAgir);
    const int vetor = andares.Reservar(84.0f, 20.0f, Vez::Sempre);
    const int fita = andares.Reservar(100.0f, 30.0f, Vez::Colado);
    CHECK(andares.Onde(fita)->pe == doctest::Approx(38.0f));
    CHECK(andares.Onde(fita)->meio == doctest::Approx(0.0f));   // sozinho na fileira dele
    CHECK(andares.Onde(vetor)->pe == doctest::Approx(68.0f));
    CHECK(andares.Onde(leque)->pe == doctest::Approx(88.0f));

    // Uma figura em volta do aluno nao sai do lugar: todos sobem para depois dela, e so a mais larga conta.
    andares.Livrar(61.0f);
    CHECK(andares.Onde(fita)->pe == doctest::Approx(61.0f));
    CHECK(andares.Topo() == doctest::Approx(137.0f));
    andares.Livrar(50.0f);
    CHECK(andares.Onde(fita)->pe == doctest::Approx(61.0f));
}

TEST_CASE("Andares: o que ficaria longe demais do aluno nao tem lugar, e nao tira o de um menor") {
    Andares andares(38.0f, 90.0f, 170.0f);
    const int fita = andares.Reservar(168.0f, 30.0f, Vez::Colado);
    const int leque = andares.Reservar(80.0f, 26.0f, Vez::SoAoAgir);
    CHECK(andares.Onde(fita));
    CHECK_FALSE(andares.Onde(leque));
    const int bits = andares.Reservar(86.0f, 12.0f, Vez::SoAoAgir);
    REQUIRE(andares.Onde(bits));
    CHECK(andares.Onde(bits)->pe == doctest::Approx(68.0f));
    CHECK(andares.Topo() == doctest::Approx(80.0f));
}

TEST_CASE("Andares: dos lados, um por fileira, com os mais finos perto do aluno") {
    Andares andares(62.0f, 120.0f, 0.0f);
    const int disco = andares.Reservar(28.0f, 47.0f, Vez::Colado);
    const int coluna = andares.Reservar(76.0f, 11.0f, Vez::Sempre);
    const int pesos = andares.Reservar(9.0f, 26.0f, Vez::Sempre);
    REQUIRE(andares.Onde(disco));
    REQUIRE(andares.Onde(coluna));
    CHECK(andares.Onde(coluna)->pe == doctest::Approx(62.0f));
    CHECK(andares.Onde(disco)->pe == doctest::Approx(73.0f));
    // A preferencia continua do disco: quem nao cabe com ele e que fica sem lugar.
    CHECK_FALSE(andares.Onde(pesos));
}

TEST_CASE("Andares: com qualquer mistura de poderes, nenhum desenho cobre outro nem passa do limite") {
    std::mt19937 sorteio(7);   // sempre a mesma mistura
    const auto um = [&sorteio](const int de, const int ate) {
        return static_cast<float>(de + static_cast<int>(sorteio() % static_cast<unsigned>(ate - de + 1)));
    };
    int semLugar = 0;
    for (int mistura = 0; mistura < 300; ++mistura) {
        // Em cima do aluno, em fileiras; e de um lado dele, um por fileira.
        const bool emCima = mistura % 2 == 0;
        Andares andares(emCima ? 38.0f : 34.0f, emCima ? 130.0f : 120.0f, emCima ? 170.0f : 0.0f);
        std::vector<int> quem;
        const int quantos = 1 + mistura % 9;
        for (int k = 0; k < quantos; ++k) {
            quem.push_back(andares.Reservar(um(10, 168), um(8, 50), static_cast<Vez>(k % 5 == 0 ? 0 : 1 + k % 2)));
        }
        if (mistura % 3 == 0) andares.Livrar(um(20, 62));
        for (std::size_t a = 0; a < quem.size(); ++a) {
            const std::optional<Andares::Lugar> l = andares.Onde(quem[a]);
            if (!l) {
                ++semLugar;
                continue;
            }
            CHECK(l->pe >= andares.Comeca());
            CHECK(l->pe + l->altura <= andares.Limite());
            for (std::size_t b = a + 1; b < quem.size(); ++b) {
                const std::optional<Andares::Lugar> m = andares.Onde(quem[b]);
                if (!m) continue;
                const bool aoLado = std::fabs(l->meio - m->meio) + 0.01f >= 0.5f * (l->largura + m->largura) + Andares::kVao;
                const bool acima = l->pe + l->altura <= m->pe + 0.01f || m->pe + m->altura <= l->pe + 0.01f;
                CHECK((aoLado || acima));
            }
        }
    }
    CHECK(semLugar > 0);   // as misturas grandes passaram pelo limite
}

TEST_CASE("Andares: os carimbos do mesmo gasto, um por linha, e nao mais do que cabe perto do aluno") {
    Andares andares(38.0f, 130.0f, 170.0f);
    CHECK(andares.Linhas(0.0f) == 0);
    int a = 0, b = 0, c = 0, d = 0;   // so os enderecos: quem bate cada um
    CHECK(andares.Linha(&a, 10.0f, 0.8f) == 0);
    CHECK(andares.Linha(&b, 10.0f, 0.8f) == 1);
    CHECK(andares.Linha(&c, 10.5f, 0.8f) == 2);
    CHECK_FALSE(andares.Linha(&d, 10.6f, 0.8f));
    // Quem ainda se le e bate de novo fica na linha dele, e nao toma outra.
    CHECK(andares.Linha(&b, 10.7f, 0.8f) == 1);
    // A linha de quem ja sumiu fica livre.
    CHECK(andares.Linha(&d, 11.0f, 0.8f) == 0);
    CHECK(andares.Linha(&b, 11.55f, 0.8f) == 1);

    // O nome da conexao vai acima da linha mais alta que ainda se le, com uma livre no meio ou nao.
    CHECK(andares.Linhas(11.25f) == 3);
    CHECK(andares.Linhas(11.6f) == 2);
    CHECK(andares.Linhas(12.0f) == 2);   // a de baixo ja sumiu, a de cima nao
    CHECK(andares.Linhas(12.4f) == 0);
}

TEST_CASE("Estrelas do bolso: as tres de sempre onde sempre ficaram, e as seis sem nenhuma em cima do aluno") {
    using namespace EstrelasDoBolso;
    const auto em = [](const std::size_t k, const std::size_t cabem) { return Lugar(k, cabem, kDistancia); };
    CHECK((em(0, kDeSempre) - Vector2(45.0f, 0.0f)).Length() < 0.01f);
    CHECK((em(1, kDeSempre) - Vector2(0.0f, 45.0f)).Length() < 0.01f);
    CHECK((em(2, kDeSempre) - Vector2(-45.0f, 0.0f)).Length() < 0.01f);

    for (std::size_t a = 0; a < kMaximo; ++a) {
        CHECK(em(a, kMaximo).y > -0.01f);
        CHECK(em(a, kMaximo).Length() + kRespira + 0.5f * kEscala * kLado <= doctest::Approx(kAte));
        for (std::size_t b = a + 1; b < kMaximo; ++b) CHECK((em(a, kMaximo) - em(b, kMaximo)).Length() > kEscala * kLado);
    }
}

namespace {
    /// O aluno anda 'passos' vezes para o lado, cada vez mais devagar, e 'desenho' diz o que o poder desenha com ele la.
    template <typename Desenho>
    DesenhosPresos Andando(const int passos, const std::vector<DesenhosPresos::Traco>& lugares, Desenho&& desenho) {
        DesenhosPresos presos;
        Vector2 aluno(300.0f, 700.0f);
        for (int k = 0; k <= passos; ++k) {
            presos.Ver(aluno, desenho(aluno), lugares);
            aluno.x += 8.0f - 0.2f * static_cast<float>(k);
        }
        return presos;
    }
}

TEST_CASE("Desenhos presos: o que anda com o aluno fora do lugar e acusado, e o que esta nele nao") {
    using Tracos = std::vector<DesenhosPresos::Traco>;
    const Tracos lugar{{Vector2(-40.0f, -60.0f), Vector2(40.0f, -38.0f)}};
    const auto barra = [](const float acima) {
        return [acima](const Vector2 aluno) {
            return Tracos{{aluno + Vector2(-30.0f, -acima - 10.0f), aluno + Vector2(30.0f, -acima)}};
        };
    };
    const DesenhosPresos dentro = Andando(20, lugar, barra(40.0f));
    CHECK(dentro.Viu());
    CHECK_FALSE(dentro.Fora());

    // Mais em cima que o lugar dele: por cima do vizinho, ou longe do aluno.
    const DesenhosPresos fora = Andando(20, lugar, barra(70.0f));
    REQUIRE(fora.Fora());
    CHECK(fora.Fora()->ate.y == doctest::Approx(-70.0f));
    // E quem nao reservou lugar nenhum.
    CHECK(Andando(20, {}, barra(40.0f)).Fora());
}

TEST_CASE("Desenhos presos: o que esta parado no campo, ou nao fica com o aluno, nao conta") {
    using Tracos = std::vector<DesenhosPresos::Traco>;
    const auto noCampo = [](const Vector2) { return Tracos{{Vector2(320.0f, 500.0f), Vector2(340.0f, 520.0f)}}; };
    CHECK_FALSE(Andando(40, {}, noCampo).Viu());
    // Um tiro que passa mais depressa que ele.
    const auto voando = [](const Vector2 aluno) { return Tracos{{aluno + aluno * 0.5f, aluno + aluno * 0.5f}}; };
    CHECK_FALSE(Andando(40, {}, voando).Viu());
    // Um tiro na mesma velocidade dele, enquanto ele vai reto: e coincidencia. Quando ele muda de passo, se ve.
    DesenhosPresos juntos;
    Vector2 aluno(300.0f, 700.0f), tiro(320.0f, 500.0f);
    for (int k = 0; k < 60; ++k) {
        juntos.Ver(aluno, {{tiro, tiro + Vector2(10.0f, 10.0f)}}, {});
        tiro.x += 5.0f;
        aluno.x += k < 40 ? 5.0f : 2.0f;
    }
    CHECK_FALSE(juntos.Viu());
    // Com o aluno parado nao ha como saber.
    DesenhosPresos parado;
    for (int k = 0; k < 40; ++k) parado.Ver(Vector2(300.0f, 700.0f), {{Vector2(300.0f, 500.0f), Vector2(310.0f, 510.0f)}}, {});
    CHECK_FALSE(parado.Viu());
}

//
// A musica que acompanha a luta: o leitor (Source/Motor/LeitorDaMusica.h), e as partes e o ritmo dela
// (Source/Regras/PartesDaMusica.h).
//

#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <utility>
#include <vector>

#include "../Source/Curso/Aprendizados/Poderes/INF250.h"
#include "../Source/Motor/LeitorDaMusica.h"
#include "../Source/Regras/PartesDaMusica.h"

namespace {
    constexpr int kLados = 2;

    /// Uma musica em que cada amostra diz o lugar dela: 'quadros' instantes de uma onda lenta, que da a volta sem
    /// emenda. O lado direito e o esquerdo ao contrario.
    std::vector<std::int16_t> Onda(const int quadros) {
        std::vector<std::int16_t> som;
        for (int q = 0; q < quadros; ++q) {
            const double v = 20000.0 * std::sin(2.0 * 3.14159265358979 * 40.0 * q / quadros);
            som.push_back(static_cast<std::int16_t>(std::lround(v)));
            som.push_back(static_cast<std::int16_t>(std::lround(-v)));
        }
        return som;
    }

    /// Le 'quadros' instantes, em pedacos de tamanhos diferentes, como a placa de som pede.
    std::vector<std::int16_t> Tocar(LeitorDaMusica& leitor, int quadros) {
        std::vector<std::int16_t> saida;
        const int pedacos[] = {1024, 37, 700, 1024, 1};
        for (int k = 0; quadros > 0; ++k) {
            const int n = std::min(quadros, pedacos[k % 5]);
            std::vector<std::int16_t> pedaco(static_cast<size_t>(n * kLados));
            leitor.Ler(pedaco.data(), n);
            saida.insert(saida.end(), pedaco.begin(), pedaco.end());
            quadros -= n;
        }
        return saida;
    }

    /// Quantas amostras de 'saida', do instante 'desde' em diante, nao sao as da musica a partir de 'ponto'.
    int Diferentes(const std::vector<std::int16_t>& saida, const int desde, const std::vector<std::int16_t>& som,
                   const std::int64_t ponto) {
        int n = 0;
        for (size_t i = static_cast<size_t>(desde * kLados); i < saida.size(); ++i) {
            if (saida[i] != som[(static_cast<size_t>(ponto - desde) * kLados + i) % som.size()]) ++n;
        }
        return n;
    }

    /// O maior degrau entre dois instantes seguidos: um estalo e um degrau grande.
    int MaiorDegrau(const std::vector<std::int16_t>& s) {
        int maior = 0;
        for (size_t i = kLados; i < s.size(); ++i) maior = std::max(maior, std::abs(s[i] - s[i - kLados]));
        return maior;
    }
}

TEST_CASE("LeitorDaMusica: toca a musica como ela e, e da a volta sem emenda") {
    const auto som = Onda(44100);
    LeitorDaMusica leitor(som.data(), 44100, kLados);
    CHECK(Diferentes(Tocar(leitor, 3 * 44100 + 500), 0, som, 0) == 0);
    CHECK(leitor.Onde() == 500);
}

TEST_CASE("LeitorDaMusica: vai para outro ponto sem estalo") {
    const auto som = Onda(44100);
    LeitorDaMusica leitor(som.data(), 44100, kLados);
    auto tudo = Tocar(leitor, 1000);
    // Meia onda adiante: o lugar novo e o oposto do velho.
    leitor.IrPara(30551);
    const auto depois = Tocar(leitor, 5000);
    tudo.insert(tudo.end(), depois.begin(), depois.end());
    CHECK(Diferentes(depois, LeitorDaMusica::kPassagem, som, 30551 + LeitorDaMusica::kPassagem) == 0);
    CHECK(leitor.Onde() == 35551);
    CHECK(MaiorDegrau(tudo) < 2 * MaiorDegrau(som));
}

TEST_CASE("LeitorDaMusica: no ritmo zero ela para sem estalo, e volta de onde o relogio parou") {
    const auto som = Onda(441000);
    LeitorDaMusica leitor(som.data(), 441000, kLados);
    auto tudo = Tocar(leitor, 20000);
    leitor.Ritmo(0.0);
    const auto parada = Tocar(leitor, 100000);
    leitor.Ritmo(1.0);
    const auto depois = Tocar(leitor, 50000);

    // Parada, e silencio.
    const auto quieto = parada.begin() + LeitorDaMusica::kFreio * kLados;
    CHECK(std::all_of(quieto, parada.end(), [](const std::int16_t v) { return v == 0; }));
    // O que andou foi so o tempo em que ela nao estava parada.
    const auto andou = leitor.Onde();
    CHECK(andou >= 70000 - 1);
    CHECK(andou <= 70000 + 1);
    // De volta ao ritmo, e a musica de sempre, amostra por amostra.
    const int desde = 50000 - 20000;
    CHECK(Diferentes(depois, desde, som, andou - 20000) == 0);

    tudo.insert(tudo.end(), parada.begin(), parada.end());
    tudo.insert(tudo.end(), depois.begin(), depois.end());
    CHECK(MaiorDegrau(tudo) <= 2 * MaiorDegrau(som));
}

TEST_CASE("LeitorDaMusica: na camera lenta ela anda o que o ritmo pede, e ainda se ouve") {
    const auto som = Onda(441000);
    LeitorDaMusica leitor(som.data(), 441000, kLados);
    auto tudo = Tocar(leitor, 20000);
    leitor.Ritmo(0.25);
    const auto lenta = Tocar(leitor, 100000);
    leitor.Ritmo(1.0);
    const auto depois = Tocar(leitor, 50000);

    CHECK(leitor.Onde() == doctest::Approx(20000 + 25000 + 50000).epsilon(0.0001));
    // Dois tercos do volume, no maximo, e um terco no minimo: a parada e que se cala.
    const int pico = *std::max_element(lenta.begin() + LeitorDaMusica::kFreio * kLados, lenta.end());
    CHECK(pico > 20000 / 3);
    CHECK(pico < 20000 * 2 / 3);

    tudo.insert(tudo.end(), lenta.begin(), lenta.end());
    tudo.insert(tudo.end(), depois.begin(), depois.end());
    CHECK(MaiorDegrau(tudo) <= 2 * MaiorDegrau(som));
}

TEST_CASE("RitmoDaMusica: com o relogio andando, o ritmo e o dela, exato") {
    RitmoDaMusica ritmo;
    // Quadros que nao duram todos o mesmo, como os de verdade.
    for (int k = 0; k < 200; ++k) CHECK(ritmo.Andar(0.0163f + 0.0007f * static_cast<float>(k % 5), false) == 1.0);
}

TEST_CASE("RitmoDaMusica: a parada a para, e a camera lenta a deixa lenta por igual") {
    constexpr float kQuadro = 1.0f / 60.0f;
    RitmoDaMusica ritmo;
    double relogio = 0.0, musica = 0.0;   // o que cada um andou (s)
    float agora = 0.0f;
    double ultimo = 1.0;
    const auto passar = [&](const float segundos, const auto& parado) {
        double menor = 1.0, maior = 0.0;
        for (float t = 0.0f; t < segundos; t += kQuadro, agora += kQuadro) {
            const bool para = parado(agora);
            ultimo = ritmo.Andar(kQuadro, para);
            relogio += para ? 0.0 : kQuadro;
            musica += ultimo * kQuadro;
            // Depois da passagem de um ritmo para o outro.
            if (t < RitmoDaMusica::kInstante) continue;
            menor = std::min(menor, ultimo);
            maior = std::max(maior, ultimo);
        }
        return std::pair{menor, maior};
    };
    const auto anda = [](float) { return false; };

    passar(1.0f, anda);
    // O hlt.
    const auto [menorNoHlt, maiorNoHlt] = passar(1.5f, [](float) { return true; });
    CHECK(maiorNoHlt == 0.0);
    CHECK(menorNoHlt == 0.0);
    passar(1.0f, anda);
    CHECK(ultimo == 1.0);
    // O overclock: o professor so anda um quadro de cada quatro.
    using namespace Aprendizados::Overclock;
    const auto [menorNoTurbo, maiorNoTurbo] = passar(kTurbo, [](const float t) { return !ProfessorAnda(t); });
    CHECK(menorNoTurbo > 0.10);
    CHECK(maiorNoTurbo < 0.40);
    passar(1.0f, anda);
    CHECK(ultimo == 1.0);
    // E as duas acabam juntas.
    CHECK(relogio < 4.0);
    CHECK(musica == doctest::Approx(relogio).epsilon(0.005));
}

TEST_CASE("PartesDaMusica: no lugar, a troca de fase nao mexe na musica") {
    PartesDaMusica partes;
    // As fases da INF 216. A luta passa uns milesimos do ponto a cada fase.
    CHECK_FALSE(partes.Entrar(26.5, 0.0));
    CHECK_FALSE(partes.Entrar(22.0, 26.52));
    CHECK_FALSE(partes.Entrar(40.0, 48.46));
    CHECK_FALSE(partes.Entrar(22.0, 88.55));
}

TEST_CASE("PartesDaMusica: a musica que se separou da luta vai para o comeco da parte") {
    PartesDaMusica partes;
    CHECK_FALSE(partes.Entrar(30.0, 0.0));
    // Um engasgo de meio segundo na primeira fase: a musica ja entrou na segunda parte.
    const auto adiantada = partes.Entrar(30.0, 30.5);
    REQUIRE(adiantada);
    CHECK(*adiantada == doctest::Approx(30.0));
    // Corrigida, ela segue: a terceira esta no lugar.
    CHECK_FALSE(partes.Entrar(30.0, 60.01));
    // E a que ficou para tras tambem.
    const auto atrasada = partes.Entrar(30.0, 89.0);
    REQUIRE(atrasada);
    CHECK(*atrasada == doctest::Approx(90.0));
}

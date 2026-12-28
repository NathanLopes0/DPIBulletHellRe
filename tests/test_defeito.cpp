//
// O desenho com defeito das copias da Fase Final (Defeito.h).
//

#include "doctest.h"

#include <cmath>
#include <set>
#include <string>
#include <vector>

#include "../Source/Interface/Defeito.h"

using namespace Defeito;

TEST_CASE("Defeito: a mesma semente da sempre o mesmo, e outra copia ou outro instante, outro") {
    CHECK(Semente(3, 1.0f) == Semente(3, 1.0f + 0.4f / kPorSegundo));
    CHECK(Semente(3, 1.0f) != Semente(3, 1.0f + 1.1f / kPorSegundo));
    CHECK(Semente(3, 1.0f) != Semente(4, 1.0f));
    std::set<std::string> vistos;
    for (int k = 0; k < 30; ++k) {
        CHECK(Corromper("processarEntrada();", 0.5f, Semente(k, 2.0f)) == Corromper("processarEntrada();", 0.5f, Semente(k, 2.0f)));
        vistos.insert(Corromper("processarEntrada();", 0.5f, Semente(k, 2.0f)));
    }
    CHECK(vistos.size() > 25);
}

TEST_CASE("Defeito: as faixas cobrem o desenho todo, sem buraco, e a do meio quase nao sai do lugar") {
    bool algumaFora = false, algumaCor = false;
    for (std::uint32_t semente = 0; semente < 400; ++semente) {
        for (const float forca : {0.0f, 0.3f, 1.0f, 4.0f}) {
            CAPTURE(semente);
            CAPTURE(forca);
            const std::vector<Faixa> faixas = Faixas(forca, semente);
            REQUIRE_FALSE(faixas.empty());
            CHECK(faixas.front().de == doctest::Approx(0.0f));
            CHECK(faixas.back().ate == doctest::Approx(1.0f));
            for (std::size_t k = 0; k < faixas.size(); ++k) {
                const Faixa& f = faixas[k];
                CHECK(f.ate - f.de >= 0.07f);
                if (k > 0) CHECK(f.de == doctest::Approx(faixas[k - 1].ate));
                CHECK(std::fabs(f.fora) <= kMaximoDeFora);
                // O corpo que machuca fica no meio: ali o desenho tem de estar onde ele esta.
                if (f.de <= 0.5f && f.ate >= 0.5f) CHECK(std::fabs(f.fora) <= kForaNoMeio + (kMaximoDeFora - kForaNoMeio) * 0.3f);
                if (forca == 0.0f) {
                    CHECK(f.fora == doctest::Approx(0.0f));
                    CHECK(f.cor == Faixa::Cor::Desenho);
                }
                algumaFora |= std::fabs(f.fora) > 0.15f;
                algumaCor |= f.cor != Faixa::Cor::Desenho;
            }
        }
    }
    CHECK(algumaFora);
    CHECK(algumaCor);
}

TEST_CASE("Defeito: quanto mais forca, mais as cores se separam e mais pedacos perdem a textura") {
    std::size_t pouca = 0, muita = 0;
    for (std::uint32_t semente = 0; semente < 300; ++semente) {
        CHECK(Separacao(0.2f, semente) < Separacao(1.0f, semente));
        CHECK(Separacao(1.0f, semente) < 0.2f);
        pouca += Buracos(0.0f, semente).size();
        muita += Buracos(1.0f, semente).size();
        for (const SemTextura& b : Buracos(1.0f, semente)) {
            CHECK((b.x >= 0.0f && b.x <= 1.0f));
            CHECK((b.y >= 0.0f && b.y <= 1.0f));
            CHECK((b.lado > 0.05f && b.lado < 0.3f));
        }
    }
    CHECK(muita > 3 * pouca);
}

TEST_CASE("Defeito: a copia falha sozinha de vez em quando, e nao junto com as outras") {
    int falhando = 0, juntas = 0, vezes = 0;
    for (float relogio = 0.1f; relogio < 60.0f; relogio += 0.2f) {
        const float um = Tique(1, relogio), outra = Tique(2, relogio);
        CHECK((um == doctest::Approx(0.0f) || (um >= 0.5f && um <= 1.0f)));
        falhando += um > 0.0f ? 1 : 0;
        juntas += um > 0.0f && outra > 0.0f ? 1 : 0;
        ++vezes;
    }
    CHECK(falhando > vezes / 10);
    CHECK(falhando < vezes / 3);
    CHECK(juntas < falhando / 2);
}

TEST_CASE("Defeito: o texto corrompido tem as mesmas letras de comprimento, com acento e tudo") {
    const auto letras = [](const std::string& t) {
        int n = 0;
        for (const char c : t) n += (static_cast<unsigned char>(c) & 0xC0u) != 0x80u ? 1 : 0;
        return n;
    };
    const std::string texto = "indução em árvore";
    for (std::uint32_t semente = 0; semente < 200; ++semente) {
        CAPTURE(semente);
        CHECK(Corromper(texto, 0.0f, semente) == texto);
        CHECK(letras(Corromper(texto, 0.5f, semente)) == letras(texto));
        const std::string tudo = Corromper(texto, 1.0f, semente);
        CHECK(tudo.size() == static_cast<std::size_t>(letras(texto)));
        CHECK(tudo.find("ind") == std::string::npos);
        // Os espacos ficam: ainda se ve que sao palavras.
        CHECK(tudo[7] == ' ');
        CHECK(tudo[10] == ' ');
    }
    CHECK(Corromper("", 1.0f, 3).empty());
}

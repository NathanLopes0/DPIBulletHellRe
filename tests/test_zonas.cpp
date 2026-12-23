//
// As zonas da arena do Modo Semestre (requisitos-semestre.md, secao 5.4): o que toda zona cumpre, a
// geometria de cada materia e como o piloto da simulacao as ve.
//

#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <string>
#include <vector>

#include "../Source/Curso/Agravantes/Zonas.h"
#include "../Source/Interface/Devolutiva.h"
#include "../Source/Simulacao/Simulacao.h"

namespace {

    using Agravantes::Id;
    using Agravantes::Zona;
    namespace Z = Agravantes::Zonas;

    constexpr Id kTodos[] = {Id::MapaDeCalor, Id::Overfitting, Id::Deadlock,   Id::Paginacao, Id::Convolucao,
                             Id::LacoInfinito, Id::Vazamento,  Id::Mutacao,    Id::ScopeCreep, Id::Recursao,
                             Id::Fita,         Id::PopUp,      Id::Barramento};
    constexpr int kVezes = 8;

    /// Onde o centro do aluno pode ir, no campo de verdade (1200 x 746, menos um desenho de cada lado), numa
    /// grade de kPasso px.
    constexpr float kLargura = 1200.0f;
    constexpr float kAltura = 746.0f;
    constexpr float kBorda = 64.0f;
    constexpr float kPasso = 20.0f;
    const int kColunas = static_cast<int>((kLargura - 2.0f * kBorda) / kPasso) + 1;
    const int kLinhas = static_cast<int>((kAltura - 2.0f * kBorda) / kPasso) + 1;

    Vector2 Lugar(const int coluna, const int linha) {
        return Vector2((kBorda + kPasso * static_cast<float>(coluna)) / kLargura,
                       (kBorda + kPasso * static_cast<float>(linha)) / kAltura);
    }

    /// Os lugares em que uma zona que vale aos 't' s da vez machuca.
    std::vector<bool> Machuca(const std::vector<Zona>& zonas, const float t) {
        std::vector<bool> machuca(static_cast<std::size_t>(kColunas * kLinhas), false);
        for (const Zona& z : zonas) {
            if (!z.Valendo(t)) continue;
            for (int l = 0; l < kLinhas; ++l) {
                for (int c = 0; c < kColunas; ++c) {
                    if (z.Contem(Lugar(c, l))) machuca[static_cast<std::size_t>(l * kColunas + c)] = true;
                }
            }
        }
        return machuca;
    }

    /// De quantos lugares, aos 'desde' s da vez, nao ha como escapar de tudo andando a 'rapidez' px/s: do fim
    /// para o comeco, um lugar escapa se nao machuca agora e ha um vizinho dele que escapa no passo seguinte.
    int SemSaida(const std::vector<Zona>& zonas, const float desde, const float rapidez) {
        float fim = 0.0f;
        for (const Zona& z : zonas) fim = std::max(fim, z.some);
        const float dt = kPasso / rapidez;
        std::vector<bool> escapa(static_cast<std::size_t>(kColunas * kLinhas), true);
        for (float t = desde + dt * std::ceil((fim - desde) / dt); t >= desde - 1e-3f; t -= dt) {
            // O passo inteiro: a zona que comeca ou acaba no meio dele conta.
            const std::vector<bool> agora = Machuca(zonas, t);
            const std::vector<bool> meio = Machuca(zonas, t + 0.5f * dt);
            std::vector<bool> antes(escapa.size(), false);
            for (int l = 0; l < kLinhas; ++l) {
                for (int c = 0; c < kColunas; ++c) {
                    const auto aqui = static_cast<std::size_t>(l * kColunas + c);
                    if (agora[aqui] || meio[aqui]) continue;
                    // So os quatro lados: na diagonal ele andaria mais que o passo.
                    for (const auto& [dc, dl] : {std::pair{0, 0}, std::pair{1, 0}, std::pair{-1, 0}, std::pair{0, 1}, std::pair{0, -1}}) {
                        const int vc = c + dc;
                        const int vl = l + dl;
                        if (vc < 0 || vc >= kColunas || vl < 0 || vl >= kLinhas) continue;
                        if (escapa[static_cast<std::size_t>(vl * kColunas + vc)]) {
                            antes[aqui] = true;
                            break;
                        }
                    }
                }
            }
            escapa = std::move(antes);
        }
        return static_cast<int>(std::count(escapa.begin(), escapa.end(), false));
    }
}

TEST_CASE("Zonas: toda zona avisa a tempo, deixa campo livre e acaba antes da vez seguinte") {
    int comZona = 0;
    for (const Id id : kTodos) {
        for (int nivel = 1; nivel <= 3; ++nivel) {
            const float periodo = Z::Periodo(id);
            if (periodo <= 0.0f) {
                CHECK(Z::DaVez(id, nivel, 0).empty());
                continue;
            }
            ++comZona;
            CHECK_FALSE(Z::Nome(id).empty());
            CHECK(Z::Nome(id).size() <= 16u);
            for (int vez = 0; vez < kVezes; ++vez) {
                CAPTURE(Z::Nome(id));
                CAPTURE(nivel);
                CAPTURE(vez);
                const std::vector<Zona> zonas = Z::DaVez(id, nivel, vez);
                REQUIRE_FALSE(zonas.empty());
                for (const Zona& z : zonas) {
                    CHECK(z.avisa >= 0.0f);
                    CHECK(z.vale - z.avisa >= Z::kAviso - 1e-4f);
                    CHECK(z.some > z.vale);
                    CHECK(z.some <= periodo + 1e-4f);
                    REQUIRE_FALSE(z.caixas.empty());
                    for (const Agravantes::Caixa& c : z.caixas) {
                        CHECK(c.x0 >= -1e-4f);
                        CHECK(c.y0 >= -1e-4f);
                        CHECK(c.x1 <= 1.0f + 1e-4f);
                        CHECK(c.y1 <= 1.0f + 1e-4f);
                        CHECK(c.x0 < c.x1);
                        CHECK(c.y0 < c.y1);
                    }
                }
                // As que valem juntas, a cada decimo de segundo.
                float menosLivre = 1.0f;
                for (float t = 0.0f; t < periodo; t += 0.1f) {
                    const std::vector<bool> machuca = Machuca(zonas, t);
                    const auto livres = static_cast<float>(std::count(machuca.begin(), machuca.end(), false));
                    menosLivre = std::min(menosLivre, livres / static_cast<float>(machuca.size()));
                }
                CHECK(menosLivre >= Z::kLivre);
            }
        }
    }
    CHECK(comZona > 0);
}

TEST_CASE("Zonas: de qualquer lugar do campo ha tempo de sair") {
    // Reagindo em 0,4 s e andando a 200 px/s: dois tercos da rapidez do aluno (Player::kVelocidade), e so
    // para os lados, para cima e para baixo. A folga e para os tiros no caminho.
    constexpr float kReage = 0.4f;
    constexpr float kAnda = 200.0f;
    for (const Id id : kTodos) {
        for (int nivel = 1; nivel <= 3; ++nivel) {
            if (Z::Periodo(id) <= 0.0f) continue;
            for (int vez = 0; vez < kVezes; ++vez) {
                CAPTURE(Z::Nome(id));
                CAPTURE(nivel);
                CAPTURE(vez);
                CHECK(SemSaida(Z::DaVez(id, nivel, vez), kReage, kAnda) == 0);
            }
        }
    }
    // E a conta acusa a que nao da: o campo inteiro menos um canto, com pouco aviso.
    Zona injusta;
    injusta.caixas = {{0.0f, 0.0f, 0.8f, 1.0f}};
    injusta.vale = 1.2f;
    injusta.some = 2.0f;
    CHECK(SemSaida({injusta}, kReage, kAnda) > 0);
}

TEST_CASE("Zonas: a pagina que saiu da memoria") {
    CHECK(Z::Nome(Id::Paginacao) == "page fault");
    // Uma no nivel 1; no 2 e no 3, duas, e a segunda avisa quando a primeira comeca a valer.
    CHECK(Z::DaVez(Id::Paginacao, 1, 0).size() == 1u);
    for (const int nivel : {2, 3}) {
        std::set<float> paginas;
        for (int vez = 0; vez < 4; ++vez) {
            const std::vector<Zona> zonas = Z::DaVez(Id::Paginacao, nivel, vez);
            REQUIRE(zonas.size() == 2u);
            CHECK(zonas[1].avisa == doctest::Approx(zonas[0].vale));
            // Nunca a mesma, nem a vizinha: o aluno que saiu de uma nao cai na outra.
            CHECK(std::fabs(zonas[0].caixas[0].x0 - zonas[1].caixas[0].x0) == doctest::Approx(0.5f));
            paginas.insert(zonas[0].caixas[0].x0);
        }
        CHECK(paginas.size() == 4u);
    }
}

TEST_CASE("Zonas: a zona vale de quando acaba o aviso ate sumir, e so dentro dela") {
    const Zona z = Z::DaVez(Id::Paginacao, 1, 1).front();   // a segunda coluna
    CHECK(z.Contem(Vector2(0.3f, 0.5f)));
    CHECK_FALSE(z.Contem(Vector2(0.2f, 0.5f)));
    CHECK(z.Avisando(z.avisa));
    CHECK_FALSE(z.Valendo(z.vale - 0.01f));
    CHECK(z.Valendo(z.vale));
    CHECK_FALSE(z.Avisando(z.vale));
    CHECK_FALSE(z.Valendo(z.some));
}

TEST_CASE("Zonas: o piloto que desvia sai da que vai valer, e nao entra na que vale") {
    using Simulacao::ZonaVista;
    const Simulacao::Faixa campo{16.0f, 220.0f, 1184.0f, 730.0f};
    const std::vector<Simulacao::Ameaca> semTiros;
    // Sem zona a vista, o alvo e o dele.
    auto d = Simulacao::ForaDasZonas(500.0f, 600.0f, 800.0f, 600.0f, 300.0f, {}, campo);
    CHECK(d.x == doctest::Approx(800.0f));
    CHECK_FALSE(d.fugindo);
    // Dentro da coluna de 300 a 600, que vale daqui a 0,8 s: sai pelo lado mais perto, e sobra tempo.
    const std::vector<ZonaVista> avisando{{300.0f, 0.0f, 600.0f, 746.0f, 0.8f, 2.2f}};
    d = Simulacao::ForaDasZonas(560.0f, 600.0f, 450.0f, 600.0f, 300.0f, avisando, campo);
    CHECK(d.fugindo);
    CHECK(d.x > 600.0f);
    CHECK(d.x < 700.0f);
    CHECK(d.folga > 0.4f);
    // Sobrando tempo, ele ainda vai ao alvo; perto de valer, sai.
    CHECK(Simulacao::Desviar(560.0f, 600.0f, 6.0f, 300.0f, semTiros, 450.0f, 600.0f, campo, {}, avisando).dx == -1);
    const std::vector<ZonaVista> perto{{300.0f, 0.0f, 600.0f, 746.0f, 0.5f, 1.9f}};
    CHECK(Simulacao::Desviar(560.0f, 600.0f, 6.0f, 300.0f, semTiros, 450.0f, 600.0f, campo, {}, perto).dx == 1);
    // Fora dela, com o alvo dentro: espera do lado de fora, no lugar mais perto do alvo.
    d = Simulacao::ForaDasZonas(640.0f, 600.0f, 500.0f, 600.0f, 300.0f, avisando, campo);
    CHECK_FALSE(d.fugindo);
    CHECK(d.x > 600.0f);
    CHECK(d.x < 680.0f);
    // Com ela valendo no meio do caminho, ele nao a atravessa: encostado nela, nao anda para dentro.
    const std::vector<ZonaVista> valendo{{300.0f, 0.0f, 600.0f, 746.0f, 0.0f, 1.0f}};
    CHECK(Simulacao::Desviar(615.0f, 600.0f, 6.0f, 300.0f, semTiros, 100.0f, 600.0f, campo, {}, valendo).dx >= 0);
    CHECK(Simulacao::Desviar(615.0f, 600.0f, 6.0f, 300.0f, semTiros, 100.0f, 600.0f, campo, {}).dx == -1);
}

TEST_CASE("Zonas: a devolutiva diz o nome da zona") {
    CHECK(Devolutiva::NomeDaCausa(Devolutiva::kEsbarrao) == "encostar");
    CHECK(Devolutiva::NomeDaCausa(Devolutiva::kZona + "page fault") == "page fault");
}

//
// As zonas da arena do Modo Semestre (requisitos-semestre.md, secao 5.4): o que toda zona cumpre, a
// geometria de cada materia e como o piloto da simulacao as ve.
//

#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <set>
#include <string>
#include <utility>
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
                             Id::Fita,         Id::PopUp,      Id::Barramento, Id::PlanoDeCorte};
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
    /// Os lugares dentro das 'velhas' nao contam: quem estava la ja teve o aviso delas.
    int SemSaida(const std::vector<Zona>& zonas, const float desde, const float rapidez, const std::vector<Zona>& velhas = {}) {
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
        int presos = 0;
        for (int l = 0; l < kLinhas; ++l) {
            for (int c = 0; c < kColunas; ++c) {
                if (escapa[static_cast<std::size_t>(l * kColunas + c)]) continue;
                const Vector2 aqui = Lugar(c, l);
                if (std::none_of(velhas.begin(), velhas.end(), [&](const Zona& z) { return z.Contem(aqui); })) ++presos;
            }
        }
        return presos;
    }

    /// O mesmo a cada aviso da vez, para quem reage a ele em 'reage' s e nao sabe dos que vem depois.
    int SemSaidaEmAlgumAviso(const std::vector<Zona>& zonas, const float reage, const float rapidez) {
        int pior = 0;
        for (const Zona& z : zonas) {
            std::vector<Zona> vistas;
            std::vector<Zona> velhas;
            for (const Zona& outra : zonas) {
                if (outra.avisa <= z.avisa) vistas.push_back(outra);
                if (outra.avisa < z.avisa) velhas.push_back(outra);
            }
            pior = std::max(pior, SemSaida(vistas, z.avisa + reage, rapidez, velhas));
        }
        return pior;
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
                const std::vector<Zona> zonas = Z::DaVez(id, nivel, vez);
                // Quem ja sabe a vez inteira, de qualquer lugar; e quem so sabe o que ja avisou.
                CHECK(SemSaida(zonas, kReage, kAnda) == 0);
                CHECK(SemSaidaEmAlgumAviso(zonas, kReage, kAnda) == 0);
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

TEST_CASE("Zonas: a coleta libera os blocos com mais lixo, nunca dois lado a lado") {
    namespace V = Agravantes::Vazamento;
    for (int nivel = 1; nivel <= 3; ++nivel) {
        for (int qual = 0; qual < V::kColetas; ++qual) {
            const Zona z = V::Coleta(nivel, qual).front();
            CHECK(z.caixas.size() == static_cast<std::size_t>(nivel) + 1u);
            for (const auto& a : z.caixas) {
                for (const auto& b : z.caixas) {
                    const bool vizinhos = a.y0 == b.y0 && std::fabs(a.x1 - b.x0) < 0.01f;
                    CHECK_FALSE(vizinhos);
                }
            }
        }
    }
    // Sem lixo, uma por vez, em rodizio.
    for (int vez = 0; vez < 2 * V::kColetas; ++vez) CHECK(V::MaisLixo(2, {}, vez) == vez % V::kColetas);
    // O lixo do canto de baixo, a esquerda, chama a coleta de la - e o que foi derrubado nao chama.
    const std::vector<Vector2> canto(4, Vector2(0.1f, 0.9f));
    for (int vez = 0; vez < V::kColetas; ++vez) {
        CHECK(V::Coleta(2, V::MaisLixo(2, canto, vez)).front().Contem(canto.front()));
    }
    std::vector<Vector2> espalhado{Vector2(0.4f, 0.9f), Vector2(0.45f, 0.8f), Vector2(0.9f, 0.9f), Vector2(0.1f, 0.1f)};
    const Zona melhor = V::Coleta(2, V::MaisLixo(2, espalhado, 0)).front();
    CHECK(std::count_if(espalhado.begin(), espalhado.end(), [&](const Vector2 p) { return melhor.Contem(p); }) == 4);
}

TEST_CASE("Zonas: o elemento do laco fecha a linha i e a coluna j, e os dois lacos passam pela matriz toda") {
    namespace L = Agravantes::LacoInfinito;
    std::set<std::pair<int, int>> visitados;
    for (int vez = 0; vez < L::kLinhas * L::kColunas; ++vez) {
        const int i = L::LinhaDaVez(vez);
        const int j = L::ColunaDaVez(vez);
        visitados.insert({i, j});
        const Zona z = L::Elemento(2, vez).front();
        CHECK(z.rotulo == "m[" + std::to_string(i) + "][" + std::to_string(j) + "]");
        for (int l = 0; l < L::kLinhas; ++l) {
            for (int c = 0; c < L::kColunas; ++c) {
                const Vector2 meio((static_cast<float>(c) + 0.5f) / static_cast<float>(L::kColunas),
                                   (static_cast<float>(l) + 0.5f) / static_cast<float>(L::kLinhas));
                CHECK(z.Contem(meio) == (l == i || c == j));
            }
        }
    }
    CHECK(visitados.size() == static_cast<std::size_t>(L::kLinhas * L::kColunas));
}

TEST_CASE("Zonas: nas regioes criticas entra uma thread de cada vez, com tempo de trocar") {
    namespace D = Agravantes::Deadlock;
    for (int nivel = 2; nivel <= 3; ++nivel) {
        for (int vez = 0; vez < 4; ++vez) {
            const std::vector<Zona> zonas = Z::DaVez(Id::Deadlock, nivel, vez);
            REQUIRE(zonas.size() == 2u);
            // A segunda so entra depois de a primeira sair, com a folga da troca.
            CHECK(zonas[1].vale - zonas[0].some == doctest::Approx(D::kTroca));
            // As duas juntas cobrem o campo, e nenhum lugar e das duas.
            for (int r = 0; r < D::kRegioes; ++r) {
                const Vector2 meio((static_cast<float>(r) + 0.5f) / static_cast<float>(D::kRegioes), 0.5f);
                CHECK(zonas[0].Contem(meio) != zonas[1].Contem(meio));
            }
            // Quem entra primeiro alterna.
            CHECK(zonas[0].Contem(Vector2(0.1f, 0.5f)) == (vez % 2 == 0));
        }
    }
}

TEST_CASE("Zonas: o mapa de calor fecha onde o aluno ficou, e nada antes de ele esquentar") {
    namespace M = Agravantes::MapaDeCalor;
    M::Mapa mapa;
    CHECK(M::OndeFica(2, mapa).empty());
    // Ele passa o tempo numa celula, e atravessa outra correndo.
    mapa.Aquecer(2, 5, 3.0f);
    mapa.Aquecer(3, 5, 0.2f);
    const Zona z = M::OndeFica(2, mapa).front();
    CHECK(z.caixas.size() == 1u);
    CHECK(z.Contem(Vector2(2.5f / 8.0f, 5.5f / 6.0f)));
    CHECK_FALSE(z.Contem(Vector2(3.5f / 8.0f, 5.5f / 6.0f)));
    // Andando pelo campo todo por um minuto, seja como for, da para sair das celulas que ele fecha.
    for (int semente = 1; semente <= 24; ++semente) {
        M::Mapa andado;
        float x = 0.5f;
        float y = 0.8f;
        unsigned sorteio = static_cast<unsigned>(semente) * 2654435761u;
        for (int k = 0; k < 240; ++k) {
            sorteio = sorteio * 1664525u + 1013904223u;
            x = std::clamp(x + (static_cast<float>(sorteio >> 24) / 255.0f - 0.5f) * 0.1f * static_cast<float>(semente % 4 + 1), 0.06f, 0.94f);
            y = std::clamp(y + (static_cast<float>((sorteio >> 16) & 255u) / 255.0f - 0.5f) * 0.1f, 0.09f, 0.91f);
            const auto [c, l] = M::Celula(Vector2(x, y), Vector2(0.0f, 0.0f), Vector2(1.0f, 1.0f));
            andado.Aquecer(c, l, 0.25f);
        }
        CAPTURE(semente);
        const std::vector<Zona> zonas = M::OndeFica(3, andado);
        REQUIRE_FALSE(zonas.empty());
        CHECK(zonas.front().caixas.size() <= M::Celulas(3));
        CHECK(SemSaida(zonas, 0.4f, 200.0f) == 0);
    }
}

TEST_CASE("Zonas: na validacao cruzada cada dobra e o teste uma vez so, uma de cada vez") {
    namespace O = Agravantes::Overfitting;
    for (int vez = 0; vez < O::kDobras; ++vez) {
        const std::vector<Zona> zonas = Z::DaVez(Id::Overfitting, 3, vez);
        REQUIRE(zonas.size() == static_cast<std::size_t>(O::kDobras));
        std::set<int> dobras;
        for (int k = 0; k < O::kDobras; ++k) {
            const int dobra = O::DobraDeTeste(vez, k);
            dobras.insert(dobra);
            CHECK(zonas[static_cast<std::size_t>(k)].Contem(Vector2((static_cast<float>(dobra) + 0.5f) / 5.0f, 0.5f)));
            if (k == 0) continue;
            // A anterior ja acabou, e nao e a vizinha.
            CHECK(zonas[static_cast<std::size_t>(k)].vale > zonas[static_cast<std::size_t>(k) - 1u].some);
            CHECK(std::abs(dobra - O::DobraDeTeste(vez, k - 1)) > 1);
        }
        CHECK(dobras.size() == static_cast<std::size_t>(O::kDobras));
    }
}

TEST_CASE("Zonas: o escopo so cresce, e volta todo de uma vez") {
    for (int vez = 0; vez < 3; ++vez) {
        const std::vector<Zona> zonas = Z::DaVez(Id::ScopeCreep, 2, vez);
        REQUIRE(zonas.size() == 3u);
        for (std::size_t k = 1; k < zonas.size(); ++k) {
            // Cada passo encosta no anterior, e o que fechou fica ate o fim de todos.
            CHECK(zonas[k].some == doctest::Approx(zonas[0].some));
            CHECK(zonas[k].avisa == doctest::Approx(zonas[k - 1].vale));
            const auto& antes = zonas[k - 1].caixas.front();
            const auto& agora = zonas[k].caixas.front();
            CHECK((agora.x0 == doctest::Approx(antes.x1) || agora.x1 == doctest::Approx(antes.x0)));
        }
        // Do lado que nao fecha, sobra a parede; dos dois lados, sobra o meio.
        const auto fecha = [&](const float x) { return std::any_of(zonas.begin(), zonas.end(), [x](const Zona& z) { return z.Contem(Vector2(x, 0.5f)); }); };
        CHECK(fecha(0.05f) == (vez != 2));
        CHECK(fecha(0.95f) == (vez != 1));
        CHECK(fecha(0.5f) == (vez != 0));
    }
}

TEST_CASE("Zonas: o kernel varre as duas linhas em ordem, uma janela de cada vez, e da para passar por tras") {
    namespace C = Agravantes::Convolucao;
    for (int vez = 0; vez < 4; ++vez) {
        const std::vector<Zona> zonas = Z::DaVez(Id::Convolucao, 3, vez);
        REQUIRE(zonas.size() == 2u * static_cast<std::size_t>(C::kJanelas));
        std::set<std::pair<float, float>> lugares;
        for (std::size_t k = 0; k < zonas.size(); ++k) {
            const auto& c = zonas[k].caixas.front();
            lugares.insert({c.x0, c.y0});
            if (k % static_cast<std::size_t>(C::kJanelas) == 0) continue;
            // Na linha, a seguinte e a do lado, e entra depois de a anterior sair.
            CHECK(std::fabs(c.x0 - zonas[k - 1].caixas.front().x0) == doctest::Approx(1.0f / static_cast<float>(C::kJanelas)));
            CHECK(c.y0 == zonas[k - 1].caixas.front().y0);
            CHECK(zonas[k].vale > zonas[k - 1].some);
        }
        CHECK(lugares.size() == zonas.size());
    }
}

TEST_CASE("Zonas: quem acompanha o nicho de uma geracao para a outra nao sai dele") {
    namespace M = Agravantes::Mutacao;
    for (int vez = 0; vez < 2; ++vez) {
        const std::vector<Zona> zonas = Z::DaVez(Id::Mutacao, 3, vez);
        REQUIRE(zonas.size() == static_cast<std::size_t>(M::kGeracoes));
        for (int g = 0; g < M::kGeracoes; ++g) {
            const Zona& z = zonas[static_cast<std::size_t>(g)];
            for (int n = 0; n < M::kNichos; ++n) {
                const float meio = M::MeioDoNicho(vez, g, n);
                CHECK_FALSE(z.Contem(Vector2(meio, 0.5f)));
                CHECK_FALSE(z.Contem(Vector2(meio + 0.49f * M::LarguraDoNicho(g), 0.9f)));
                CHECK(z.Contem(Vector2(meio + 0.51f * M::LarguraDoNicho(g), 0.1f)));
                if (g == 0) continue;
                // O nicho anda menos que a metade dele, e estreita.
                CHECK(std::fabs(meio - M::MeioDoNicho(vez, g - 1, n)) < 0.5f * M::LarguraDoNicho(g - 1));
                CHECK(M::LarguraDoNicho(g) < M::LarguraDoNicho(g - 1));
            }
        }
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

TEST_CASE("Zonas: o piloto espera na beira da que acaba antes de a dele valer") {
    using Simulacao::ZonaVista;
    const Simulacao::Faixa campo{64.0f, 220.0f, 1136.0f, 682.0f};
    // Ele esta na segunda de quatro colunas. As pares valem agora; as impares, depois: o campo inteiro fechado.
    const auto regioes = [](const float some, const float vale) {
        return std::vector<ZonaVista>{{0.0f, 0.0f, 300.0f, 746.0f, 0.0f, some},   {600.0f, 0.0f, 900.0f, 746.0f, 0.0f, some},
                                      {300.0f, 0.0f, 600.0f, 746.0f, vale, 4.0f}, {900.0f, 0.0f, 1200.0f, 746.0f, vale, 4.0f}};
    };
    // A do lado acaba 0,8 s antes de a dele comecar: e para la que ele vai.
    auto d = Simulacao::ForaDasZonas(540.0f, 600.0f, 450.0f, 600.0f, 300.0f, regioes(1.0f, 1.8f), campo);
    CHECK(d.fugindo);
    CHECK(d.x > 600.0f);
    CHECK(d.x < 700.0f);
    // Mas so entra quando ela acaba: antes, para na beira.
    const std::vector<Simulacao::Ameaca> semTiros;
    CHECK(Simulacao::Desviar(588.0f, 600.0f, 6.0f, 300.0f, semTiros, 450.0f, 600.0f, campo, {}, regioes(0.6f, 0.95f)).dx <= 0);
    CHECK(Simulacao::Desviar(588.0f, 600.0f, 6.0f, 300.0f, semTiros, 450.0f, 600.0f, campo, {}, regioes(0.0f, 0.35f)).dx == 1);
    // Sem tempo entre uma e outra, nao ha para onde ir: ele fica.
    d = Simulacao::ForaDasZonas(540.0f, 600.0f, 450.0f, 600.0f, 300.0f, regioes(1.7f, 1.8f), campo);
    CHECK(d.x == doctest::Approx(540.0f));
}

TEST_CASE("Zonas: a devolutiva diz o nome da zona") {
    CHECK(Devolutiva::NomeDaCausa(Devolutiva::kEsbarrao) == "encostar");
    CHECK(Devolutiva::NomeDaCausa(Devolutiva::kZona + "page fault") == "page fault");
}

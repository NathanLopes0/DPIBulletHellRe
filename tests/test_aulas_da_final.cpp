//
// O que cada professor do semestre faz no atualizar(dt) da Fase Final (AulasDaFinal.h).
//

#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "../Source/Attacks/AulasDaFinal.h"
#include "../Source/Attacks/TruquesDoMotor.h"

namespace {
    using namespace AulasDaFinal;

    constexpr JogosDigitais::Campo kCampo{0.0f, 0.0f, 1200.0f, 746.0f};

    struct Vivo {
        Bloco b;
        int idade = 0;
    };
    /// O campo de uma aula, passo a passo.
    struct Sala {
        std::string chefe;
        Variacao::Sorteio s;
        Memoria m;
        std::vector<Vivo> blocos;
        Casa professor{15, kLinhaDoProfessor};
        int rumo = 0;
        int passo = 0;

        Sala(std::string quem, const std::uint32_t semente) : chefe(std::move(quem)), s(semente) {}

        /// Um passo do laco com quem joga em 'aluno'; devolve as casas que machucam.
        std::set<std::pair<int, int>> Passar(const Casa aluno) {
            for (Vivo& v : blocos) ++v.idade;
            blocos.erase(std::remove_if(blocos.begin(), blocos.end(), [](const Vivo& v) { return Acabou(v.b, v.idade, kCampo); }), blocos.end());
            if (passo % kPassosDoPasseio == kPassosDoPasseio - 1) professor = Passear(professor, rumo, {aluno}, kCampo);
            for (Bloco& b : NoPasso(chefe, passo++, professor, aluno, m, s, kCampo)) blocos.push_back(Vivo{std::move(b), 0});
            return Cheias();
        }
        [[nodiscard]] std::set<std::pair<int, int>> Cheias() const {
            std::set<std::pair<int, int>> c;
            for (const Vivo& v : blocos) {
                const Casa k = Onde(v.b, v.idade);
                if (Valendo(v.b, v.idade) && MotorDoJogo::NoCampo(k, kCampo, 0)) c.insert({k.coluna, k.linha});
            }
            return c;
        }
    };
}

TEST_CASE("Aulas da final: cada professor do semestre tem a dele, e so ela") {
    const std::vector<std::string> quem = Quem();
    CHECK(std::set<std::string>(quem.begin(), quem.end()).size() == quem.size());
    std::set<std::string> lemas;
    for (const std::string& chefe : quem) {
        CAPTURE(chefe);
        CHECK(TemAula(chefe));
        CHECK(std::string(LemaDa(chefe)).size() > 5);
        CHECK(std::string(LemaDa(chefe)).size() < 34);
        CHECK(lemas.insert(LemaDa(chefe)).second);
    }
    CHECK_FALSE(TemAula("ferreira"));
    Memoria m;
    Variacao::Sorteio s(1);
    CHECK(NoPasso("ferreira", 0, Casa{15, 8}, Casa{15, 16}, m, s, kCampo).empty());
}

TEST_CASE("Aulas da final: onde um bloco esta sai so da idade dele") {
    const Bloco b{Casa{10, 4}, 2, {{1, 1, 3}, {0, 0, 1}, {0, 2, 0}}, 0, {}};
    CHECK_FALSE(Valendo(b, 1));
    CHECK(Valendo(b, 2));
    CHECK(Onde(b, 1) == Casa{10, 4});
    CHECK(Onde(b, 3) == Casa{11, 5});
    CHECK(Onde(b, 5) == Casa{13, 7});
    CHECK(Onde(b, 6) == Casa{13, 7});
    CHECK(Onde(b, 8) == Casa{13, 11});
    CHECK_FALSE(Acabou(b, 8, kCampo));
    CHECK(Acabou(b, 12, kCampo));
    // O dt negativo: ele volta pelo caminho, e o que ainda nao tinha nascido se desfaz.
    CHECK(Onde(b, 6 + TruquesDoMotor::CasasNoPico(1)) == Casa{11, 5});
    CHECK_FALSE(Acabou(b, 0, kCampo));
    CHECK(Acabou(b, -1, kCampo));
    // O que o proprio motor poe nasce valendo; o trem entra pelo lado.
    const Bloco fileira = DoMotor(MotorDoJogo::Andante{Casa{10, 0}, 0, 1});
    CHECK(Valendo(fileira, 0));
    CHECK(Onde(fileira, 3) == Casa{10, 3});
    CHECK_FALSE(Acabou(DoMotor(MotorDoJogo::Andante{Casa{-5, 9}, 2, 0}), 0, kCampo));
    // Com prazo, ele some; e o que espera fora do campo para entrar nao acabou.
    const Bloco pisca{Casa{3, 3}, 1, {{0, 0, 0}}, 2, {}};
    CHECK(Valendo(pisca, 2));
    CHECK_FALSE(Valendo(pisca, 3));
    CHECK(Acabou(pisca, 3, kCampo));
    CHECK_FALSE(Acabou(Bloco{Casa{-4, 5}, 1, {{1, 0, 0}}, 0, {}}, 0, kCampo));
    CHECK(Acabou(Bloco{Casa{-4, 5}, 1, {{-1, 0, 0}}, 0, {}}, 0, kCampo));
}

TEST_CASE("Aulas da final: todo bloco aparece em contorno antes de valer") {
    for (const std::string& chefe : Quem()) {
        CAPTURE(chefe);
        Sala sala(chefe, 5);
        for (int passo = 0; passo < 60; ++passo) {
            sala.Passar(Casa{passo % 30, 15});
            for (const Vivo& v : sala.blocos) CHECK(v.b.rascunho >= 1);
        }
        CHECK(sala.blocos.size() < 260);
    }
}

TEST_CASE("Aulas da final: sempre ha por onde escapar, andando metade do que se anda") {
    // Quem joga ocupa duas casas lado a lado, e anda uma por passo: metade do que o aluno anda. Entre um passo e o outro
    // ele tem de caber onde estava e onde vai estar.
    const int colunas = MotorDoJogo::Colunas(kCampo), linhas = MotorDoJogo::Linhas(kCampo);
    for (const std::string& chefe : Quem()) {
        for (std::uint32_t semente = 1; semente <= 12; ++semente) {
            CAPTURE(chefe);
            CAPTURE(semente);
            Sala sala(chefe, semente);
            // Ele nao sabe para onde quem joga foge: a aula persegue um dos que escaparam.
            std::set<std::pair<int, int>> vivos = {{4 + static_cast<int>(semente) * 2, linhas - 3}};
            std::set<std::pair<int, int>> antes = sala.Cheias();
            Variacao::Sorteio s(semente + 100);
            int passo = 0;
            for (; passo < 70 && !vivos.empty(); ++passo) {
                auto it = vivos.begin();
                std::advance(it, s.Inteiro(0, static_cast<int>(vivos.size()) - 1));
                const auto agora = sala.Passar(Casa{it->first, it->second});
                const auto cabe = [&](const int c, const int l, const std::set<std::pair<int, int>>& cheias) {
                    return c >= 0 && c + 1 < colunas && l >= linhas / 2 && l < linhas && !cheias.count({c, l}) && !cheias.count({c + 1, l});
                };
                std::set<std::pair<int, int>> novos;
                for (const auto& [c, l] : vivos) {
                    for (int dc = -1; dc <= 1; ++dc) {
                        for (int dl = -1; dl <= 1; ++dl) {
                            if (cabe(c + dc, l + dl, antes) && cabe(c + dc, l + dl, agora)) novos.insert({c + dc, l + dl});
                        }
                    }
                }
                vivos = std::move(novos);
                antes = agora;
            }
            CHECK(passo == 70);
        }
    }
}

TEST_CASE("Aulas da final: quem fica parado leva, com qualquer professor") {
    for (const std::string& chefe : Quem()) {
        CAPTURE(chefe);
        int acertados = 0;
        for (std::uint32_t semente = 1; semente <= 20; ++semente) {
            Sala sala(chefe, semente);
            const Casa aluno{2 + static_cast<int>(semente * 7 % 26), 16};
            for (int passo = 0; passo < 32; ++passo) {
                if (!sala.Passar(aluno).count({aluno.coluna, aluno.linha})) continue;
                ++acertados;
                break;
            }
        }
        CHECK(acertados >= 15);
    }
}

TEST_CASE("Aulas da final: o professor entra do outro lado, e passeia sem sair do meio nem ir para cima de ninguem") {
    for (int coluna = 0; coluna < 30; ++coluna) {
        const Casa e = EntradaDa({Casa{coluna, 16}}, kCampo);
        CHECK(std::abs(e.coluna - coluna) >= 7);
        CHECK(e.linha == kLinhaDoProfessor);
        // Na dupla, o outro pode estar bem na entrada.
        const Casa outra = EntradaDa({Casa{coluna, 16}, e}, kCampo);
        CHECK(std::abs(outra.coluna - e.coluna) >= kLongeDeQuemJoga);
    }
    Casa k = EntradaDa({Casa{20, 16}}, kCampo);
    int rumo = 0;
    std::set<int> pisou;
    for (int passo = 0; passo < 80; ++passo) {
        const Casa nova = Passear(k, rumo, {Casa{20, 16}}, kCampo);
        CHECK(std::abs(nova.coluna - k.coluna) == 1);
        k = nova;
        pisou.insert(k.coluna);
    }
    CHECK(*pisou.begin() >= 6);
    CHECK(*pisou.rbegin() <= 23);
    CHECK(pisou.size() > 12);
    // Com alguem no caminho, ele espera do lado.
    k = Casa{10, kLinhaDoProfessor};
    rumo = 1;
    for (int passo = 0; passo < 20; ++passo) k = Passear(k, rumo, {Casa{2, 16}, Casa{15, 9}}, kCampo);
    CHECK(k.coluna == 15 - kLongeDeQuemJoga);
}

TEST_CASE("Aulas da final: na dupla, trocar de aluno nao e andar - o proximo token cai em quem ele mira") {
    Variacao::Sorteio s(3);
    Memoria m;
    const Casa um{4, 15}, outro{22, 15};
    for (int passo = 0; passo < 6; ++passo) NoPasso("julio", passo, Casa{15, kLinhaDoProfessor}, um, m, s, kCampo);
    const auto novos = NoPasso("julio", 6, Casa{15, kLinhaDoProfessor}, outro, m, s, kCampo);
    CHECK(std::any_of(novos.begin(), novos.end(), [&](const Bloco& b) { return b.onde.coluna == outro.coluna; }));
}

TEST_CASE("Aulas da final: ninguem derruba o professor antes de ver a aula, e depois so as perguntas o seguram") {
    CHECK(RestaDele(0.0f, kVidaDoProfessor, 0, kMinimoDaAula) == doctest::Approx(1.0f));
    // Levou tudo no comeco: ele ainda esta de pe, cada vez com menos.
    float antes = 1.0f;
    for (int passo = 1; passo < kMinimoDaAula; ++passo) {
        const float agora = RestaDele(kVidaDoProfessor * 2.0f, kVidaDoProfessor, passo, kMinimoDaAula);
        CHECK(agora > 0.0f);
        CHECK(agora < antes);
        antes = agora;
    }
    CHECK(RestaDele(kVidaDoProfessor, kVidaDoProfessor, kMinimoDaAula, kMinimoDaAula) == doctest::Approx(0.0f));
    CHECK(RestaDele(kVidaDoProfessor / 2.0f, kVidaDoProfessor, 40, kMinimoDaAula) == doctest::Approx(0.5f));
    // De um pico ao outro cabe a aula inteira, no passo mais lento; e, em cada volta do laco, o minimo de la.
    for (std::size_t k = 0; k < MotorDoJogo::kPicos.size(); ++k) {
        const float ate = k + 1 < MotorDoJogo::kPicos.size() ? MotorDoJogo::kPicos[k + 1] : MotorDoJogo::kDuracaoDoAto;
        const float passos = (ate - MotorDoJogo::kPicos[k] - MotorDoJogo::kTravado) / MotorDoJogo::kPassoLento;
        CHECK(passos > static_cast<float>(kPassosAntesDaAula + kMinimoDaAula + 8));
    }
    CHECK((MotorDoJogo::kVoltas.back() / 3.0f - TruquesDoMotor::kEntraNoLaco) / 0.24f > static_cast<float>(kMinimoNoLaco + 2));
}

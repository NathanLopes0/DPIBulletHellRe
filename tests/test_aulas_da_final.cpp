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

TEST_CASE("Aulas da final: dois professores nao se esbarram, nem ao entrar nem no passeio") {
    // O terceiro acha o lugar entre os outros dois, onde quer que quem joga esteja.
    for (int coluna = 0; coluna < 30; ++coluna) {
        CAPTURE(coluna);
        const std::vector<Casa> alunos = {Casa{coluna, 16}};
        std::vector<Casa> eles;
        std::vector<int> rumos;
        for (int quantos = 0; quantos < static_cast<int>(kDeUmaVez); ++quantos) {
            const Casa novo = EntradaDa(alunos, kCampo, eles);
            for (const Casa& o : eles) CHECK(std::abs(novo.coluna - o.coluna) >= kEntreEles);
            eles.push_back(novo);
            rumos.push_back(0);
            for (int vez = 0; vez < 12; ++vez) {
                for (std::size_t k = 0; k < eles.size(); ++k) {
                    std::vector<Casa> outros = eles;
                    outros.erase(outros.begin() + static_cast<std::ptrdiff_t>(k));
                    eles[k] = Passear(eles[k], rumos[k], alunos, kCampo, outros);
                    for (const Casa& o : outros) CHECK(std::abs(eles[k].coluna - o.coluna) >= kEntreEles);
                }
                // O que entra vem com os outros ja andando; so conta o lugar de quem chega numa brecha.
                if (vez == 0 && eles.size() < kDeUmaVez) break;
            }
        }
    }
    // Quem encontra outro da meia-volta, e nao fica preso nele.
    int rumo = 1;
    Casa k{10, kLinhaDoProfessor};
    std::set<int> pisou;
    for (int vez = 0; vez < 20; ++vez) {
        k = Passear(k, rumo, {Casa{2, 16}}, kCampo, {Casa{16, kLinhaDoProfessor}});
        pisou.insert(k.coluna);
    }
    CHECK(*pisou.rbegin() == 16 - kEntreEles);
    CHECK(*pisou.begin() <= 8);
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

// ---- Mais de um ----

TEST_CASE("Aulas da final: vem outro professor de tantos em tantos passos, ate tres, e nunca em cima de um pico") {
    CHECK_FALSE(VemOutro(kEntreProfessores - 1, 1, 10.0f));
    CHECK(VemOutro(kEntreProfessores, 1, 10.0f));
    CHECK(VemOutro(kEntreProfessores, 0, 10.0f));
    CHECK(VemOutro(kEntreProfessores + 5, kDeUmaVez - 1, 10.0f));
    CHECK_FALSE(VemOutro(kEntreProfessores + 5, kDeUmaVez, 10.0f));
    for (const float pico : MotorDoJogo::kPicos) {
        CAPTURE(pico);
        // O pico traz o dele: quem viesse logo antes chegaria junto.
        CHECK_FALSE(VemOutro(20, 1, pico - 0.1f));
        CHECK_FALSE(VemOutro(20, 1, pico - kAntesDoPico + 0.1f));
        CHECK(VemOutro(20, 1, pico - kAntesDoPico - 0.1f));
        CHECK(VemOutro(20, 1, pico + 0.1f));
    }
    // O ultimo ainda da a aula toda antes de o ato acabar.
    CHECK(VemOutro(20, 1, kUltimoProfessor - 0.1f));
    CHECK_FALSE(VemOutro(20, 1, kUltimoProfessor + 0.1f));
    CHECK((MotorDoJogo::kDuracaoDoAto - kUltimoProfessor - TruquesDoMotor::kEntraOProfessor) / MotorDoJogo::kPassoLento > static_cast<float>(kMinimoDaAula - 1));
}

TEST_CASE("Aulas da final: no laco eles vem mais depressa, e na segunda volta mais ainda") {
    for (int volta = 0; volta < 2; ++volta) {
        CAPTURE(volta);
        const int entre = kEntreProfessoresNoLaco[static_cast<std::size_t>(volta)];
        CHECK(entre < kEntreProfessores);
        CHECK_FALSE(VemOutroNoLaco(entre - 1, 1, volta, 5.0f));
        CHECK(VemOutroNoLaco(entre, 1, volta, 5.0f));
        CHECK_FALSE(VemOutroNoLaco(entre + 9, kDeUmaVez, volta, 5.0f));
        // Sem ninguem em campo, na hora; no fim do trecho, ninguem.
        CHECK(VemOutroNoLaco(0, 0, volta, 5.0f));
        CHECK_FALSE(VemOutroNoLaco(20, 0, volta, kCabeNoLaco - 0.1f));
    }
    CHECK(kEntreProfessoresNoLaco[1] < kEntreProfessoresNoLaco[0]);
    CHECK(kVidaNoLaco < kVidaDoProfessor);
    CHECK(kCabeNoLaco < MotorDoJogo::kVoltas.back() / 3.0f);
}

TEST_CASE("Aulas da final: os blocos de cada professor em campo tem uma cara, e os do motor a de sempre") {
    std::set<std::string> caras;
    for (int vaga = 0; vaga < static_cast<int>(kDeUmaVez); ++vaga) caras.insert(CaraDaVaga(vaga));
    CHECK(caras.size() == kDeUmaVez);
    CHECK(std::string(CaraDaVaga(kDoMotor)) == "Quadro");
    CHECK(std::string(CaraDaVaga(static_cast<int>(kDeUmaVez))) == "Quadro");
}

namespace {
    /// Uma parede de um lado ao outro que desce uma casa por passo, com os vaos em 'vaos'.
    std::vector<Bloco> Parede(const int linha, const std::set<int>& vaos = {}) {
        std::vector<Bloco> p;
        for (int c = 0; c < MotorDoJogo::Colunas(kCampo); ++c) {
            if (!vaos.count(c)) p.push_back(Bloco{Casa{c, linha}, 1, {{0, 1, 0}}, 0, {}});
        }
        return p;
    }
    std::set<int> Vaos(const std::vector<Bloco>& parede) {
        std::set<int> v;
        for (int c = 0; c < MotorDoJogo::Colunas(kCampo); ++c) v.insert(c);
        for (const Bloco& b : parede) v.erase(b.onde.coluna);
        return v;
    }
}

TEST_CASE("Aulas da final: o que fecharia o caminho nao entra, e so isso") {
    // Com por onde passar, entram todos.
    CHECK(ComSaida(Parede(6, {14, 15}), {}, {Casa{14, 15}}, kCampo).size() == Parede(6, {14, 15}).size());
    CHECK(ComSaida({}, {}, {Casa{14, 15}}, kCampo).empty());
    // Fechada, a parede abre duas casas vizinhas, onde quem joga chega a tempo.
    const std::set<int> um = Vaos(ComSaida(Parede(6), {}, {Casa{14, 15}}, kCampo));
    REQUIRE(um.size() == 2);
    CHECK(*um.rbegin() - *um.begin() == 1);
    CHECK(std::abs(*um.begin() - 14) <= 15 - 6);
    // Um vao longe demais e o mesmo que nenhum; e um vao estreito so precisa de mais uma casa.
    CHECK(Vaos(ComSaida(Parede(12, {28, 29}), {}, {Casa{3, 15}}, kCampo)).size() == 4);
    CHECK(Vaos(ComSaida(Parede(6, {14}), {}, {Casa{14, 15}}, kCampo)).size() == 2);
    // Na dupla, um para cada um; juntos, o mesmo serve aos dois.
    CHECK(Vaos(ComSaida(Parede(12), {}, {Casa{3, 15}, Casa{26, 15}}, kCampo)).size() == 4);
    CHECK(Vaos(ComSaida(Parede(6), {}, {Casa{14, 15}, Casa{15, 15}}, kCampo)).size() == 2);
    // Com outra parede ja a caminho, o vao da nova fica onde se chega depois de passar pelo da primeira.
    const std::vector<Bloco> antes = Parede(9, {20, 21});
    std::vector<NaGrade> naGrade;
    for (const Bloco& b : antes) naGrade.push_back(NaGrade{&b, 1});
    const std::set<int> dois = Vaos(ComSaida(Parede(7), naGrade, {Casa{18, 15}}, kCampo));
    REQUIRE(dois.size() == 2);
    CHECK(std::abs(*dois.begin() - 20) <= 3);
}

TEST_CASE("Aulas da final: o caminho sai da frente, vai para onde se quer, e no pico conta os passos que ele vale") {
    // Sem nada na grade ele fica onde esta: a casa dele e a do lado.
    const Casa aqui{14, 15};
    for (const Casa& k : Caminho({}, aqui, kCampo)) {
        CHECK(k.linha == 15);
        CHECK((k.coluna == 13 || k.coluna == 14));
    }
    CHECK(Caminho({}, aqui, kCampo).size() == static_cast<std::size_t>(kAdiante) + 1);
    CHECK(std::abs(Caminho({}, aqui, kCampo, {}, 22).back().coluna - 22) <= 1);
    CHECK(std::abs(Caminho({}, aqui, kCampo, {}, 3).back().coluna - 3) <= 1);
    // Uma parede com um vao: cada casa do caminho esta livre, antes e depois de cada passo.
    const std::vector<Bloco> parede = Parede(8, {18, 19});
    std::vector<NaGrade> naGrade;
    for (const Bloco& b : parede) naGrade.push_back(NaGrade{&b, 1});
    const std::vector<Casa> vai = Caminho(naGrade, aqui, kCampo);
    for (int passo = 0; passo < kAdiante; ++passo) {
        const Casa k = vai[static_cast<std::size_t>(passo) + 1];
        CHECK(std::abs(k.coluna - vai[static_cast<std::size_t>(passo)].coluna) <= 1);
        CHECK(std::abs(k.linha - vai[static_cast<std::size_t>(passo)].linha) <= 1);
        for (const NaGrade& v : naGrade) {
            for (const int idade : {v.idade + passo, v.idade + passo + 1}) {
                const Casa b = Onde(*v.b, idade);
                CHECK_FALSE((b.linha == k.linha && (b.coluna == k.coluna || b.coluna == k.coluna + 1)));
            }
        }
    }
    // Um passo que vale tres traz de uma vez o que estava tres casas acima.
    const Bloco largo[] = {{Casa{12, 12}, 1, {{0, 1, 0}}, 0, {}}, {Casa{13, 12}, 1, {{0, 1, 0}}, 0, {}}, {Casa{14, 12}, 1, {{0, 1, 0}}, 0, {}}, {Casa{15, 12}, 1, {{0, 1, 0}}, 0, {}}};
    std::vector<NaGrade> emCima;
    for (const Bloco& b : largo) emCima.push_back(NaGrade{&b, 1});
    CHECK(Caminho(emCima, aqui, kCampo)[1] == Casa{14, 15});
    CHECK_FALSE(Caminho(emCima, aqui, kCampo, Pulo{0, MotorDoJogo::kCasasNoPico})[1].linha == 15);
}

namespace {
    /// Tres professores de uma vez, um a cada kEntreProfessores passos, e quem joga, que anda uma casa por passo por onde
    /// o caminho diz. A casa dele e a da esquerda das duas que ele ocupa.
    struct TresAulas {
        struct Mestre {
            std::string chefe;
            Memoria m;
            Casa casa;
            int rumo = 0;
            int passo = 0;
        };
        std::size_t primeiro;
        bool comSaida;
        Variacao::Sorteio s;
        std::vector<Vivo> blocos;
        std::vector<Mestre> eles;
        Casa aluno;
        int passos = 0;

        TresAulas(const std::size_t quem, const bool garante, const int semente = 0)
            : primeiro(quem), comSaida(garante), s(static_cast<std::uint32_t>(quem) + 1 + 1000 * static_cast<std::uint32_t>(semente)),
              aluno{4 + (static_cast<int>(quem) * 5 + semente * 7) % 22, 15 - semente} {}

        [[nodiscard]] bool Bate(const Casa k) const {
            return std::any_of(blocos.begin(), blocos.end(), [&](const Vivo& v) {
                const Casa b = Onde(v.b, v.idade);
                return Valendo(v.b, v.idade) && b.linha == k.linha && (b.coluna == k.coluna || b.coluna == k.coluna + 1);
            });
        }
        [[nodiscard]] std::vector<NaGrade> Grade() const {
            std::vector<NaGrade> g;
            for (const Vivo& v : blocos) g.push_back(NaGrade{&v.b, v.idade});
            return g;
        }
        void Pular(const int casas) {
            for (Vivo& v : blocos) v.idade += casas;
            blocos.erase(std::remove_if(blocos.begin(), blocos.end(), [](const Vivo& v) { return Acabou(v.b, v.idade, kCampo); }), blocos.end());
        }
        /// Um passo, e depois a casa dele; devolve quantas vezes ele foi acertado.
        int Passar() {
            const std::vector<Casa> alunos = {Casa{aluno.coluna + 1, aluno.linha}};
            std::vector<Casa> casas;
            for (const Mestre& p : eles) casas.push_back(p.casa);
            if (passos++ % kEntreProfessores == 0 && eles.size() < kDeUmaVez) {
                const std::vector<std::string> quem = Quem();
                eles.push_back(Mestre{quem[(primeiro + eles.size() * 3) % quem.size()], {}, EntradaDa(alunos, kCampo, casas)});
            }
            Pular(1);
            int levou = Bate(aluno) ? 1 : 0;
            for (Mestre& p : eles) {
                std::vector<Bloco> novos = NoPasso(p.chefe, p.passo++, p.casa, alunos.front(), p.m, s, kCampo);
                if (comSaida) novos = ComSaida(std::move(novos), Grade(), alunos, kCampo);
                for (Bloco& b : novos) blocos.push_back(Vivo{std::move(b), 0});
            }
            aluno = Caminho(Grade(), alunos.front(), kCampo)[1];
            levou += Bate(aluno) ? 1 : 0;
            return levou;
        }
    };
}

TEST_CASE("Aulas da final: com tres aulas ao mesmo tempo sempre ha uma saida, e sem a garantia nao haveria") {
    const auto acertos = [](const std::size_t primeiro, const bool comSaida) {
        TresAulas t(primeiro, comSaida);
        int levou = 0;
        while (t.passos < 70) levou += t.Passar();
        return levou;
    };
    int semGarantia = 0;
    for (std::size_t primeiro = 0; primeiro < Quem().size(); ++primeiro) {
        CAPTURE(primeiro);
        CHECK(acertos(primeiro, true) == 0);
        semGarantia += acertos(primeiro, false);
    }
    CHECK(semGarantia > 8);
}

TEST_CASE("Aulas da final: no pico de dt a idade para, e depois pula de uma vez") {
    const Pulo sempre;
    CHECK(sempre.Idade(4, 0) == 4);
    CHECK(sempre.Idade(4, 1) == 5);
    CHECK(sempre.Idade(4, 3) == 7);
    const Pulo pico{2, -3};
    CHECK(pico.Idade(4, 0) == 4);
    CHECK(pico.Idade(4, 2) == 4);
    CHECK(pico.Idade(4, 3) == 1);
    CHECK(pico.Idade(4, 5) == 3);
    // Enquanto ele trava da para andar essas casas, na metade do que se anda (Player::kVelocidade), no ato e no laco.
    for (const float trava : {MotorDoJogo::kTravado, TruquesDoMotor::kTravaNoLaco}) CHECK(static_cast<int>(trava * 150.0f / MotorDoJogo::kCasa) == kParadoNoPico);
}

TEST_CASE("Aulas da final: num pico de dt, para a frente ou para tras, o que fecharia a saida se desfaz") {
    // O campo parado, o pulo, e os passos seguintes: se quem segue o caminho e acertado.
    const auto acertado = [](TresAulas t, const Pulo& pulo) {
        const std::vector<Casa> vai = Caminho(t.Grade(), Casa{t.aluno.coluna + 1, t.aluno.linha}, kCampo, pulo);
        for (int passo = 1; passo < 12; ++passo) {
            const Casa k = vai[static_cast<std::size_t>(passo)];
            if (t.Bate(k)) return true;
            t.Pular(pulo.Idade(0, passo) - pulo.Idade(0, passo - 1));
            if (t.Bate(k)) return true;
        }
        return false;
    };
    int fechava = 0, vezes = 0, desfeitos = 0;
    for (int semente = 0; semente < 4; ++semente) {
        for (std::size_t primeiro = 0; primeiro < Quem().size(); ++primeiro) {
            TresAulas t(primeiro, true, semente);
            while (t.passos < 60) {
                t.Passar();
                if (t.passos < 20 || t.passos % 4 != 0) continue;
                for (const int pula : {TruquesDoMotor::CasasNoPico(0), TruquesDoMotor::CasasNoPico(1)}) {
                    const Pulo pico{kParadoNoPico, pula};
                    ++vezes;
                    const std::vector<std::size_t> fecham = QuemFecha(t.Grade(), {Casa{t.aluno.coluna + 1, t.aluno.linha}}, kCampo, pico);
                    // So se desfaz alguma coisa quando nao havia mesmo por onde ir.
                    CHECK(acertado(t, pico) == !fecham.empty());
                    if (fecham.empty()) continue;
                    CAPTURE(semente);
                    CAPTURE(primeiro);
                    CAPTURE(t.passos);
                    CAPTURE(pula);
                    TresAulas depois = t;
                    for (auto k = fecham.rbegin(); k != fecham.rend(); ++k) depois.blocos.erase(depois.blocos.begin() + static_cast<std::ptrdiff_t>(*k));
                    CHECK_FALSE(acertado(depois, pico));
                    ++fechava;
                    desfeitos += static_cast<int>(fecham.size());
                }
            }
        }
    }
    // E coisa rara, e de poucos blocos.
    CHECK(fechava > 2);
    CHECK(fechava * 20 < vezes);
    CHECK(desfeitos <= fechava * 4);
    CHECK(QuemFecha({}, {Casa{10, 15}}, kCampo, Pulo{kParadoNoPico, 3}).empty());
}

//
// A fase 2 do Vitor: as threads.
//

#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

#include "../Source/Attacks/Threads.h"

using namespace Threads;

namespace {
    constexpr float kQuadro = 1.0f / 60.0f;
    const std::array<bool, kThreads> kNinguemPreso{};
    const Geometria kGeometria{600.0f, 110.0f, 330.0f, 60.0f, 1140.0f};

    /// Uma fase inteira, a 60 quadros por segundo: o escalonador do plano e os quatro programas.
    struct UmaFase {
        Plano plano;
        Escalonador e;
        Buffer b;
        std::array<Rotina, kThreads> rotinas;
        std::array<int, 9> eventos{};
        std::array<float, kThreads> processador{};
        int maisRodando = 0;
    };

    int Conta(const UmaFase& f, const Evento e) { return f.eventos[static_cast<size_t>(e)]; }

    UmaFase RodarAFase(const std::uint32_t semente, const Dificuldade::Nivel nivel) {
        const Degrau d = DegrauDo(nivel);
        Variacao::Sorteio s(semente);
        UmaFase f;
        f.plano = Sortear(s, d);
        f.e = Comecar(s);
        f.b.capacidade = f.plano.capacidade;
        for (int i = 0; i < kThreads; ++i) f.rotinas[static_cast<size_t>(i)] = NovaRotina(f.plano.programa[static_cast<size_t>(i)], d);
        for (float t = 0.0f; t < Fase::kDuracao; t += kQuadro) {
            std::array<bool, kThreads> presa{};
            for (int i = 0; i < kThreads; ++i) presa[static_cast<size_t>(i)] = Bloqueada(f.rotinas[static_cast<size_t>(i)], f.b);
            const int nucleos = NucleosEm(f.plano, t);
            Escalar(f.e, t, nucleos, presa, s, d);
            CHECK(QuantasRodando(f.e) <= nucleos);
            f.maisRodando = std::max(f.maisRodando, QuantasRodando(f.e));
            for (int i = 0; i < kThreads; ++i) {
                if (!Rodando(f.e, i)) continue;
                CHECK_FALSE(presa[static_cast<size_t>(i)]);
                f.processador[static_cast<size_t>(i)] += kQuadro;
                for (const Acontecimento& a : Rodar(f.rotinas[static_cast<size_t>(i)], kQuadro, f.b, d, s, kGeometria)) {
                    ++f.eventos[static_cast<size_t>(a.evento)];
                }
                CHECK(f.b.itens >= 0);
                CHECK(f.b.itens <= f.b.capacidade);
            }
        }
        return f;
    }
}

TEST_CASE("Threads: os nomes") {
    CHECK(std::string(kFaseDasThreads) == "StateTwo");
    CHECK(Nome(0) == "T1");
    CHECK(Nome(3) == "T4");
    CHECK(std::string(NomeDoPrograma(Programa::Produtor)) == "produtor");
    CHECK(std::string(NomeDoPrograma(Programa::Consumidor)) == "consumidor");
    CHECK(std::string(NomeDoPrograma(Programa::ForkJoin)) == "fork/join");
    CHECK(std::string(NomeDoPrograma(Programa::Barreira)) == "barreira");
    CHECK(XDaVaga(0) == doctest::Approx(0.125f));
    CHECK(XDaVaga(1) == doctest::Approx(0.375f));
    CHECK(XDaVaga(2) == doctest::Approx(0.625f));
    CHECK(XDaVaga(3) == doctest::Approx(0.875f));
    // O tempo da fase: o create, o escalonador e o join cabem nos 20 segundos.
    CHECK(kDivide < kJunta);
    CHECK(kJunta < kJuntou);
    CHECK(kJuntou < Fase::kDuracao);
}

TEST_CASE("Threads: o plano - cada thread com um programa e uma vaga, e os trechos cobrem o escalonador") {
    for (const auto nivel : Dificuldade::kNiveis) {
        const Degrau d = DegrauDo(nivel);
        std::set<std::vector<int>> planos;
        int comDois = 0;
        for (std::uint32_t semente = 1; semente <= 200; ++semente) {
            CAPTURE(semente);
            Variacao::Sorteio s(semente);
            const Plano p = Sortear(s, d);
            std::set<int> programas;
            std::set<int> vagas;
            for (int i = 0; i < kThreads; ++i) {
                programas.insert(static_cast<int>(p.programa[static_cast<size_t>(i)]));
                vagas.insert(p.vaga[static_cast<size_t>(i)]);
            }
            CHECK(programas.size() == 4u);
            CHECK(vagas.size() == 4u);
            CHECK(p.capacidade >= d.capacidadeMenor);
            CHECK(p.capacidade <= d.capacidadeMaior);
            for (int i = 0; i < kThreads; ++i) CHECK(QuemRoda(p, p.programa[static_cast<size_t>(i)]) == i);

            REQUIRE(p.trechos.size() >= 3u);
            REQUIRE(p.trechos.size() <= 4u);
            CHECK(p.trechos.front().de == doctest::Approx(kDivide));
            CHECK(p.trechos.back().ate == doctest::Approx(kJunta));
            bool um = false;
            bool quatro = false;
            for (size_t k = 0; k < p.trechos.size(); ++k) {
                const Trecho& tr = p.trechos[k];
                CHECK(tr.ate > tr.de + 2.5f);
                if (k > 0) {
                    CHECK(tr.de == doctest::Approx(p.trechos[k - 1].ate));
                    CHECK(tr.nucleos != p.trechos[k - 1].nucleos);
                }
                CHECK((tr.nucleos == 1 || tr.nucleos == 2 || tr.nucleos == 4));
                um = um || tr.nucleos == 1;
                quatro = quatro || tr.nucleos == 4;
                comDois += tr.nucleos == 2 ? 1 : 0;
            }
            CHECK(um);
            CHECK(quatro);

            std::vector<int> chave;
            for (const Trecho& tr : p.trechos) chave.push_back(tr.nucleos);
            for (int i = 0; i < kThreads; ++i) chave.push_back(static_cast<int>(p.programa[static_cast<size_t>(i)]) * 10 + p.vaga[static_cast<size_t>(i)]);
            planos.insert(chave);

            CHECK(NucleosEm(p, 0.5f) == 0);
            CHECK(NucleosEm(p, kJunta + 0.1f) == 0);
            CHECK(NucleosEm(p, kDivide + 0.01f) == p.trechos.front().nucleos);
        }
        // Nao e deterministica: quase nenhuma luta repete o plano.
        CHECK(planos.size() > 150u);
        CHECK(comDois > 0);
    }
}

TEST_CASE("Threads: um nucleo - uma de cada vez, em round-robin, com o quantum sorteado") {
    const Degrau d = DegrauDo(Dificuldade::Nivel::Normal);
    Variacao::Sorteio s(7);
    Escalonador e = Comecar(s);
    const int primeira = e.fila.front();
    std::vector<int> vez;
    std::vector<float> quanto;
    int rodando = -1;
    float desde = 0.0f;
    for (float t = 0.0f; t < 12.0f; t += kQuadro) {
        Escalar(e, t, 1, kNinguemPreso, s, d);
        CHECK(QuantasRodando(e) == 1);
        int agora = -1;
        for (int i = 0; i < kThreads; ++i) if (Rodando(e, i)) agora = i;
        if (agora != rodando) {
            if (rodando >= 0) quanto.push_back(t - desde);
            vez.push_back(agora);
            rodando = agora;
            desde = t;
        }
    }
    REQUIRE(vez.size() >= 8u);
    CHECK(vez.front() == primeira);
    // Round-robin: a ordem se repete de quatro em quatro.
    for (size_t k = 4; k < vez.size(); ++k) CHECK(vez[k] == vez[k - 4]);
    std::set<int> todas(vez.begin(), vez.begin() + 4);
    CHECK(todas.size() == 4u);
    for (const float q : quanto) {
        CHECK(q >= d.quantumMenor - 0.02f);
        CHECK(q <= d.quantumMaior + 0.02f);
    }
}

TEST_CASE("Threads: dois e quatro nucleos, e nenhum") {
    const Degrau d = DegrauDo(Dificuldade::Nivel::Normal);
    Variacao::Sorteio s(11);
    Escalonador e = Comecar(s);
    std::array<float, kThreads> processador{};
    for (float t = 0.0f; t < 10.0f; t += kQuadro) {
        Escalar(e, t, 2, kNinguemPreso, s, d);
        CHECK(QuantasRodando(e) == 2);
        for (int i = 0; i < kThreads; ++i) if (Rodando(e, i)) processador[static_cast<size_t>(i)] += kQuadro;
    }
    // Todas rodam, e mais ou menos o mesmo tanto.
    for (const float p : processador) {
        CHECK(p > 3.0f);
        CHECK(p < 7.0f);
    }
    for (float t = 10.0f; t < 12.0f; t += kQuadro) {
        Escalar(e, t, 4, kNinguemPreso, s, d);
        CHECK(QuantasRodando(e) == 4);
    }
    CHECK(Escalar(e, 12.0f, 0, kNinguemPreso, s, d));
    CHECK(QuantasRodando(e) == 0);
    CHECK(e.fila.size() == 4u);
    // Sem mudar nada, nada muda.
    CHECK_FALSE(Escalar(e, 12.1f, 0, kNinguemPreso, s, d));
}

TEST_CASE("Threads: a bloqueada sai do processador e da fila, e volta ao fim dela quando desbloqueia") {
    const Degrau d = DegrauDo(Dificuldade::Nivel::Normal);
    Variacao::Sorteio s(3);
    Escalonador e = Comecar(s);
    std::array<bool, kThreads> presa{};
    Escalar(e, 0.0f, 4, presa, s, d);
    REQUIRE(QuantasRodando(e) == 4);
    presa[2] = true;
    CHECK(Escalar(e, 0.1f, 4, presa, s, d));
    CHECK_FALSE(Rodando(e, 2));
    CHECK(e.estado[2] == Estado::Bloqueada);
    CHECK(std::find(e.fila.begin(), e.fila.end(), 2) == e.fila.end());
    // Com um nucleo so, a bloqueada nunca roda.
    for (float t = 0.2f; t < 8.0f; t += kQuadro) {
        Escalar(e, t, 1, presa, s, d);
        CHECK_FALSE(Rodando(e, 2));
    }
    presa[2] = false;
    Escalar(e, 8.0f, 1, presa, s, d);
    CHECK(e.estado[2] != Estado::Bloqueada);
    bool rodou = false;
    for (float t = 8.0f; t < 16.0f && !rodou; t += kQuadro) {
        Escalar(e, t, 1, presa, s, d);
        rodou = Rodando(e, 2);
    }
    CHECK(rodou);
}

TEST_CASE("Threads: o produtor enche o buffer e espera; o consumidor esvazia e espera") {
    const Degrau d = DegrauDo(Dificuldade::Nivel::Normal);
    Variacao::Sorteio s(5);
    Buffer b{0, 6};
    Rotina produtor = NovaRotina(Programa::Produtor, d);
    Rotina consumidor = NovaRotina(Programa::Consumidor, d);
    CHECK(Bloqueada(consumidor, b));
    CHECK_FALSE(Bloqueada(produtor, b));
    int produzidos = 0;
    float t = 0.0f;
    while (!Cheio(b) && t < 10.0f) {
        for (const Acontecimento& a : Rodar(produtor, kQuadro, b, d, s, kGeometria)) {
            CHECK(a.evento == Evento::Produziu);
            ++produzidos;
            CHECK(a.n == b.itens);
        }
        t += kQuadro;
    }
    CHECK(produzidos == 6);
    CHECK(t == doctest::Approx(d.entreProducoes * 0.5f + 5.0f * d.entreProducoes).epsilon(0.05));
    CHECK(Bloqueada(produtor, b));
    // Cheio, rodar nao produz nada.
    CHECK(Rodar(produtor, 1.0f, b, d, s, kGeometria).empty());
    CHECK(b.itens == 6);

    int consumidos = 0;
    for (int q = 0; q < 600 && !Vazio(b); ++q) {
        for (const Acontecimento& a : Rodar(consumidor, kQuadro, b, d, s, kGeometria)) {
            CHECK(a.evento == Evento::Consumiu);
            ++consumidos;
        }
    }
    CHECK(consumidos == 6);
    CHECK(Bloqueada(consumidor, b));
    CHECK_FALSE(Bloqueada(produtor, b));
    // O produtor, desbloqueado, produz logo: ele nao perdeu a vez que esperou.
    CHECK(Rodar(produtor, kQuadro, b, d, s, kGeometria).size() == 1u);
}

TEST_CASE("Threads: o fork/join - lanca, divide, mira e junta, no tempo de processador dela") {
    for (const auto nivel : Dificuldade::kNiveis) {
        const Degrau d = DegrauDo(nivel);
        Variacao::Sorteio s(9);
        Buffer b;
        Rotina r = NovaRotina(Programa::ForkJoin, d);
        std::vector<std::pair<Evento, float>> vistos;
        float t = 0.0f;
        for (; t < CicloDoFork(d) * 2.0f + 0.1f; t += kQuadro) {
            for (const Acontecimento& a : Rodar(r, kQuadro, b, d, s, kGeometria)) vistos.push_back({a.evento, t});
            // Parada, ela nao anda.
            const float antes = r.t;
            CHECK(Rodar(r, 0.0f, b, d, s, kGeometria).empty());
            CHECK(r.t == doctest::Approx(antes));
        }
        // Dois ciclos inteiros: em cada, lanca, divide 'niveis' vezes, mira e junta.
        std::vector<Evento> esperado;
        for (int ciclo = 0; ciclo < 2; ++ciclo) {
            esperado.push_back(Evento::Lancou);
            for (int k = 0; k < d.niveisDoFork; ++k) esperado.push_back(Evento::Dividiu);
            esperado.push_back(Evento::Mirou);
            esperado.push_back(Evento::Juntou);
        }
        REQUIRE(vistos.size() >= esperado.size());
        for (size_t k = 0; k < esperado.size(); ++k) CHECK(vistos[k].first == esperado[k]);
        const size_t mira = static_cast<size_t>(d.niveisDoFork) + 1;
        CHECK(vistos[mira].second == doctest::Approx(MiraDoFork(d)).epsilon(0.03));
        CHECK(vistos[mira + 1].second == doctest::Approx(JoinDoFork(d)).epsilon(0.03));
        CHECK(vistos[mira + 2].second == doctest::Approx(CicloDoFork(d)).epsilon(0.03));
        CHECK(TarefasDoFork(d) == (nivel == Dificuldade::Nivel::Dificil ? 8 : 4));

        // A arvore: cada filha sai a +-metade da abertura do nivel. No fim, um leque de tarefas todas a
        // aberturaDoFork uma da outra - nenhuma no rumo de outra -, e o leque nao passa de 130 graus
        // (nao volta para cima).
        std::vector<float> rumos = {0.0f};
        for (int n = 1; n <= d.niveisDoFork; ++n) {
            std::vector<float> filhas;
            for (const float r : rumos) {
                filhas.push_back(r - AberturaDaDivisao(d, n) / 2.0f);
                filhas.push_back(r + AberturaDaDivisao(d, n) / 2.0f);
            }
            rumos = filhas;
        }
        std::sort(rumos.begin(), rumos.end());
        REQUIRE(static_cast<int>(rumos.size()) == TarefasDoFork(d));
        for (size_t k = 1; k < rumos.size(); ++k) CHECK(rumos[k] - rumos[k - 1] == doctest::Approx(d.aberturaDoFork));
        CHECK(rumos.back() - rumos.front() == doctest::Approx(LequeDoFork(d)));
        CHECK(LequeDoFork(d) <= 130.0f);
        CHECK(LequeDoFork(d) >= 90.0f);
    }
}

TEST_CASE("Threads: a barreira - cada um chega no seu tempo, e so quando chegam todos descem juntos") {
    for (const auto nivel : Dificuldade::kNiveis) {
        const Degrau d = DegrauDo(nivel);
        Variacao::Sorteio s(21);
        Buffer b;
        Rotina r = NovaRotina(Programa::Barreira, d);
        std::map<int, float> soltou;
        std::map<int, float> chegou;
        float liberou = -1.0f;
        float t = 0.0f;
        int ciclos = 0;
        std::vector<Trabalhador> doCiclo;
        for (; t < 20.0f && ciclos < 2; t += kQuadro) {
            for (const Acontecimento& a : Rodar(r, kQuadro, b, d, s, kGeometria)) {
                if (doCiclo.empty()) doCiclo = r.trabalhadores;
                if (a.evento == Evento::Soltou) soltou[a.n] = t;
                if (a.evento == Evento::Chegou) {
                    CHECK(chegou.count(a.n) == 0u);
                    CHECK(soltou.count(a.n) == 1u);
                    chegou[a.n] = t;
                }
                if (a.evento == Evento::Liberou) {
                    CHECK(static_cast<int>(chegou.size()) == a.n);
                    liberou = t;
                    ++ciclos;
                    const int n = static_cast<int>(doCiclo.size());
                    CHECK(n >= d.trabalhadoresMenor);
                    CHECK(n <= d.trabalhadoresMaior);
                    float ultima = 0.0f;
                    for (int i = 0; i < n; ++i) {
                        const Trabalhador& w = doCiclo[static_cast<size_t>(i)];
                        CHECK(w.x >= kGeometria.xMenor);
                        CHECK(w.x <= kGeometria.xMaior);
                        const float dist = std::hypot(w.x - kGeometria.x, kGeometria.yDaBarreira - kGeometria.y);
                        CHECK(w.chegada == doctest::Approx(w.saida + dist / w.velocidade));
                        ultima = std::max(ultima, chegou[i]);
                    }
                    CHECK(liberou >= ultima + d.esperaNaBarreira - 0.02f);
                    soltou.clear();
                    chegou.clear();
                    doCiclo.clear();
                }
            }
        }
        CHECK(ciclos == 2);
    }
}

TEST_CASE("Threads: a fase inteira - todo programa roda, e cada ataque completa nos 20 segundos") {
    for (const auto nivel : Dificuldade::kNiveis) {
        for (std::uint32_t semente = 1; semente <= 60; ++semente) {
            CAPTURE(semente);
            const UmaFase f = RodarAFase(semente, nivel);
            for (const float p : f.processador) CHECK(p > 2.0f);
            CHECK(Conta(f, Evento::Produziu) > 0);
            CHECK(Conta(f, Evento::Consumiu) > 0);
            CHECK(Conta(f, Evento::Juntou) > 0);
            CHECK(Conta(f, Evento::Liberou) > 0);
            CHECK(f.maisRodando == 4);
        }
    }
}

TEST_CASE("Threads: a thread balanca so no processador - fora dele, congela no meio do balanco") {
    CHECK(Balanco(0.0f) == doctest::Approx(0.0f));
    CHECK(Balanco(kPeriodoDoBalanco / 4.0f) == doctest::Approx(kBalanco));
    CHECK(Balanco(3.0f * kPeriodoDoBalanco / 4.0f) == doctest::Approx(-kBalanco));
    for (float cpu = 0.0f; cpu < 20.0f; cpu += 0.05f) {
        CHECK(std::abs(Balanco(cpu)) <= kBalanco + 0.001f);
        CHECK(Balanco(cpu + kPeriodoDoBalanco) == doctest::Approx(Balanco(cpu)).epsilon(0.001));
    }
    // Vizinhas balancando uma contra a outra nao se encostam: as vagas ficam a 1/4 do campo (uns 1140
    // px), e o professor (128 px) e a copia (96 px) ocupam meia largura cada de cada lado.
    CHECK(2.0f * kBalanco < 0.25f * 1140.0f - (128.0f + 96.0f) / 2.0f);

    // So o tempo de processador anda o balanco - e cada programa conta o dele, ciclo apos ciclo.
    const Degrau d = DegrauDo(Dificuldade::Nivel::Normal);
    Variacao::Sorteio s(5u);
    const Geometria g{200.0f, 100.0f, 400.0f, 70.0f, 1130.0f};
    for (const Programa p : {Programa::Produtor, Programa::Consumidor, Programa::ForkJoin, Programa::Barreira}) {
        Rotina r = NovaRotina(p, d);
        Buffer b{2, 6};
        CHECK(r.cpu == doctest::Approx(0.0f));
        for (int q = 0; q < 600; ++q) (void)Rodar(r, 0.016f, b, d, s, g);
        CHECK(r.cpu == doctest::Approx(600.0f * 0.016f));
    }
}

TEST_CASE("Threads: o placar e os nomes embaixo de cada thread") {
    const Degrau d = DegrauDo(Dificuldade::Nivel::Normal);
    Variacao::Sorteio s(1);
    Escalonador e = Comecar(s);
    CHECK(Placar(e, 0.5f) == "pthread_create()");
    CHECK(Placar(e, kJunta + 0.2f) == "pthread_join()");
    Escalar(e, 3.0f, 1, kNinguemPreso, s, d);
    int quem = -1;
    for (int i = 0; i < kThreads; ++i) if (Rodando(e, i)) quem = i;
    CHECK(Placar(e, 3.0f) == "1 núcleo · " + Nome(quem) + " rodando");
    Escalar(e, 3.1f, 0, kNinguemPreso, s, d);
    CHECK(Placar(e, 3.1f) == "0 núcleos · ociosos");

    CHECK(Rotulo(0, Programa::Produtor, Estado::Rodando) == "T1 produtor");
    CHECK(Rotulo(0, Programa::Produtor, Estado::Bloqueada) == "T1 produtor (cheio)");
    CHECK(Rotulo(2, Programa::Consumidor, Estado::Bloqueada) == "T3 consumidor (vazio)");
    CHECK(Rotulo(3, Programa::Barreira, Estado::Pronta) == "T4 barreira");
    CHECK(TextoDoBuffer(Buffer{3, 6}) == "buffer 3/6");
}

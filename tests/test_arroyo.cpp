//
// O Arroyo (INF 332 - Projeto e Analise de Algoritmos): as Torres de Hanoi, a tecnica sorteada (o
// troco guloso, o quicksort, a tabela da subsequencia comum), o backtracking das rainhas e o
// caixeiro viajante.
//

#include "doctest.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cmath>
#include <cstdint>
#include <functional>
#include <numeric>
#include <set>
#include <string>
#include <vector>

#include "../Source/Attacks/Caixeiro.h"
#include "../Source/Attacks/Hanoi.h"
#include "../Source/Attacks/Paradigmas.h"
#include "../Source/Attacks/Rainhas.h"
#include "../Source/Movements/Conduzido.h"

namespace {
    std::vector<int> DeUmA(const int n) {
        std::vector<int> v(static_cast<size_t>(n));
        std::iota(v.begin(), v.end(), 1);
        return v;
    }

    /// 's' e subsequencia de 'de'?
    bool EhSubsequencia(const std::string& s, const std::string& de) {
        size_t k = 0;
        for (const char c : de) if (k < s.size() && s[k] == c) ++k;
        return k == s.size();
    }

    /// Os caracteres (e nao os bytes) de um texto em UTF-8.
    size_t Caracteres(const std::string& s) {
        return static_cast<size_t>(std::count_if(s.begin(), s.end(), [](const char c) {
            return (static_cast<unsigned char>(c) & 0xC0u) != 0x80u;
        }));
    }

    /// A fase de Hanoi inteira, quadro a quadro, contra alunos parados numa grade que cobre o campo de
    /// logo abaixo do professor ate a saida das pilhas, de pino a pino: quantos lances passam por cima
    /// de cada um. O disco e a fileira de contas, cada uma um circulo de raio kLarguraDaConta / 2.3 (o
    /// colisorDivisor de projeteis.json); o aluno, um de 6,4 (o quadro de 64 / 10, Player.cpp).
    struct Varredura {
        std::vector<Vector2> pontos;
        std::vector<int> vezes;
        /// Os lances que acertam quem segue o professor colado embaixo dele, atirando: o Arroyo fica em
        /// y = 62 com o colisor de raio 58 (IBossFactory.cpp: o quadro de 128 / 2,2).
        int embaixoDoProfessor = 0;
        /// E quem o segue mais abaixo: 60, 160, 260 e 360 px abaixo do colado.
        std::array<int, 4> naColuna{};
    };
    constexpr float kRaioDoAluno = 6.4f;
    constexpr float kEmbaixoDoProfessor = 62.0f + 58.0f + kRaioDoAluno + 1.0f;

    Varredura Varrer(const Hanoi::Degrau& d, const std::uint32_t semente) {
        using namespace Hanoi;
        constexpr float kRaioDaConta = kLarguraDaConta / 2.3f;
        const Palco palco = PalcoDo(0.0f, 0.0f, 1200.0f, 746.0f, d.discos);
        Variacao::Sorteio s(semente);
        const Plano p = Planejar(s, d.discos, d.chanceDeErro, 64);
        const auto rotas = Rotas(p, palco);
        const auto inicios = Inicios(p, rotas, d);
        Varredura v;
        for (float y = kEmbaixoDoProfessor; y <= Saida(palco); y += 30.0f) {
            for (float x = XDoPino(0, 0.0f, 1200.0f) - 100.0f; x <= XDoPino(2, 0.0f, 1200.0f) + 100.0f; x += 30.0f) {
                v.pontos.emplace_back(x, y);
            }
        }
        v.vezes.assign(v.pontos.size(), 0);
        std::vector<size_t> ultimo(v.pontos.size(), p.lances.size());
        size_t ultimoEmbaixo = p.lances.size();
        std::array<size_t, 4> ultimoNaColuna{};
        ultimoNaColuna.fill(p.lances.size());
        const auto acerta = [&](const Vector2 aluno, const Vector2 centro, const int disco) {
            // O disco e uma capsula: o segmento entre as contas das pontas, engordado pelo raio.
            const float meio = MeiaLargura(disco) - kLarguraDaConta / 2.0f;
            const float dx = std::max(0.0f, std::fabs(aluno.x - centro.x) - meio);
            const float dy = aluno.y - centro.y;
            const float alcance = kRaioDaConta + kRaioDoAluno;
            return dx * dx + dy * dy <= alcance * alcance;
        };
        for (int quadro = 0; static_cast<float>(quadro) / 60.0f < Fase::kDuracao; ++quadro) {
            const float t = static_cast<float>(quadro) / 60.0f;
            for (size_t i = 0; i < p.lances.size(); ++i) {
                const Lance& l = p.lances[i];
                const float ida = Ida(rotas[i], d);
                const float decorrido = t - inicios[i];
                if (decorrido < 0.0f || decorrido >= Duracao(l, ida)) continue;
                const Vector2 centro = NaRota(rotas[i], Avanco(l, decorrido, ida));
                for (size_t k = 0; k < v.pontos.size(); ++k) {
                    if (ultimo[k] == i || !acerta(v.pontos[k], centro, l.disco)) continue;
                    ultimo[k] = i;
                    ++v.vezes[k];
                }
                // O professor fica em cima do pino para onde a torre vai (Arroyo::AtualizarTorre).
                const Vector2 embaixo(XDoPino(l.destino, 0.0f, 1200.0f), kEmbaixoDoProfessor);
                if (ultimoEmbaixo != i && acerta(embaixo, centro, l.disco)) {
                    ultimoEmbaixo = i;
                    ++v.embaixoDoProfessor;
                }
                for (size_t k = 0; k < 4; ++k) {
                    if (ultimoNaColuna[k] != i && acerta(embaixo + Vector2(0.0f, 60.0f + 100.0f * static_cast<float>(k)), centro, l.disco)) {
                        ultimoNaColuna[k] = i;
                        ++v.naColuna[k];
                    }
                }
            }
        }
        return v;
    }
}

// ---- O passo do professor ----

TEST_CASE("Conduzido: com parada, ele vai ate o lugar, fica parado, e so depois atende o pedido de agora") {
    using namespace Conduzido;
    Passo p;
    const float parado = 2.0f;
    // Sem parada, e o Conduzido de sempre: vai atras do pedido de agora, quadro a quadro.
    Passo semParada;
    CHECK(Destino(semParada, Vector2(0.0f, 0.0f), Vector2(900.0f, 0.0f), 0.0f, 0.0f)->x == doctest::Approx(900.0f));
    CHECK(Destino(semParada, Vector2(10.0f, 0.0f), Vector2(-900.0f, 0.0f), 0.1f, 0.0f)->x == doctest::Approx(-900.0f));

    // Sem pedido, fica onde esta.
    CHECK_FALSE(Destino(p, Vector2(0.0f, 0.0f), std::nullopt, 0.0f, parado).has_value());

    // O primeiro pedido, perto: vai direto. No caminho ele nao muda de ideia.
    auto d = Destino(p, Vector2(0.0f, 0.0f), Vector2(100.0f, 0.0f), 0.0f, parado);
    REQUIRE(d.has_value());
    CHECK(d->x == doctest::Approx(100.0f));
    d = Destino(p, Vector2(50.0f, 0.0f), Vector2(-200.0f, 0.0f), 0.5f, parado);
    CHECK(d->x == doctest::Approx(100.0f));

    // Chegou em t = 1: ate t = 3 ele fica, por mais que o pedido mude.
    d = Destino(p, Vector2(100.0f, 0.0f), Vector2(-200.0f, 0.0f), 1.0f, parado);
    CHECK(d->x == doctest::Approx(100.0f));
    d = Destino(p, Vector2(100.0f, 0.0f), Vector2(-200.0f, 0.0f), 2.9f, parado);
    CHECK(d->x == doctest::Approx(100.0f));
    // Um pedido perto demais nao vale a viagem, nem depois da parada.
    d = Destino(p, Vector2(100.0f, 0.0f), Vector2(100.0f + kPassoMinimo / 2.0f, 0.0f), 3.1f, parado);
    CHECK(d->x == doctest::Approx(100.0f));
    // Um longe vira uma caminhada em trechos iguais: 400 px sao dois de 200.
    d = Destino(p, Vector2(100.0f, 0.0f), Vector2(500.0f, 0.0f), 3.2f, parado);
    CHECK(d->x == doctest::Approx(300.0f));
    d = Destino(p, Vector2(300.0f, 0.0f), Vector2(500.0f, 0.0f), 4.0f, parado);
    CHECK(d->x == doctest::Approx(300.0f));   // chegou ao fim do trecho: para de novo
    d = Destino(p, Vector2(300.0f, 0.0f), Vector2(500.0f, 0.0f), 6.0f, parado);
    CHECK(d->x == doctest::Approx(500.0f));

    // Sem pedido, o passo recomeca.
    CHECK_FALSE(Destino(p, Vector2(500.0f, 0.0f), std::nullopt, 7.0f, parado).has_value());
    CHECK_FALSE(p.destino.has_value());
}

TEST_CASE("Conduzido: com parada, atras de um pedido que pula o tempo todo, ele passa boa parte da fase parado") {
    using namespace Conduzido;
    // O professor a 190 px/s (o Conduzido do Arroyo), com o pedido pulando pelo campo a cada 0,3 s.
    Variacao::Sorteio s(3u);
    for (const float parado : {2.0f, 1.5f}) {
        CAPTURE(parado);
        Passo p;
        Vector2 aqui(600.0f, 62.0f);
        Vector2 pedido = aqui;
        const float dt = 1.0f / 60.0f;
        float tempoParado = 0.0f;
        float paradaDaVez = 0.0f;
        float menorParada = 1e9f;
        for (int q = 0; q < 1200; ++q) {
            const float t = static_cast<float>(q) * dt;
            if (q % 18 == 0) pedido = Vector2(s.Real(60.0f, 1140.0f), 62.0f);
            const auto destino = Destino(p, aqui, pedido, t, parado);
            REQUIRE(destino.has_value());
            const Vector2 falta = *destino - aqui;
            const float passo = 190.0f * dt;
            if (falta.Length() <= passo) {
                const bool andou = falta.Length() > 1e-3f;
                aqui = *destino;
                if (!andou) {
                    tempoParado += dt;
                    paradaDaVez += dt;
                    continue;
                }
            } else {
                aqui = aqui + falta * (passo / falta.Length());
            }
            if (paradaDaVez > 0.0f && q > 0) menorParada = std::min(menorParada, paradaDaVez);
            paradaDaVez = 0.0f;
        }
        CHECK(tempoParado > 0.45f * 20.0f);
        CHECK(menorParada >= parado - 2.0f * dt);
    }
}

// ---- Fase 1: as Torres de Hanoi ----

TEST_CASE("Hanoi: o algoritmo leva a torre ao destino em 2^n - 1 lances, sem nunca por maior sobre menor") {
    using namespace Hanoi;
    CHECK(Minimo(4) == 15);
    CHECK(Minimo(5) == 31);
    for (int n = 1; n <= 6; ++n) {
        CAPTURE(n);
        Torres t = Inicio(n, 0);
        CHECK(Pronta(t, n, 0));
        CHECK(Faltam(t, n, 0) == 0);
        CHECK(Faltam(t, n, 2) == Minimo(n));
        int lances = 0;
        while (!Pronta(t, n, 2) && lances <= Minimo(n)) {
            const Lance l = Proximo(t, n, 2);
            REQUIRE(Cabe(t, l.de, l.para));
            Aplicar(t, l);
            ++lances;
            CHECK(Faltam(t, n, 2) == Minimo(n) - lances);
        }
        CHECK(lances == Minimo(n));
    }
}

TEST_CASE("Hanoi: de qualquer arrumacao, o algoritmo recalcula e chega ao destino no que Faltam diz") {
    using namespace Hanoi;
    // Toda arrumacao dos discos nos pinos e valida - o maior de cada pino embaixo. E o que o algoritmo
    // encontra depois de um desvio.
    Variacao::Sorteio s(21u);
    for (int vez = 0; vez < 200; ++vez) {
        const int n = s.Inteiro(1, 6);
        Torres t;
        for (int d = n; d >= 1; --d) t[static_cast<size_t>(s.Inteiro(0, kPinos - 1))].push_back(d);
        const int destino = s.Inteiro(0, kPinos - 1);
        const int faltam = Faltam(t, n, destino);
        CAPTURE(n);
        CAPTURE(destino);
        CHECK(faltam <= Minimo(n));
        int lances = 0;
        while (!Pronta(t, n, destino) && lances <= Minimo(n)) {
            const Lance l = Proximo(t, n, destino);
            REQUIRE(l.disco != 0);
            REQUIRE(Cabe(t, l.de, l.para));
            Aplicar(t, l);
            ++lances;
        }
        CHECK(lances == faltam);
        CHECK(Proximo(t, n, destino).disco == 0);   // pronta: nada mais a fazer
    }
}

TEST_CASE("Hanoi: sem erro, o plano e o algoritmo, e cada torre pronta vai para outro pino") {
    using namespace Hanoi;
    Variacao::Sorteio s(11u);
    const Plano p = Planejar(s, 4, 0.0f, 40);
    REQUIRE(p.lances.size() == 40u);
    CHECK(p.discos == 4);
    CHECK((p.origem == 0 || p.origem == kPinos - 1));   // o aluno nasce em cima do B
    CHECK(p.lances.front().destino != p.origem);
    Torres t = Inicio(4, p.origem);
    std::vector<size_t> prontas;
    for (size_t i = 0; i < p.lances.size(); ++i) {
        const Lance& l = p.lances[i];
        CAPTURE(i);
        CHECK(l.tipo == Tipo::Certo);
        const Lance certo = Proximo(t, 4, l.destino);
        CHECK(l.disco == certo.disco);
        CHECK(l.de == certo.de);
        CHECK(l.para == certo.para);
        Aplicar(t, l);
        CHECK(l.completou == Pronta(t, 4, l.destino));
        if (l.completou) prontas.push_back(i);
    }
    // 40 lances: duas torres inteiras de 15 e um pedaco da terceira.
    REQUIRE(prontas.size() == 2u);
    CHECK(prontas[0] == static_cast<size_t>(Minimo(4) - 1));
    CHECK(prontas[1] == static_cast<size_t>(2 * Minimo(4) - 1));
    CHECK(p.lances[prontas[0] + 1].destino != p.lances[prontas[0]].destino);
}

TEST_CASE("Hanoi: com erros, a torre segue valida - o desvio vale, o erro bate e volta, e nunca dois seguidos") {
    using namespace Hanoi;
    int erros = 0;
    int desvios = 0;
    std::set<Forma> formas;
    std::set<std::vector<int>> sequencias;
    for (std::uint32_t semente = 1; semente <= 30; ++semente) {
        Variacao::Sorteio s(semente);
        const int discos = 5;
        const Plano p = Planejar(s, discos, 0.3f, 60);
        Torres t = Inicio(discos, p.origem);
        const Lance* valido = nullptr;   // o ultimo lance que mudou a torre
        bool tortoAntes = false;
        std::vector<int> sequencia;
        for (size_t i = 0; i < p.lances.size(); ++i) {
            const Lance& l = p.lances[i];
            CAPTURE(semente);
            CAPTURE(i);
            const bool torto = l.tipo != Tipo::Certo;
            if (i < static_cast<size_t>(kSemErro)) CHECK_FALSE(torto);
            CHECK_FALSE((torto && tortoAntes));
            tortoAntes = torto;
            REQUIRE_FALSE(t[static_cast<size_t>(l.de)].empty());
            CHECK(t[static_cast<size_t>(l.de)].back() == l.disco);
            const Lance certo = Proximo(t, discos, l.destino);
            const bool doAlgoritmo = l.de == certo.de && l.para == certo.para;
            if (l.tipo == Tipo::Certo) CHECK(doAlgoritmo);
            if (l.tipo == Tipo::Desvio) {
                ++desvios;
                CHECK(Cabe(t, l.de, l.para));
                CHECK_FALSE(doAlgoritmo);
                if (valido) CHECK_FALSE((l.disco == valido->disco && l.de == valido->para && l.para == valido->de));
            }
            if (l.tipo == Tipo::Erro) {
                ++erros;
                CHECK_FALSE(Cabe(t, l.de, l.para));
            }
            const Torres antes = t;
            Aplicar(t, l);
            if (l.tipo == Tipo::Erro) CHECK(t == antes);
            for (const auto& pilha : t) CHECK(std::is_sorted(pilha.begin(), pilha.end(), std::greater<int>()));
            CHECK(l.completou == (l.tipo != Tipo::Erro && Pronta(t, discos, l.destino)));
            if (l.tipo != Tipo::Erro) valido = &l;
            sequencia.push_back(l.disco * 100 + l.de * 10 + l.para);
            formas.insert(l.forma);
            CHECK(l.folga >= 0.0f);
            CHECK(l.folga <= 1.0f);
        }
        sequencias.insert(sequencia);
    }
    CHECK(erros > 10);
    CHECK(desvios > 10);
    CHECK(sequencias.size() == 30u);   // cada luta, a sua torre
    CHECK(formas.size() == 4u);        // e cada lance, o seu caminho
}

TEST_CASE("Hanoi: a geometria - os pinos no chao, as contas do disco e o palco ate o professor") {
    using namespace Hanoi;
    CHECK(XDoPino(0, 0.0f, 1200.0f) == doctest::Approx(200.0f));
    CHECK(XDoPino(1, 0.0f, 1200.0f) == doctest::Approx(600.0f));
    CHECK(XDoPino(2, 0.0f, 1200.0f) == doctest::Approx(1000.0f));
    CHECK(NomeDoPino(0) == "A");
    CHECK(NomeDoPino(2) == "C");
    CHECK(Contas(1) == 3);
    // O disco e centrado no pino, e o maior nao encosta no vizinho.
    CHECK(XDaConta(0, 3, 500.0f) + XDaConta(Contas(3) - 1, 3, 500.0f) == doctest::Approx(1000.0f));
    CHECK(XDaConta(3, 3, 500.0f) == doctest::Approx(500.0f));
    CHECK(MeiaLargura(3) == doctest::Approx(3.5f * kLarguraDaConta));
    // O maior disco do Dificil, grande como e, nao encosta no do pino vizinho.
    const int maisDiscos = DegrauDo(Dificuldade::Nivel::Dificil).discos;
    CHECK(2.0f * MeiaLargura(maisDiscos) < XDoPino(1, 0.0f, 1200.0f) - XDoPino(0, 0.0f, 1200.0f));
    CHECK(YNaAltura(1, 500.0f) < YNaAltura(0, 500.0f));
    CHECK(kMeiaAlturaDoCorpo < kAlturaDoDisco / 2.0f);

    // O palco: os pinos no chao do campo, com lugar para o nome deles embaixo; a saida acima de uma
    // torre inteira, e o teto bem acima dela - logo abaixo do professor (y = 62, colisor de raio 58):
    // o disco no teto passa rente aos pes dele, sem encostar, e alcanca quem fica ali.
    const Palco p = PalcoDo(0.0f, 0.0f, 1200.0f, 746.0f, 4);
    CHECK(p.base == doctest::Approx(746.0f - kChao));
    CHECK(p.base > 686.0f);   // o aluno nasce em y = 686: a torre e o chao dele
    CHECK(Saida(p) < YNaAltura(p.discos - 1, p.base) - kAlturaDoDisco);
    CHECK(p.teto < Saida(p) - kAltaMinima);
    CHECK(p.teto == doctest::Approx(kTeto));
    CHECK(p.teto - kMeiaAlturaDoCorpo > 62.0f + 58.0f);
    CHECK(p.teto - kLarguraDaConta / 2.3f - kRaioDoAluno < kEmbaixoDoProfessor);
    // Num campo baixo, o teto fica no meio dele.
    CHECK(PalcoDo(0.0f, 100.0f, 1200.0f, 200.0f, 3).teto == doctest::Approx(200.0f));

    // A rota se percorre pelo comprimento: a metade do caminho e a metade da distancia.
    const Rota r{Vector2(0.0f, 0.0f), Vector2(0.0f, 100.0f), Vector2(300.0f, 100.0f)};
    CHECK(Comprimento(r) == doctest::Approx(400.0f));
    CHECK((NaRota(r, 0.0f) - r.front()).Length() < 1e-3f);
    CHECK((NaRota(r, 1.0f) - r.back()).Length() < 1e-3f);
    CHECK((NaRota(r, 0.25f) - Vector2(0.0f, 100.0f)).Length() < 1e-3f);
    CHECK((NaRota(r, 0.5f) - Vector2(100.0f, 100.0f)).Length() < 1e-3f);
}

TEST_CASE("Hanoi: o caminho de cada lance sai do disco, chega ao lugar dele e nunca atravessa uma pilha") {
    using namespace Hanoi;
    constexpr float kMeiaAltura = kMeiaAlturaDoCorpo;
    std::array<int, 4> porForma{};
    for (const Dificuldade::Nivel n : Dificuldade::kNiveis) {
        const Degrau d = DegrauDo(n);
        const Palco palco = PalcoDo(0.0f, 0.0f, 1200.0f, 746.0f, d.discos);
        for (std::uint32_t semente = 1; semente <= 30; ++semente) {
            Variacao::Sorteio s(semente);
            const Plano p = Planejar(s, d.discos, 0.3f, 40);
            const auto rotas = Rotas(p, palco);
            REQUIRE(rotas.size() == p.lances.size());
            Torres t = Inicio(p.discos, p.origem);
            for (size_t i = 0; i < p.lances.size(); ++i) {
                const Lance& l = p.lances[i];
                const Rota& r = rotas[i];
                CAPTURE(semente);
                CAPTURE(i);
                REQUIRE(r.size() >= 2u);
                // Sai de onde o disco esta, e chega no topo do pino de destino (no erro, onde bate).
                const auto& origem = t[static_cast<size_t>(l.de)];
                const auto& alvo = t[static_cast<size_t>(l.para)];
                const Vector2 de(XDoPino(l.de, palco.esquerda, palco.largura),
                                 YNaAltura(static_cast<int>(origem.size()) - 1, palco.base));
                const Vector2 para(XDoPino(l.para, palco.esquerda, palco.largura),
                                   YNaAltura(static_cast<int>(alvo.size()), palco.base));
                CHECK((r.front() - de).Length() < 1e-3f);
                CHECK((r.back() - para).Length() < 1e-3f);

                // Ao longo do caminho, o disco nao entra em nenhuma pilha (sem ele mesmo) nem no chao,
                // e nao sai do campo.
                Torres semEle = t;
                semEle[static_cast<size_t>(l.de)].pop_back();
                float maisAlto = 1e9f;
                for (int k = 0; k <= 200; ++k) {
                    const Vector2 q = NaRota(r, static_cast<float>(k) / 200.0f);
                    maisAlto = std::min(maisAlto, q.y);
                    CHECK(q.y + kMeiaAltura <= palco.base + 0.5f);
                    CHECK(q.y >= palco.teto - 0.5f);
                    CHECK(q.x - MeiaLargura(l.disco) >= 0.0f);
                    CHECK(q.x + MeiaLargura(l.disco) <= 1200.0f);
                    for (int pino = 0; pino < kPinos; ++pino) {
                        const auto& pilha = semEle[static_cast<size_t>(pino)];
                        if (pilha.empty()) continue;
                        const float x = XDoPino(pino, palco.esquerda, palco.largura);
                        if (std::fabs(q.x - x) >= MeiaLargura(l.disco) + MeiaLargura(pilha.back())) continue;
                        const float topoDaPilha = YNaAltura(static_cast<int>(pilha.size()) - 1, palco.base) - kMeiaAltura;
                        CHECK(q.y + kMeiaAltura <= topoDaPilha + 0.5f);
                    }
                }
                // O alto, o teto e o arco sobem bem mais que o rente (o arco tem a quina do alto
                // arredondada: fica um tico abaixo); o do teto chega ao teto.
                ++porForma[static_cast<size_t>(l.forma)];
                if (l.forma == Forma::Rasante) {
                    CHECK(maisAlto >= Saida(palco) - kSubidaRasante - 0.5f);
                } else {
                    CHECK(maisAlto <= Saida(palco) - kAltaMinima + 3.0f);
                }
                if (l.forma == Forma::Teto) CHECK(maisAlto == doctest::Approx(palco.teto));
                Aplicar(t, l);
            }
        }
    }
    // 2 niveis x 30 sementes x 40 lances: todas as formas saem, o teto mais que as outras.
    CHECK(porForma[static_cast<size_t>(Forma::Teto)] > 700);
    CHECK(porForma[static_cast<size_t>(Forma::Alta)] > 450);
    CHECK(porForma[static_cast<size_t>(Forma::Arco)] > 550);
    CHECK(porForma[static_cast<size_t>(Forma::Rasante)] > 150);
}

TEST_CASE("Hanoi: o tempo - o erro vai, bate e volta, o Dificil aperta, e o plano nunca acaba antes da fase") {
    using namespace Hanoi;
    const Degrau normal = DegrauDo(Dificuldade::Nivel::Normal);
    const Degrau dificil = DegrauDo(Dificuldade::Nivel::Dificil);
    CHECK(dificil.discos > normal.discos);
    CHECK(dificil.discos <= 6);   // a folha tem as cores de seis discos
    CHECK(dificil.chanceDeErro >= normal.chanceDeErro);
    CHECK(dificil.velocidade > normal.velocidade);
    CHECK(dificil.porLance <= normal.porLance);
    CHECK(dificil.aviso < normal.aviso);
    CHECK(dificil.aviso >= 0.3f);   // o caminho sempre aparece antes do disco
    CHECK(dificil.pausa <= normal.pausa);
    CHECK(kPrimeiroLance >= normal.aviso);

    // O lance certo vai de 0 a 1; o erro vai, para em cima do menor, e volta.
    Lance certo;
    Lance erro;
    erro.tipo = Tipo::Erro;
    const float ida = 0.8f;
    CHECK(Duracao(certo, ida) == doctest::Approx(ida));
    CHECK(Duracao(erro, ida) == doctest::Approx(ida + kPausaDaBatida + ida / kVolta));
    CHECK(Avanco(certo, 0.0f, ida) == doctest::Approx(0.0f));
    CHECK(Avanco(certo, ida / 2.0f, ida) == doctest::Approx(0.5f));
    CHECK(Avanco(certo, ida * 2.0f, ida) == doctest::Approx(1.0f));
    CHECK(Avanco(erro, ida / 2.0f, ida) == doctest::Approx(0.5f));
    CHECK(Avanco(erro, ida + kPausaDaBatida / 2.0f, ida) == doctest::Approx(1.0f));
    CHECK(Avanco(erro, ida + kPausaDaBatida + ida / kVolta / 2.0f, ida) == doctest::Approx(0.5f));
    CHECK(Avanco(erro, Duracao(erro, ida), ida) == doctest::Approx(0.0f));

    for (const Degrau& d : {normal, dificil}) {
        CAPTURE(d.discos);
        const Palco palco = PalcoDo(0.0f, 0.0f, 1200.0f, 746.0f, d.discos);
        // O Arroyo planeja 64 lances: sobram para os 20 s, com qualquer sorte.
        Variacao::Sorteio s(5u);
        const Plano p = Planejar(s, d.discos, d.chanceDeErro, 64);
        const auto rotas = Rotas(p, palco);
        const auto inicios = Inicios(p, rotas, d);
        REQUIRE(inicios.size() == p.lances.size());
        CHECK(inicios.front() == doctest::Approx(kPrimeiroLance));
        CHECK(inicios.back() > Fase::kDuracao);
        // Entre um lance e o seguinte cabem o voo inteiro e a pausa. O aviso do proximo caminho comeca
        // com o disco anterior ainda no ar, mas nunca antes de ele sair: na tela, no maximo dois.
        for (size_t i = 1; i < inicios.size(); ++i) {
            CAPTURE(i);
            const float voo = Duracao(p.lances[i - 1], Ida(rotas[i - 1], d));
            CHECK(inicios[i] - inicios[i - 1] >= voo + d.pausa - 1e-4f);
            CHECK(inicios[i] - d.aviso >= inicios[i - 1]);
            // Nenhum voo e tao rapido que nao se veja, nem tao lento que pare a fase.
            CHECK(voo > 0.3f);
            CHECK(voo < 5.0f);
        }
    }
    // No Normal, sem erro, a primeira torre quase sempre fica pronta dentro da fase: o aluno ve o
    // algoritmo dar certo.
    const Palco palco = PalcoDo(0.0f, 0.0f, 1200.0f, 746.0f, normal.discos);
    int prontas = 0;
    for (std::uint32_t semente = 1; semente <= 30; ++semente) {
        Variacao::Sorteio s(semente);
        const Plano p = Planejar(s, normal.discos, 0.0f, Minimo(normal.discos));
        const auto rotas = Rotas(p, palco);
        const auto inicios = Inicios(p, rotas, normal);
        REQUIRE(p.lances.back().completou);
        if (inicios.back() + Duracao(p.lances.back(), Ida(rotas.back(), normal)) < Fase::kDuracao) ++prontas;
    }
    CHECK(prontas >= 24);
}

TEST_CASE("Hanoi: nenhum canto do campo fica seguro - parado, o aluno e varrido, ainda mais embaixo do professor") {
    for (const Dificuldade::Nivel n : Dificuldade::kNiveis) {
        CAPTURE(static_cast<int>(n));
        const Hanoi::Degrau d = Hanoi::DegrauDo(n);
        float soma = 0.0f;
        for (std::uint32_t semente = 1; semente <= 30; ++semente) {
            CAPTURE(semente);
            const Varredura v = Varrer(d, semente);
            const auto cobertos = std::count_if(v.vezes.begin(), v.vezes.end(), [](const int x) { return x > 0; });
            const float cobertura = static_cast<float>(cobertos) / static_cast<float>(v.pontos.size());
            soma += cobertura;
            // Em toda luta, pelo menos tres quartos do campo levam um disco por cima nos 20 s...
            CHECK(cobertura >= 0.75f);
            // ...e quem fica embaixo do professor atirando, colado nele ou mais abaixo, e varrido varias
            // vezes: tem de sair dali.
            CHECK(v.embaixoDoProfessor >= 3);
            for (const int vezes : v.naColuna) CHECK(vezes >= 2);
        }
        // Na media, quase o campo todo.
        CHECK(soma / 30.0f >= 0.85f);
    }
}

// ---- Fase 2: uma tecnica de projeto, sorteada ----

TEST_CASE("Paradigmas: uma tecnica por luta, as tres saem, e cada titulo cabe numa linha do quadro") {
    using namespace Paradigmas;
    std::set<int> vistas;
    for (std::uint32_t semente = 1; semente <= 60; ++semente) {
        Variacao::Sorteio s(semente);
        vistas.insert(static_cast<int>(Sortear(s)));
    }
    CHECK(vistas.size() == static_cast<size_t>(kTecnicas));
    std::set<std::string> titulos;
    for (int k = 0; k < kTecnicas; ++k) {
        const std::string t = Titulo(static_cast<Tecnica>(k));
        CAPTURE(t);
        CHECK_FALSE(t.empty());
        // O mais comprido que cabe numa linha do quadro, nas fotos.
        CHECK(Caracteres(t) <= 32u);
        titulos.insert(t);
    }
    CHECK(titulos.size() == static_cast<size_t>(kTecnicas));
}

TEST_CASE("Paradigmas: o troco - o guloso acerta no real, erra nos ruins, e cada rodada cabe no tempo dela") {
    using namespace Paradigmas;
    const auto& sistemas = Sistemas();
    REQUIRE(sistemas.size() == 4u);
    // No real, o guloso e otimo para qualquer valor.
    for (int v = 1; v <= 400; ++v) {
        const Troco t{v, sistemas[0]};
        CHECK(static_cast<int>(Guloso(t).size()) == Otimo(t));
    }
    // Nos ruins, os exemplos de sala.
    CHECK(Guloso(Troco{30, sistemas[1]}) == std::vector<int>{25, 1, 1, 1, 1, 1});
    CHECK(Otimo(Troco{30, sistemas[1]}) == 3);
    CHECK(Guloso(Troco{12, sistemas[2]}) == std::vector<int>{9, 1, 1, 1});
    CHECK(Otimo(Troco{12, sistemas[2]}) == 2);
    CHECK(Guloso(Troco{6, sistemas[3]}) == std::vector<int>{4, 1, 1});
    CHECK(Otimo(Troco{6, sistemas[3]}) == 2);

    std::set<std::vector<int>> vistos;
    for (std::uint32_t semente = 1; semente <= 40; ++semente) {
        Variacao::Sorteio s(semente);
        for (int vez = 0; vez < kTrocos; ++vez) {
            const Troco t = SortearTroco(s, vez);
            CAPTURE(semente);
            CAPTURE(vez);
            CAPTURE(t.valor);
            if (vez == 0) CHECK(t.moedas == sistemas[0]);   // o conceito primeiro
            vistos.insert(t.moedas);
            const auto dadas = Guloso(t);
            CHECK_FALSE(dadas.empty());
            CHECK(std::accumulate(dadas.begin(), dadas.end(), 0) == t.valor);
            CHECK(std::is_sorted(dadas.begin(), dadas.end(), std::greater<int>()));
            CHECK(static_cast<int>(dadas.size()) <= kMaximoDeMoedas);
            // No sistema ruim, a rodada mostra o guloso errando.
            if (t.moedas != sistemas[0]) CHECK(static_cast<int>(dadas.size()) > Otimo(t));
        }
    }
    CHECK(vistos.size() == sistemas.size());

    // As moedas e o estouro do desperdicio cabem na rodada, e as rodadas cobrem a fase.
    CHECK(kPrimeiraMoeda + kEntreMoedas * static_cast<float>(kMaximoDeMoedas) + kAntesDoDesperdicio < kDuracaoDoTroco);
    CHECK(static_cast<float>(kTrocos) * kDuracaoDoTroco >= Fase::kDuracao);
    CHECK(CaraDaMoeda(25) == "M25");
    for (size_t k = 1; k < sistemas[0].size(); ++k) CHECK(EscalaDaMoeda(sistemas[0][k - 1]) >= EscalaDaMoeda(sistemas[0][k]));
    CHECK(EscalaDaMoeda(100) > EscalaDaMoeda(1));
}

TEST_CASE("Paradigmas: o quicksort ordena nivel a nivel, e cada valor chega ao lugar uma vez") {
    using namespace Paradigmas;
    std::set<size_t> profundidades;
    std::set<std::vector<int>> primeirosPivos;
    for (std::uint32_t semente = 1; semente <= 40; ++semente) {
        CAPTURE(semente);
        Variacao::Sorteio s(semente);
        const auto v = Embaralhado(s);
        CHECK_FALSE(std::is_sorted(v.begin(), v.end()));
        auto ordenado = v;
        std::sort(ordenado.begin(), ordenado.end());
        CHECK(ordenado == DeUmA(kElementos));

        const Ordenacao o = Quicksort(s, v);
        CHECK(o.inicio == v);
        REQUIRE_FALSE(o.niveis.empty());
        CHECK(o.niveis.size() <= static_cast<size_t>(kElementos - 1));   // o pior caso: n - 1 niveis
        CHECK(o.niveis.back().depois == DeUmA(kElementos));
        std::vector<int> finais;
        for (size_t k = 0; k < o.niveis.size(); ++k) {
            const Nivel& nv = o.niveis[k];
            CAPTURE(k);
            REQUIRE(nv.pivos.size() == nv.comparacoes.size());
            auto depois = nv.depois;
            std::sort(depois.begin(), depois.end());
            CHECK(depois == DeUmA(kElementos));
            for (size_t p = 0; p < nv.pivos.size(); ++p) {
                CHECK(nv.comparacoes[p] >= 1);
                CHECK(std::count(nv.finais.begin(), nv.finais.end(), nv.pivos[p]) == 1);
            }
            // Quem chegou ao lugar esta na casa dele - e nao sai mais.
            for (const int f : nv.finais) {
                CHECK(nv.depois[static_cast<size_t>(f - 1)] == f);
                finais.push_back(f);
            }
            for (int valor = 1; valor <= kElementos; ++valor) CHECK(nv.linha[static_cast<size_t>(valor - 1)] <= static_cast<int>(k) + 1);
        }
        std::sort(finais.begin(), finais.end());
        CHECK(finais == DeUmA(kElementos));
        profundidades.insert(o.niveis.size());
        primeirosPivos.insert(o.niveis.front().pivos);
    }
    // Pivo bom, recursao rasa; pivo ruim, funda: a ordenacao muda de luta para luta.
    CHECK(profundidades.size() > 2u);
    CHECK(primeirosPivos.size() > 4u);

    // Ate o pior caso cabe na fase, e a linha mais funda fica acima do aluno.
    const Degrau normal = DegrauDo(Dificuldade::Nivel::Normal);
    const Degrau dificil = DegrauDo(Dificuldade::Nivel::Dificil);
    CHECK(kAcender + normal.porNivel * static_cast<float>(kElementos - 1) + kOrdenado < Fase::kDuracao);
    CHECK(YDaLinha(kElementos - 1, 135.0f) < 746.0f - 120.0f);
    CHECK(XDaCasa(0, 0.0f, 800.0f) == doctest::Approx(50.0f));
    CHECK(dificil.porNivel < normal.porNivel);
    CHECK(dificil.tirosAMais >= normal.tirosAMais);
}

TEST_CASE("Paradigmas: a tabela da subsequencia comum, as ondas e o caminho de volta") {
    using namespace Paradigmas;
    const std::string algoritmo = "ALGORITMO";
    const std::string logaritmo = "LOGARITMO";
    CHECK(Tabela(algoritmo, logaritmo)[9][9] == 7);   // LGRITMO
    CHECK(Subsequencia(algoritmo, logaritmo).size() == 7u);
    CHECK(Casou(algoritmo, logaritmo, 1, 4));         // o A de ALGORITMO e o A de LOGARITMO
    CHECK_FALSE(Casou(algoritmo, logaritmo, 1, 1));
    CHECK_FALSE(Casou(algoritmo, logaritmo, 0, 0));

    REQUIRE_FALSE(Pares().empty());
    CHECK(std::string(Pares().front().a) == algoritmo);   // a piada de sala abre toda luta
    CHECK(std::string(Pares().front().b) == logaritmo);
    for (const Par& par : Pares()) {
        const std::string a = par.a;
        const std::string b = par.b;
        CAPTURE(a);
        CAPTURE(b);
        CHECK(a.size() <= 9u);   // a casa mostra de 0 a 9
        CHECK(b.size() <= 9u);
        const auto t = Tabela(a, b);
        const std::string comum = Subsequencia(a, b);
        CHECK(static_cast<int>(comum.size()) == t[a.size()][b.size()]);
        CHECK(EhSubsequencia(comum, a));
        CHECK(EhSubsequencia(comum, b));
        CHECK(comum.size() >= 3u);
        // O caminho de volta: so casas que casam, subindo na diagonal.
        const auto caminho = Caminho(a, b);
        CHECK(caminho.size() == comum.size());
        for (size_t k = 0; k < caminho.size(); ++k) {
            CHECK(Casou(a, b, caminho[k].first, caminho[k].second));
            if (k > 0) {
                CHECK(caminho[k].first < caminho[k - 1].first);
                CHECK(caminho[k].second < caminho[k - 1].second);
            }
        }
    }

    // As ondas: cada casa depende so de casas de ondas anteriores.
    const auto ondas = Ondas(9, 9);
    CHECK(ondas.size() == 17u);
    size_t casas = 0;
    for (size_t d = 0; d < ondas.size(); ++d) {
        for (const auto& [i, j] : ondas[d]) {
            CHECK(i + j == static_cast<int>(d) + 2);
            ++casas;
        }
    }
    CHECK(casas == 81u);

    // A ordem das tabelas: a primeira fixa, as outras mudam de luta para luta.
    std::set<std::vector<int>> ordens;
    for (std::uint32_t semente = 1; semente <= 10; ++semente) {
        Variacao::Sorteio s(semente);
        const auto ordem = OrdemDosPares(s);
        REQUIRE(ordem.size() == Pares().size());
        CHECK(ordem.front() == 0);
        auto ordenada = ordem;
        std::sort(ordenada.begin(), ordenada.end());
        for (size_t k = 0; k < ordenada.size(); ++k) CHECK(ordenada[k] == static_cast<int>(k));
        ordens.insert(ordem);
    }
    CHECK(ordens.size() > 5u);

    CHECK(CaraDaCasa(3, false) == "V3");
    CHECK(CaraDaCasa(7, true) == "C7");
    CHECK(CaraDaCasa(12, false) == "V9");
    // A tabela e centrada, e desce linha a linha.
    CHECK(LugarDaCasa(1, 1, 9, 600.0f, 100.0f).x + LugarDaCasa(1, 9, 9, 600.0f, 100.0f).x == doctest::Approx(1200.0f));
    CHECK(LugarDaCasa(2, 1, 9, 600.0f, 100.0f).y > LugarDaCasa(1, 1, 9, 600.0f, 100.0f).y);
    // A tabela mais larga, no lugar mais da ponta, fica dentro do campo - com a coluna das letras.
    CHECK(LugarDaCasa(1, 0, 9, kLugaresDaTabela.front() * 1200.0f, 100.0f).x - kLarguraDaCasa > 0.0f);
    CHECK(LugarDaCasa(1, 9, 9, kLugaresDaTabela.back() * 1200.0f, 100.0f).x + kLarguraDaCasa < 1200.0f);
    // A primeira tabela, preenchida e lida, cabe na fase.
    const Degrau normal = DegrauDo(Dificuldade::Nivel::Normal);
    CHECK(normal.porOnda * static_cast<float>(ondas.size()) + kPorCasaDoCaminho * 7.0f + kEntreTabelas < Fase::kDuracao);
    CHECK(DegrauDo(Dificuldade::Nivel::Dificil).porOnda < normal.porOnda);
}

// ---- Fase 3: o backtracking das rainhas ----

TEST_CASE("Rainhas: com a ordem natural, a busca das seis acha a primeira solucao em 56 passos") {
    using namespace Rainhas;
    const int n = 6;
    std::vector<std::vector<int>> ordens(static_cast<size_t>(n), std::vector<int>(static_cast<size_t>(n)));
    for (auto& o : ordens) std::iota(o.begin(), o.end(), 0);
    bool achou = false;
    const auto busca = Busca(ordens, 100000, &achou);
    CHECK(achou);
    CHECK(busca.size() == 56u);
    CHECK(std::count_if(busca.begin(), busca.end(), [](const Passo& p) { return p.coloca; }) == 31);
    CHECK(Voltas(busca, static_cast<int>(busca.size())) == 25);
    CHECK(NoTabuleiro(busca, static_cast<int>(busca.size()), n) == std::vector<int>{1, 3, 5, 0, 2, 4});
    // Com limite, ela para no meio, sem solucao.
    const auto curta = Busca(ordens, 10, &achou);
    CHECK(curta.size() == 10u);
    CHECK_FALSE(achou);
}

TEST_CASE("Rainhas: cada procura sorteada acha uma solucao valida dentro da faixa, e elas mudam de luta para luta") {
    using namespace Rainhas;
    for (const int n : kTamanhos) {
        std::set<std::vector<int>> solucoes;
        for (std::uint32_t semente = 1; semente <= 25; ++semente) {
            CAPTURE(n);
            CAPTURE(semente);
            Variacao::Sorteio s(semente * 7u + static_cast<std::uint32_t>(n));
            const Procura p = Sortear(s, n, kMinimoDePassos, kMaximoDePassos);
            CHECK(p.n == n);
            const int passos = static_cast<int>(p.passos.size());
            CHECK(passos >= kMinimoDePassos);
            CHECK(passos <= kMaximoDePassos);
            // A cada passo, nenhuma rainha de pe ataca outra, e a rainha nova entra na linha seguinte.
            int dePe = 0;
            for (int k = 1; k <= passos; ++k) {
                const Passo& passo = p.passos[static_cast<size_t>(k - 1)];
                if (passo.coloca) CHECK(passo.linha == dePe);
                else CHECK(passo.linha == dePe - 1);
                dePe += passo.coloca ? 1 : -1;
                const auto tab = NoTabuleiro(p.passos, k, n);
                for (int a = 0; a < n; ++a) {
                    for (int b = a + 1; b < n; ++b) {
                        const int ca = tab[static_cast<size_t>(a)];
                        const int cb = tab[static_cast<size_t>(b)];
                        if (ca >= 0 && cb >= 0) CHECK_FALSE(Ataca(a, ca, b, cb));
                    }
                }
            }
            // No fim, as n de pe: uma solucao. E houve backtracking de verdade.
            const auto fim = NoTabuleiro(p.passos, passos, n);
            CHECK(std::count(fim.begin(), fim.end(), -1) == 0);
            CHECK(Voltas(p.passos, passos) == (passos - n) / 2);
            CHECK(Voltas(p.passos, passos) > 0);
            solucoes.insert(fim);
        }
        CHECK(solucoes.size() > 3u);
    }
    std::set<int> tamanhos;
    for (std::uint32_t semente = 1; semente <= 30; ++semente) {
        Variacao::Sorteio s(semente);
        tamanhos.insert(SortearTamanho(s));
    }
    CHECK(tamanhos.size() == kTamanhos.size());
}

TEST_CASE("Rainhas: o ataque, as casas, as oito direcoes, e a busca mais longa cabe na fase") {
    using namespace Rainhas;
    CHECK(Ataca(0, 0, 3, 3));
    CHECK(Ataca(0, 4, 4, 0));
    CHECK(Ataca(2, 5, 2, 0));
    CHECK(Ataca(1, 4, 6, 4));
    CHECK_FALSE(Ataca(0, 0, 1, 2));
    const Vector2 primeira = Lugar(0, 0, 8, 0.0f, 0.0f, 800.0f, 400.0f);
    const Vector2 ultima = Lugar(7, 7, 8, 0.0f, 0.0f, 800.0f, 400.0f);
    CHECK(primeira.x == doctest::Approx(50.0f));
    CHECK(primeira.y == doctest::Approx(25.0f));
    CHECK(ultima.x == doctest::Approx(750.0f));
    CHECK(ultima.y == doctest::Approx(375.0f));
    const auto quadradas = Direcoes(100.0f, 100.0f);
    const std::array<float, 8> esperadas = {0.0f, 45.0f, 90.0f, 135.0f, 180.0f, 225.0f, 270.0f, 315.0f};
    for (size_t k = 0; k < 8; ++k) CHECK(quadradas[k] == doctest::Approx(esperadas[k]));
    // Casas largas: a diagonal do tiro passa pelo centro das casas da diagonal do tabuleiro.
    const auto largas = Direcoes(150.0f, 75.0f);
    CHECK(std::tan(largas[1] * 3.14159265f / 180.0f) == doctest::Approx(0.5f));

    for (const Dificuldade::Nivel nivel : {Dificuldade::Nivel::Normal, Dificuldade::Nivel::Dificil}) {
        const Degrau d = DegrauDo(nivel);
        CHECK(kPrimeiroPasso + d.porPasso * static_cast<float>(kMaximoDePassos) + d.aviso + kSolucaoNaTela < Fase::kDuracao);
        CHECK(d.aviso < d.entrePulsos);
    }
    CHECK(DegrauDo(Dificuldade::Nivel::Dificil).porPasso < DegrauDo(Dificuldade::Nivel::Normal).porPasso);
    CHECK(DegrauDo(Dificuldade::Nivel::Dificil).velocidade > DegrauDo(Dificuldade::Nivel::Normal).velocidade);
    CHECK(kRapidezDaSolucao > 1.0f);
}

// ---- O exame: o caixeiro viajante ----

TEST_CASE("Caixeiro: as cidades se espalham no mapa, e o lugar novo fica dentro dele e longe das outras") {
    using namespace Caixeiro;
    const float x = 70.0f, y = 140.0f, w = 1060.0f, h = 546.0f;
    for (std::uint32_t semente = 1; semente <= 20; ++semente) {
        CAPTURE(semente);
        Variacao::Sorteio s(semente);
        const auto cidades = Cidades(s, 8, x, y, w, h);
        REQUIRE(cidades.size() == 8u);
        float perto = 1.0e9f;
        for (size_t a = 0; a < cidades.size(); ++a) {
            CHECK(cidades[a].x >= x);
            CHECK(cidades[a].x <= x + w);
            CHECK(cidades[a].y >= y);
            CHECK(cidades[a].y <= y + h);
            for (size_t b = a + 1; b < cidades.size(); ++b) perto = std::min(perto, (cidades[a] - cidades[b]).Length());
        }
        CHECK(perto > 90.0f);   // nenhuma cidade em cima da outra
        const Vector2 novo = LugarNovo(s, cidades, 3, x, y, w, h);
        CHECK(novo.x >= x);
        CHECK(novo.x <= x + w);
        CHECK(novo.y >= y);
        CHECK(novo.y <= y + h);
        for (size_t k = 0; k < cidades.size(); ++k) if (k != 3) CHECK((novo - cidades[k]).Length() > 60.0f);
    }
}

TEST_CASE("Caixeiro: o vizinho mais proximo, e o 2-opt so encurta e termina numa rota sem cruzamento") {
    using namespace Caixeiro;
    // Um quadrado de lado 1: a volta mede 4, e a rota cruzada se desfaz numa troca.
    const std::vector<Vector2> q = {Vector2(0, 0), Vector2(1, 0), Vector2(1, 1), Vector2(0, 1)};
    CHECK(Comprimento(q, {0, 1, 2, 3}) == doctest::Approx(4.0f));
    CHECK(Melhoras(q, {0, 1, 2, 3}).empty());
    std::vector<int> cruzada = {0, 2, 1, 3};
    const auto trocas = Melhoras(q, cruzada);
    REQUIRE(trocas.size() == 1u);
    Aplicar(cruzada, trocas.front());
    CHECK(Comprimento(q, cruzada) == doctest::Approx(4.0f));

    int trocasFeitas = 0;
    for (std::uint32_t semente = 1; semente <= 20; ++semente) {
        CAPTURE(semente);
        Variacao::Sorteio s(semente);
        const auto cidades = Cidades(s, 8, 70.0f, 140.0f, 1060.0f, 546.0f);
        const int inicio = s.Inteiro(0, 7);
        std::vector<int> rota = VizinhoMaisProximo(cidades, inicio);
        REQUIRE(rota.size() == cidades.size());
        CHECK(rota.front() == inicio);
        // Cada passo vai para a mais perto das que faltam.
        for (size_t k = 0; k + 1 < rota.size(); ++k) {
            const Vector2& aqui = cidades[static_cast<size_t>(rota[k])];
            const float dada = (cidades[static_cast<size_t>(rota[k + 1])] - aqui).Length();
            for (size_t m = k + 1; m < rota.size(); ++m) CHECK(dada <= (cidades[static_cast<size_t>(rota[m])] - aqui).Length() + 1e-3f);
        }
        float comprimento = Comprimento(cidades, rota);
        for (int vez = 0; vez < 200; ++vez) {
            const auto melhoras = Melhoras(cidades, rota);
            if (melhoras.empty()) break;
            const Troca& t = melhoras[static_cast<size_t>(s.Inteiro(0, static_cast<int>(melhoras.size()) - 1))];
            CHECK(t.ganho > kGanhoMinimo);
            Aplicar(rota, t);
            const float depois = Comprimento(cidades, rota);
            CHECK(depois == doctest::Approx(comprimento - t.ganho).epsilon(1e-3));
            CHECK(depois < comprimento);
            comprimento = depois;
            ++trocasFeitas;
        }
        CHECK(Melhoras(cidades, rota).empty());
        auto ordenada = rota;
        std::sort(ordenada.begin(), ordenada.end());
        for (size_t k = 0; k < ordenada.size(); ++k) CHECK(ordenada[k] == static_cast<int>(k));
        // O otimo local do 2-opt nao tem aresta cruzando outra.
        const size_t n = rota.size();
        for (size_t i = 0; i < n; ++i) {
            for (size_t j = i + 2; j < n; ++j) {
                if (i == 0 && j == n - 1) continue;
                CHECK_FALSE(Cruzam(cidades[static_cast<size_t>(rota[i])], cidades[static_cast<size_t>(rota[i + 1])],
                                   cidades[static_cast<size_t>(rota[j])], cidades[static_cast<size_t>(rota[(j + 1) % n])]));
            }
        }
    }
    CHECK(trocasFeitas > 10);   // o guloso deixa o que melhorar
}

TEST_CASE("Caixeiro: o cruzamento, o cliente novo no lugar mais barato, e o tempo do exame") {
    using namespace Caixeiro;
    Vector2 onde;
    CHECK(Cruzam(Vector2(0, 0), Vector2(2, 2), Vector2(0, 2), Vector2(2, 0), &onde));
    CHECK(onde.x == doctest::Approx(1.0f));
    CHECK(onde.y == doctest::Approx(1.0f));
    CHECK_FALSE(Cruzam(Vector2(0, 0), Vector2(2, 0), Vector2(0, 1), Vector2(2, 1)));   // paralelas
    CHECK_FALSE(Cruzam(Vector2(0, 0), Vector2(1, 1), Vector2(1, 1), Vector2(2, 0)));   // so se tocam na ponta

    std::vector<Vector2> c = {Vector2(0, 0), Vector2(10, 0), Vector2(10, 10), Vector2(0, 10), Vector2(5, -1), Vector2(-1, 5)};
    const std::vector<int> rota = {0, 1, 2, 3};
    CHECK(OndeInserir(c, rota, 4) == 1);   // entre 0 e 1
    CHECK(OndeInserir(c, rota, 5) == 4);   // entre 3 e 0, no fim
    // E o mais barato de todos os lugares.
    for (const int nova : {4, 5}) {
        auto melhor = rota;
        melhor.insert(melhor.begin() + OndeInserir(c, rota, nova), nova);
        for (size_t k = 0; k <= rota.size(); ++k) {
            auto outra = rota;
            outra.insert(outra.begin() + static_cast<std::ptrdiff_t>(k), nova);
            CHECK(Comprimento(c, melhor) <= Comprimento(c, outra) + 1e-4f);
        }
    }

    const Degrau normal = DegrauDo(Dificuldade::Nivel::Normal);
    const Degrau dificil = DegrauDo(Dificuldade::Nivel::Dificil);
    CHECK(dificil.cidades > normal.cidades);
    CHECK(dificil.caixeiros > normal.caixeiros);
    CHECK(dificil.velocidade > normal.velocidade);
    CHECK(dificil.porTroca < normal.porTroca);
    // O vizinho mais proximo termina bem antes do primeiro cliente novo, e o ultimo chega na fase.
    for (const Degrau& d : {normal, dificil}) {
        CHECK(kComeco + d.porAresta * static_cast<float>(d.cidades) < kClientesNovos.front());
    }
    CHECK(std::is_sorted(kClientesNovos.begin(), kClientesNovos.end()));
    CHECK(kClientesNovos.back() + kMudanca < Fase::kDuracao);
}

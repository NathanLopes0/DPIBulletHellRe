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
        }
        sequencias.insert(sequencia);
    }
    CHECK(erros > 10);
    CHECK(desvios > 10);
    CHECK(sequencias.size() == 30u);   // cada luta, a sua torre
}

TEST_CASE("Hanoi: o tempo - o erro demora mais, o Dificil aperta, e o plano nunca acaba antes da fase") {
    using namespace Hanoi;
    const Degrau normal = DegrauDo(Dificuldade::Nivel::Normal);
    const Degrau dificil = DegrauDo(Dificuldade::Nivel::Dificil);
    CHECK(dificil.discos > normal.discos);
    CHECK(dificil.discos <= 6);   // a folha tem as cores de seis discos
    CHECK(dificil.chanceDeErro >= normal.chanceDeErro);
    CHECK(dificil.porLance < normal.porLance);
    CHECK(dificil.entreGotas < normal.entreGotas);
    CHECK(TirosNoPouso(1) == 0);   // o menor pousa quieto
    CHECK(TirosNoPouso(dificil.discos) == dificil.discos - 1);

    Lance vizinho;
    vizinho.disco = 1;
    vizinho.de = 0;
    vizinho.para = 1;
    Lance longe = vizinho;
    longe.para = 2;
    Lance erro = vizinho;
    erro.tipo = Tipo::Erro;
    CHECK(Duracao(longe, normal) > Duracao(vizinho, normal));
    CHECK(Duracao(erro, normal) == doctest::Approx(Duracao(vizinho, normal) * kIdaEVolta));
    CHECK(kBatida > 0.0f);
    CHECK(kBatida < 1.0f);

    for (const Degrau& d : {normal, dificil}) {
        CAPTURE(d.discos);
        // O Arroyo planeja 64 lances: sobram para os 20 s, com qualquer sorte.
        Variacao::Sorteio s(5u);
        const Plano p = Planejar(s, d.discos, d.chanceDeErro, 64);
        const auto inicios = Inicios(p, d);
        REQUIRE(inicios.size() == p.lances.size());
        CHECK(inicios.front() == doctest::Approx(kPrimeiroLance));
        CHECK(std::is_sorted(inicios.begin(), inicios.end()));
        CHECK(inicios.back() > Fase::kDuracao);
    }
    // No Normal, sem erro, a primeira torre fica pronta dentro da fase: o aluno ve o algoritmo dar certo.
    for (std::uint32_t semente = 1; semente <= 10; ++semente) {
        Variacao::Sorteio s(semente);
        const Plano p = Planejar(s, normal.discos, 0.0f, Minimo(normal.discos));
        const auto inicios = Inicios(p, normal);
        REQUIRE(p.lances.back().completou);
        CHECK(inicios.back() + Duracao(p.lances.back(), normal) < Fase::kDuracao);
    }
}

TEST_CASE("Hanoi: a geometria - os pinos, as contas do disco e o arco do lance") {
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
    CHECK(static_cast<float>(Contas(6)) * kLarguraDaConta < XDoPino(1, 0.0f, 1200.0f) - XDoPino(0, 0.0f, 1200.0f));
    CHECK(YNaAltura(1, 500.0f) < YNaAltura(0, 500.0f));
    // O arco sai do pino, passa no alto a meio caminho e chega no outro.
    const Vector2 de(200.0f, 400.0f);
    const Vector2 para(1000.0f, 380.0f);
    CHECK((NoArco(de, para, 150.0f, 0.0f) - de).Length() < 1e-3f);
    CHECK((NoArco(de, para, 150.0f, 1.0f) - para).Length() < 1e-3f);
    const Vector2 meio = NoArco(de, para, 150.0f, 0.5f);
    CHECK(meio.y == doctest::Approx(150.0f));
    CHECK(meio.x == doctest::Approx(600.0f));
    for (int k = 1; k < 10; ++k) CHECK(NoArco(de, para, 150.0f, 0.1f * static_cast<float>(k)).y < de.y);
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

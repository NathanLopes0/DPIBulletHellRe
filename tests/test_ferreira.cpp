//
// O Lucas Ferreira (INF 216 - Projeto e Implementacao de Jogos Digitais): a camada pura das quatro provas.
//

#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "../Source/Attacks/Fase.h"
#include "../Source/Attacks/JogosDigitais.h"
#include "../Source/Interface/Pausa.h"
#include "../Source/Regras/Nota.h"
#include "../Source/Regras/Nota.h"
#include "../Source/Regras/PontoExtra.h"
#include "../Source/Regras/Plataforma.h"

namespace {

    /// O campo da batalha: 1200 x 800 menos a faixa da nota.
    const JogosDigitais::Campo kCampo{0.0f, 0.0f, 1200.0f, 746.0f};
    /// O aluno: o desenho de 64 px (o centro para a um desenho da borda) e o colisor de 6,4 px.
    constexpr float kChao = 64.0f;
    constexpr float kPes = 32.0f;
    constexpr float kRaioDoAluno = 6.4f;
    /// O raio do colisor de uma peca de 28 px (colisorDivisor 2.0) e o de um tiro de 20 px (2.6).
    constexpr float kRaioDaPeca = 14.0f;
    constexpr float kRaioDoTiro = 20.0f / 2.6f;

    template <std::size_t N>
    void ConferirEtapas(const std::array<float, N>& d, const float duracao) {
        float soma = 0.0f;
        for (const float x : d) soma += x;
        CHECK(soma == doctest::Approx(duracao));
        CHECK(JogosDigitais::Etapa(d, 0.0f) == 0);
        float inicio = 0.0f;
        for (std::size_t k = 0; k < N; ++k) {
            CHECK(JogosDigitais::Etapa(d, inicio + 0.01f) == static_cast<int>(k));
            CHECK(JogosDigitais::Etapa(d, inicio + d[k] - 0.01f) == static_cast<int>(k));
            CHECK(JogosDigitais::NaEtapa(d, inicio + d[k] / 2.0f) == doctest::Approx(d[k] / 2.0f));
            inicio += d[k];
        }
        CHECK(JogosDigitais::Etapa(d, 999.0f) == static_cast<int>(N) - 1);
    }

    /// As notas da fileira 'fileira' no volume 'volume', em blocos: a forma de cada nota e 'formas'
    /// (bit k: a nota k e de semicolcheias).
    std::vector<Vector2> BlocosDaFileira(const float volume, const int fileira, const unsigned formas) {
        using namespace HudHostil;
        std::vector<Vector2> blocos;
        unsigned k = 0;
        for (const float x : NotasDaFileira(kCampo, fileira)) {
            const int forma = static_cast<int>((formas >> k++) & 1u);
            for (const Vector2& b : BlocosDaNota(forma, Vector2(x, 0.0f), LadoDoBloco(volume))) blocos.push_back(b);
        }
        return blocos;
    }

    /// Se o aluno atravessa a fileira de cima para baixo: o centro dele anda de 2 em 2 px entre
    /// 'margem' e a outra borda do campo, sem encostar o colisor (kRaioDoAluno) no de nenhum bloco - o
    /// de um bloco de lado L e L / 2,2 (o colisorDivisor do quadro de 16 px das notas).
    bool AtravessaAFileira(const std::vector<Vector2>& blocos, const float lado, const float margem) {
        constexpr float kPasso = 2.0f;
        const float alcance = lado / 2.2f + kRaioDoAluno;
        const float x0 = kCampo.x + margem;
        const float x1 = kCampo.x + kCampo.w - margem;
        const float meia = 0.5f * static_cast<float>(HudHostil::kAlturaDaNota) * lado + alcance + 2.0f * kPasso;
        const int nx = static_cast<int>((x1 - x0) / kPasso) + 1;
        const int ny = static_cast<int>(2.0f * meia / kPasso) + 1;
        std::vector<char> livre(static_cast<size_t>(nx * ny), 1);
        for (const Vector2& b : blocos) {
            const int i0 = std::max(0, static_cast<int>(std::floor((b.x - alcance - x0) / kPasso)));
            const int i1 = std::min(nx - 1, static_cast<int>(std::ceil((b.x + alcance - x0) / kPasso)));
            const int j0 = std::max(0, static_cast<int>(std::floor((b.y - alcance + meia) / kPasso)));
            const int j1 = std::min(ny - 1, static_cast<int>(std::ceil((b.y + alcance + meia) / kPasso)));
            for (int j = j0; j <= j1; ++j) {
                for (int i = i0; i <= i1; ++i) {
                    const Vector2 p(x0 + static_cast<float>(i) * kPasso, -meia + static_cast<float>(j) * kPasso);
                    if ((p - b).LengthSq() < alcance * alcance) livre[static_cast<size_t>(j * nx + i)] = 0;
                }
            }
        }
        std::vector<int> fila;
        std::vector<char> visto(livre.size(), 0);
        for (int i = 0; i < nx; ++i) {
            if (livre[static_cast<size_t>(i)]) {
                visto[static_cast<size_t>(i)] = 1;
                fila.push_back(i);
            }
        }
        for (size_t k = 0; k < fila.size(); ++k) {
            const int i = fila[k] % nx, j = fila[k] / nx;
            if (j == ny - 1) return true;
            const int vizinhos[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
            for (const auto& d : vizinhos) {
                const int a = i + d[0], b = j + d[1];
                if (a < 0 || a >= nx || b < 0 || b >= ny) continue;
                const auto n = static_cast<size_t>(b * nx + a);
                if (!livre[n] || visto[n]) continue;
                visto[n] = 1;
                fila.push_back(b * nx + a);
            }
        }
        return false;
    }
}

TEST_CASE("JogosDigitais: as fases dele duram o dobro - a das regras, mais -, e as etapas somam a fase") {
    using JogosDigitais::DuracaoDa;
    CHECK(JogosDigitais::kDuracaoDaFase == doctest::Approx(2.0f * Fase::kDuracao));
    CHECK(RegrasTrocadas::kDuracaoDaFase > JogosDigitais::kDuracaoDaFase);
    ConferirEtapas(HudHostil::kDuracoes, DuracaoDa(HudHostil::kFase));
    ConferirEtapas(Gravidade::kDuracoes, DuracaoDa(Gravidade::kFase));
    ConferirEtapas(RegrasTrocadas::kDuracoes, DuracaoDa(RegrasTrocadas::kFase));
    ConferirEtapas(Lancamento::kDuracoes, DuracaoDa(Lancamento::kFase));
    CHECK(DuracaoDa(HudHostil::kFase) == doctest::Approx(HudHostil::kDuracaoDaFase));
    CHECK(HudHostil::kDuracaoDaFase > JogosDigitais::kDuracaoDaFase);   // a etapa da camera
    CHECK(DuracaoDa(RegrasTrocadas::kFase) == doctest::Approx(RegrasTrocadas::kDuracaoDaFase));
    CHECK(DuracaoDa(Lancamento::kFase) == doctest::Approx(Lancamento::kDuracaoDaFase));
    // Quatro provas, quatro fases do jogo.
    std::set<std::string> fases = {HudHostil::kFase, Gravidade::kFase, RegrasTrocadas::kFase, Lancamento::kFase};
    CHECK(fases.size() == 4u);
}

// ---- A interface: a abertura ----

TEST_CASE("HudHostil: a abertura tira o numero da placa, leva ao professor, reescreve para 100 e devolve") {
    using namespace HudHostil;
    const Vector2 placa(600.0f, 770.0f), professor(600.0f, 80.0f);
    // Tudo cabe na etapa, com um respiro antes de a luta comecar.
    CHECK(kNotaEditada < kDuracoes[kEtapaDaAbertura] - 0.3f);
    const NumeroDaAbertura antes = NumeroEm(0.1f, placa, professor, 40.0f);
    CHECK(antes.momento == Momento::NaPlaca);
    CHECK((antes.onde - placa).Length() < 0.01f);
    CHECK(antes.valor == doctest::Approx(40.0f));
    // No caminho ele sobe em arco e cresce; perto do professor, chega ao tamanho dele.
    const NumeroDaAbertura indo = NumeroEm(kTremeNaPlaca + kVaiAteEle / 2.0f, placa, professor, 40.0f);
    CHECK(indo.momento == Momento::Indo);
    CHECK(indo.onde.y < placa.y);
    CHECK(indo.tamanho > 1.0f);
    CHECK(indo.tamanho < kTamanhoNoProfessor);
    // Reescrevendo: vai de 40 a 100, sem voltar, em numeros inteiros.
    CHECK(kNotaDaAbertura == doctest::Approx(Nota::kNotaMaxima));
    float anterior = 39.0f;
    for (float te = kTremeNaPlaca + kVaiAteEle; te < kTremeNaPlaca + kVaiAteEle + kReescreve; te += 0.05f) {
        const NumeroDaAbertura n = NumeroEm(te, placa, professor, 40.0f);
        CHECK(n.momento == Momento::Reescrevendo);
        CHECK(n.valor >= anterior);
        CHECK(n.valor <= kNotaDaAbertura);
        CHECK(n.valor == doctest::Approx(std::round(n.valor)));
        CHECK(n.onde.y > professor.y);   // embaixo dele, a vista
        anterior = n.valor;
    }
    const NumeroDaAbertura volta = NumeroEm(kNotaEditada - kVoltaAPlaca / 2.0f, placa, professor, 40.0f);
    CHECK(volta.momento == Momento::Voltando);
    CHECK(volta.valor == doctest::Approx(kNotaDaAbertura));
    const NumeroDaAbertura fim = NumeroEm(kNotaEditada + 0.01f, placa, professor, 40.0f);
    CHECK(fim.momento == Momento::Devolvido);
    CHECK((fim.onde - placa).Length() < 0.01f);
    CHECK(fim.valor == doctest::Approx(100.0f));
    // Sem saltos: de quadro em quadro, o numero anda pouco.
    Vector2 onde = NumeroEm(0.0f, placa, professor, 40.0f).onde;
    for (float te = 0.016f; te < kNotaEditada + 0.1f; te += 0.016f) {
        const Vector2 agora = NumeroEm(te, placa, professor, 40.0f).onde;
        CHECK((agora - onde).Length() < 40.0f);
        onde = agora;
    }
    // Com qualquer nota de chegada, o numero devolvido e 100.
    CHECK(NumeroEm(kNotaEditada + 1.0f, placa, professor, 5.0f).valor == doctest::Approx(100.0f));
}

TEST_CASE("HudHostil: o 100 da abertura fica na placa, e o primeiro acerto da barra, que nao tem vao, leva a 15") {
    using namespace HudHostil;
    // O numero volta a placa ainda na abertura, e a barra sai dela na etapa seguinte.
    CHECK(kNotaEditada < kDuracoes[kEtapaDaAbertura]);
    CHECK(kEtapaDaBarraDeitada == kEtapaDaAbertura + 1);
    CHECK(kNotaDaAbertura == doctest::Approx(Nota::kNotaMaxima));
    // Com o 100 na placa, a barra em campo e cheia de ponta a ponta: nao ha por onde passar.
    for (int n = 1; n <= 60; ++n) CHECK(Cheios(kNotaDaAbertura, n) == n);
    // Depois, com 15, ela e quase toda vazia.
    CHECK(kNotaDoPrimeiroAcerto == doctest::Approx(15.0f));
    CHECK(Cheios(kNotaDoPrimeiroAcerto, 40) <= 6);
    // A folga (o outro da dupla) e curta: a barra deitada segue machucando depois dela.
    CHECK(kFolgaDoPrimeiroAcerto > 0.3f);
    CHECK(kFolgaDoPrimeiroAcerto < kDuracoes[kEtapaDaBarraDeitada] / 4.0f);
}

TEST_CASE("HudHostil: a barra enche ate a nota, e com 100 nao ha por onde passar") {
    using namespace HudHostil;
    CHECK(Cheios(0.0f, 40) == 0);
    CHECK(Cheios(50.0f, 40) == 20);
    CHECK(Cheios(100.0f, 40) == 40);            // impossivel escapar
    CHECK(Cheios(99.99f, 40) == 39);            // o teto de quem ja foi acertado deixa um segmento
    CHECK(Cheios(250.0f, 40) == 40);
    CHECK(Cheios(-3.0f, 40) == 0);
    CHECK(Cheios(50.0f, 0) == 0);
    for (int n = 0; n < 100; n += 7) CHECK(Cheios(static_cast<float>(n), 40) <= Cheios(static_cast<float>(n + 7), 40));
    int normal = 0, espelhada = 0;
    for (int k = 0; k < 40; ++k) {
        normal += Cheio(k, 40, 30.0f, false) ? 1 : 0;
        espelhada += Cheio(k, 40, 30.0f, true) ? 1 : 0;
    }
    CHECK(normal == 12);
    CHECK(espelhada == 12);
    CHECK(Cheio(0, 40, 30.0f, false));
    CHECK_FALSE(Cheio(39, 40, 30.0f, false));
    CHECK(Cheio(39, 40, 30.0f, true));
    CHECK_FALSE(Cheio(0, 40, 30.0f, true));
    CHECK_FALSE(Cheio(-1, 40, 100.0f, false));
    CHECK_FALSE(Cheio(40, 40, 100.0f, false));
}

TEST_CASE("HudHostil: a varredura vai e volta, e a barra espelha antes de cada passada") {
    using namespace HudHostil;
    const float ida = 2.5f;
    CHECK(NaVarredura(-0.5f, ida).parada);
    CHECK(NaVarredura(-0.5f, ida).onde == doctest::Approx(0.0f));
    CHECK_FALSE(NaVarredura(-0.5f, ida).espelhada);
    const Varredura meio = NaVarredura(ida / 2.0f, ida);
    CHECK(meio.onde == doctest::Approx(0.5f));
    CHECK(meio.passada == 0);
    CHECK_FALSE(meio.parada);
    CHECK_FALSE(meio.espelhada);
    const Varredura descanso = NaVarredura(ida + kPausaDaBarra / 2.0f, ida);
    CHECK(descanso.parada);
    CHECK(descanso.onde == doctest::Approx(1.0f));
    CHECK(descanso.espelhada);
    const Varredura volta = NaVarredura(ida + kPausaDaBarra + ida / 4.0f, ida);
    CHECK(volta.passada == 1);
    CHECK(volta.onde == doctest::Approx(0.75f));
    CHECK(volta.espelhada);
    // As passadas enchem a etapa, e o Dificil passa mais vezes, mais rapido.
    const Degrau n = DegrauDo(Dificuldade::Nivel::Normal), d = DegrauDo(Dificuldade::Nivel::Dificil);
    CHECK(d.passadasDeitada > n.passadasDeitada);
    CHECK(d.passadasDePe > n.passadasDePe);
    CHECK(IdaDeitada(d) < IdaDeitada(n));
    CHECK(IdaDePe(d) < IdaDePe(n));
    CHECK(IdaDePe(d) > 1.0f);
}

TEST_CASE("HudHostil: a barra sai do rodape, varre o campo deitada, gira, varre de pe e volta - sem saltos") {
    using namespace HudHostil;
    const Vector2 encaixe(600.0f, 760.0f);
    const float noEncaixe = 1120.0f;
    for (const Dificuldade::Nivel nivel : {Dificuldade::Nivel::Normal, Dificuldade::Nivel::Dificil}) {
        const Degrau g = DegrauDo(nivel);
        // No comeco ela ainda esta no rodape, tremendo, e nao machuca.
        const PoseDaBarra comeco = Pose(kEtapaDaBarraDeitada, 0.0f, kCampo, encaixe, noEncaixe, g);
        CHECK(comeco.noEncaixe);
        CHECK_FALSE(comeco.perigo);
        CHECK((comeco.centro - encaixe).Length() < 1.0f);
        CHECK(comeco.comprimento == doctest::Approx(noEncaixe));
        // Arrancada ate o alto, do tamanho do campo, ainda sem machucar.
        const PoseDaBarra alto = Pose(kEtapaDaBarraDeitada, kTremorDaBarra + kArrancadaDaBarra, kCampo, encaixe, noEncaixe, g);
        CHECK(alto.centro.y == doctest::Approx(kCampo.y + kRecuoDaBarra));
        CHECK(alto.comprimento == doctest::Approx(kCampo.w));

        Vector2 antes = comeco.centro;
        float menorY = 1e9f, maiorY = -1e9f, menorX = 1e9f, maiorX = -1e9f;
        int espelhos = 0;
        bool espelhoAntes = false;
        for (const int etapa : {kEtapaDaBarraDeitada, kEtapaDaBarraDePe}) {
            for (float te = 0.0f; te <= kDuracoes[static_cast<size_t>(etapa)]; te += 0.016f) {
                const PoseDaBarra p = Pose(etapa, te, kCampo, encaixe, noEncaixe, g);
                CAPTURE(etapa);
                CAPTURE(te);
                // Nada de salto: nem dentro da etapa nem na troca de uma para a outra.
                CHECK((p.centro - antes).Length() < 40.0f);
                antes = p.centro;
                if (p.espelhada != espelhoAntes) ++espelhos;
                espelhoAntes = p.espelhada;
                if (!p.perigo) continue;
                // Machucando, ela esta inteira no campo, no tamanho dele.
                if (etapa == kEtapaDaBarraDeitada) {
                    CHECK(p.angulo == doctest::Approx(0.0f));
                    CHECK(p.comprimento == doctest::Approx(kCampo.w));
                    menorY = std::min(menorY, p.centro.y);
                    maiorY = std::max(maiorY, p.centro.y);
                } else {
                    CHECK(p.angulo == doctest::Approx(-90.0f));
                    CHECK(p.comprimento == doctest::Approx(kCampo.h));
                    menorX = std::min(menorX, p.centro.x);
                    maiorX = std::max(maiorX, p.centro.x);
                }
            }
        }
        // Deitada, ela passa do alto ao pe do campo; de pe, de um lado ao outro - onde o aluno nao
        // chega, nas pontas.
        CHECK(menorY < kCampo.y + kChao - kRaioDaPeca - kRaioDoAluno);
        CHECK(maiorY > kCampo.y + kCampo.h - kChao + kRaioDaPeca + kRaioDoAluno);
        CHECK(menorX < kCampo.x + kChao - kRaioDaPeca - kRaioDoAluno);
        CHECK(maiorX > kCampo.x + kCampo.w - kChao + kRaioDaPeca + kRaioDoAluno);
        // Espelha a cada passada.
        CHECK(espelhos >= g.passadasDeitada + g.passadasDePe - 2);
        // E volta ao rodape no fim.
        const PoseDaBarra fim = Pose(kEtapaDaBarraDePe, kDuracoes[kEtapaDaBarraDePe], kCampo, encaixe, noEncaixe, g);
        CHECK(fim.noEncaixe);
        CHECK_FALSE(fim.perigo);
        CHECK((fim.centro - encaixe).Length() < 1.0f);
        CHECK(fim.comprimento == doctest::Approx(noEncaixe));
        CHECK(std::fabs(std::fmod(std::fabs(fim.angulo), 180.0f)) < 0.01f);
    }
}

TEST_CASE("HudHostil: a barra quebrada vira cacos que caem, e a nota so e zero no fim da quebra") {
    using namespace HudHostil;
    const Degrau g = DegrauDo(Dificuldade::Nivel::Normal);
    const Vector2 encaixe(600.0f, 760.0f);
    const PoseDaBarra deitada = Pose(kEtapaDaBarraDeitada, kTremorDaBarra + kArrancadaDaBarra + 1.0f, kCampo, encaixe, 1120.0f, g);
    REQUIRE(deitada.perigo);
    const int n = static_cast<int>(deitada.comprimento / kSegmento);
    const float nota = 37.0f;
    const std::vector<Caco> cacos = Cacos(deitada, n, nota);
    REQUIRE(cacos.size() == static_cast<size_t>(n * kCacosPorSegmento));
    // Os cheios sao os do pedaco cheio da barra; nascem em cima dela e saem para os dois lados.
    int cheios = 0, paraCima = 0, paraBaixo = 0;
    for (const Caco& c : cacos) {
        cheios += c.cheio ? 1 : 0;
        CHECK(std::fabs(c.onde.y - deitada.centro.y) < kSegmento);
        CHECK(c.lado > 0.0f);
        (c.velocidade.y < 0.0f ? paraCima : paraBaixo) += 1;
    }
    CHECK(cheios == Cheios(nota, n) * kCacosPorSegmento);
    CHECK(paraCima > 0);
    CHECK(paraBaixo > 0);
    // A mesma barra quebra igual.
    CHECK(Cacos(deitada, n, nota)[5].velocidade.x == doctest::Approx(cacos[5].velocidade.x));
    // E todos caem: no fim da quebra, cada um esta mais baixo do que nasceu.
    for (const Caco& c : cacos) CHECK(OndeDoCaco(c, kQuebraDaBarra).y > c.onde.y);
    CHECK(OndeDoCaco(cacos[0], 0.0f).x == doctest::Approx(cacos[0].onde.x));

    // A nota escorre sem chegar a zero, e chega a zero so quando a quebra acaba.
    float antes = NotaNaQuebra(nota, 0.0f);
    CHECK(antes == doctest::Approx(nota));
    for (float t = 0.016f; t < kQuebraDaBarra; t += 0.016f) {
        const float agora = NotaNaQuebra(nota, t);
        CAPTURE(t);
        CHECK(agora > 0.0f);
        CHECK(agora <= antes);
        CHECK_FALSE(QuebraAcabou(t));
        antes = agora;
    }
    // Antes do fim ela ja e quase nada, para a faixa mostrar o zero.
    CHECK(NotaNaQuebra(nota, kQuebraDaBarra * kEscorreAte) < 0.05f);
    CHECK(QuebraAcabou(kQuebraDaBarra));
    CHECK(NotaNaQuebra(nota, kQuebraDaBarra) == 0.0f);
    CHECK(std::string(kFraseDaNotaDestruida).find("destruiu") != std::string::npos);
}

TEST_CASE("HudHostil: os segmentos cobrem a barra de ponta a ponta, e de pe ela enche de baixo") {
    using namespace HudHostil;
    const Degrau g = DegrauDo(Dificuldade::Nivel::Normal);
    const Vector2 encaixe(600.0f, 760.0f);
    const PoseDaBarra dePe = Pose(kEtapaDaBarraDePe, kGiroDaBarra + kRespiroDaBarra + 0.5f, kCampo, encaixe, 1120.0f, g);
    REQUIRE(dePe.perigo);
    const int n = static_cast<int>(dePe.comprimento / kSegmento);
    const Vector2 primeiro = CentroDoSegmento(dePe, 0, n);
    const Vector2 ultimo = CentroDoSegmento(dePe, n - 1, n);
    CHECK(primeiro.y > ultimo.y);                 // o 0 e o de baixo
    CHECK(std::fabs(primeiro.x - ultimo.x) < 0.5f);
    CHECK((ultimo - primeiro).Length() == doctest::Approx(static_cast<float>(n - 1) * kSegmento).epsilon(1e-3));
    CHECK(primeiro.y < kCampo.y + kCampo.h);
    CHECK(ultimo.y > kCampo.y);
    const PoseDaBarra deitada = Pose(kEtapaDaBarraDeitada, 5.0f, kCampo, encaixe, 1120.0f, g);
    const int m = static_cast<int>(deitada.comprimento / kSegmento);
    CHECK(CentroDoSegmento(deitada, 0, m).x < CentroDoSegmento(deitada, m - 1, m).x);
}

// ---- A interface: o inimigo e a IA dele ----

TEST_CASE("IaDoInimigo: o corpo e um fantasma com dois olhos, simetrico e do tamanho dito") {
    using namespace IaDoInimigo;
    const auto blocos = LugaresDosBlocos();
    const auto olhos = LugaresDosOlhos();
    CHECK(blocos.size() == 38u);
    REQUIRE(olhos.size() == 2u);
    // Os olhos na mesma altura, um de cada lado do meio, na metade de cima.
    CHECK(olhos[0].y == doctest::Approx(olhos[1].y));
    CHECK(olhos[0].x == doctest::Approx(-olhos[1].x));
    CHECK(olhos[0].y < 0.0f);
    // Cada bloco dentro do corpo, sem dois no mesmo lugar, e o corpo espelhado.
    std::set<std::pair<int, int>> lugares;
    for (const Vector2& b : blocos) {
        CHECK(std::fabs(b.x) <= kMeiaLargura - kBloco / 2.0f + 0.01f);
        CHECK(std::fabs(b.y) <= kMeiaAltura - kBloco / 2.0f + 0.01f);
        lugares.insert({static_cast<int>(std::lround(b.x)), static_cast<int>(std::lround(b.y))});
    }
    CHECK(lugares.size() == blocos.size());
    for (const Vector2& b : blocos) CHECK(lugares.count({static_cast<int>(std::lround(-b.x)), static_cast<int>(std::lround(b.y))}) == 1);
    // Gigante: o dobro do aluno (o desenho dele tem 64 px).
    CHECK(2.0f * kMeiaLargura > 2.0f * 64.0f);
    // A cupula: a linha de cima e mais estreita que a do meio.
    float larguraDeCima = 0.0f, larguraDoMeio = 0.0f;
    for (const Vector2& b : blocos) {
        if (b.y < -kMeiaAltura + kBloco) larguraDeCima = std::max(larguraDeCima, std::fabs(b.x));
        if (std::fabs(b.y) < 1.0f) larguraDoMeio = std::max(larguraDoMeio, std::fabs(b.x));
    }
    CHECK(larguraDeCima < larguraDoMeio);
    // A barra: quatro pes, nas colunas pares, que ondulam - cada um ao contrario do vizinho.
    std::vector<int> pes;
    for (const Vector2& b : blocos) {
        if (NaBarra(b)) pes.push_back(Coluna(b));
    }
    std::sort(pes.begin(), pes.end());
    CHECK(pes == std::vector<int>{0, 2, 4, 6});
    for (const float t : {0.13f, 0.7f, 1.9f}) {
        CHECK(std::fabs(Onda(0, t)) <= kOnda + 1e-4f);
        CHECK(Onda(0, t) == doctest::Approx(-Onda(2, t)).epsilon(0.001));
        CHECK(Onda(2, t) == doctest::Approx(-Onda(4, t)).epsilon(0.001));
        CHECK(std::fabs(Flutua(t)) <= kFlutua + 1e-4f);
    }
    CHECK(Coluna(Vector2(0.0f, 0.0f)) == kColunas / 2);
    CHECK_FALSE(NaBarra(Vector2(0.0f, 0.0f)));
}

TEST_CASE("IaDoInimigo: nasce, patrulha, ve o aluno, avisa, persegue cada vez mais rapido e desiste de longe") {
    using namespace IaDoInimigo;
    const Degrau g = DegrauDo(Dificuldade::Nivel::Normal);
    Ia ia;
    Percepcao longe;
    longe.distancia = 900.0f;
    longe.blocos = 35;
    CHECK_FALSE(Machuca(ia.estado));   // nascendo, os blocos ainda se juntam
    CHECK(Rapidez(ia, g) == doctest::Approx(0.0f));
    for (float t = 0.0f; t < kNascendo + 0.05f; t += 0.05f) Passo(ia, longe, 0.05f, g);
    CHECK(ia.estado == Estado::Patrulha);
    CHECK(Machuca(ia.estado));
    CHECK(Rapidez(ia, g) == doctest::Approx(g.ronda));
    // O aluno entra no raio de visao: alerta, parado, e entao a perseguicao.
    Percepcao perto = longe;
    perto.distancia = g.raioDeVisao - 10.0f;
    CHECK(Passo(ia, perto, 0.016f, g));
    CHECK(ia.estado == Estado::Alerta);
    CHECK(Rapidez(ia, g) == doctest::Approx(0.0f));
    for (float t = 0.0f; t < kAlerta + 0.05f; t += 0.05f) Passo(ia, perto, 0.05f, g);
    CHECK(ia.estado == Estado::Persegue);
    const float comeco = Rapidez(ia, g);
    CHECK(comeco == doctest::Approx(g.persegue).epsilon(0.02));
    for (int k = 0; k < 400; ++k) Passo(ia, perto, 0.05f, g);
    CHECK(Rapidez(ia, g) > comeco);
    CHECK(Rapidez(ia, g) == doctest::Approx(g.maxima));
    CHECK(g.maxima < 300.0f);   // o aluno sempre e mais rapido
    // Longe por pouco tempo nao basta; longe por kParaPerder, ele desiste.
    Percepcao fora = longe;
    fora.distancia = g.raioDePerder + 20.0f;
    Passo(ia, fora, kParaPerder / 2.0f, g);
    Passo(ia, perto, 0.05f, g);
    Passo(ia, fora, kParaPerder / 2.0f, g);
    CHECK(ia.estado == Estado::Persegue);
    for (float t = 0.0f; t < kParaPerder + 0.1f; t += 0.05f) Passo(ia, fora, 0.05f, g);
    CHECK(ia.estado == Estado::Patrulha);
    // Quem acerta o aluno recua para a ronda: nao fica em cima dele.
    Ia caca;
    caca.estado = Estado::Persegue;
    Percepcao acertou = perto;
    acertou.acertouOAluno = true;
    CHECK(Passo(caca, acertou, 0.016f, g));
    CHECK(caca.estado == Estado::Patrulha);
    // No recuo, ele nao ve o aluno colado nele; passado o recuo, ve.
    for (float t = 0.0f; t < kRecuo - 0.2f; t += 0.05f) Passo(caca, perto, 0.05f, g);
    CHECK(caca.estado == Estado::Patrulha);
    for (float t = 0.0f; t < 0.4f; t += 0.05f) Passo(caca, perto, 0.05f, g);
    CHECK(caca.estado == Estado::Alerta);
    CHECK(kRecuo < kRondaCansa);
    // Fugindo, encostar no aluno nao e acerto (os blocos sao moeda).
    Ia fugindo;
    fugindo.estado = Estado::Fugindo;
    fugindo.susto = g.susto;
    Passo(fugindo, acertou, 0.016f, g);
    CHECK(fugindo.estado == Estado::Fugindo);
    // A ronda que nao ve ninguem cansa e vira alerta assim mesmo: ele nao fica parado para sempre.
    Ia ronda;
    ronda.estado = Estado::Patrulha;
    float quando = -1.0f;
    for (float t = 0.0f; t < kRondaCansa + 0.5f && quando < 0.0f; t += 0.05f) {
        Passo(ronda, longe, 0.05f, g);
        if (ronda.estado == Estado::Alerta) quando = t + 0.05f;
    }
    CHECK(quando == doctest::Approx(kRondaCansa).epsilon(0.03));
}

TEST_CASE("IaDoInimigo: o tiro no olho atordoa, o power-up faz fugir, e pegar o ultimo bloco o derrota") {
    using namespace IaDoInimigo;
    const Degrau g = DegrauDo(Dificuldade::Nivel::Normal);
    Ia ia;
    ia.estado = Estado::Persegue;
    Percepcao p;
    p.distancia = 200.0f;
    p.blocos = 35;
    // O olho: atordoado e parado, e depois volta a perseguir.
    Percepcao olho = p;
    olho.olhoAtingido = true;
    CHECK(Passo(ia, olho, 0.016f, g));
    CHECK(ia.estado == Estado::Atordoado);
    CHECK(Rapidez(ia, g) == doctest::Approx(0.0f));
    CHECK(Machuca(ia.estado));   // atordoado, o corpo ainda machuca
    for (float t = 0.0f; t < g.atordoado + 0.05f; t += 0.05f) Passo(ia, p, 0.05f, g);
    CHECK(ia.estado == Estado::Persegue);
    // O power-up: ele foge, os blocos nao machucam, e no fim piscam.
    Percepcao poder = p;
    poder.pegouOPoder = true;
    CHECK(Passo(ia, poder, 0.016f, g));
    CHECK(ia.estado == Estado::Fugindo);
    CHECK_FALSE(Machuca(ia.estado));
    CHECK(Rapidez(ia, g) == doctest::Approx(g.foge));
    CHECK_FALSE(Pisca(ia, 0.05f));
    // O olho nao atordoa quem ja foge.
    Passo(ia, olho, 0.016f, g);
    CHECK(ia.estado == Estado::Fugindo);
    // O susto de fora (a inversao das regras) dura o que ela manda, e nao o do power-up.
    {
        Ia invertida;
        invertida.estado = Estado::Persegue;
        Percepcao inversao = p;
        inversao.pegouOPoder = true;
        inversao.susto = 7.5f;
        CHECK(Passo(invertida, inversao, 0.016f, g));
        CHECK(invertida.estado == Estado::Fugindo);
        CHECK(invertida.susto == doctest::Approx(7.5f));
    }
    for (float t = 0.0f; t < g.susto - kPiscaNoFim + 0.1f; t += 0.05f) Passo(ia, p, 0.05f, g);
    CHECK(ia.estado == Estado::Fugindo);
    CHECK((Pisca(ia, 0.05f) || Pisca(ia, 0.15f)));
    CHECK_FALSE((Pisca(ia, 0.05f) && Pisca(ia, 0.15f)));
    // Outro power-up renova o susto.
    Passo(ia, poder, 0.016f, g);
    CHECK(ia.susto == doctest::Approx(g.susto));
    // Sem ninguem pegar todos os blocos, o susto acaba e ele volta a perseguir.
    for (float t = 0.0f; t < g.susto + 0.1f; t += 0.05f) Passo(ia, p, 0.05f, g);
    CHECK(ia.estado == Estado::Persegue);
    // Pego o ultimo bloco: derrotado, e o respawn.
    Passo(ia, poder, 0.016f, g);
    Percepcao vazio = p;
    vazio.blocos = 0;
    CHECK(Passo(ia, vazio, 0.016f, g));
    CHECK(ia.estado == Estado::Derrotado);
    CHECK_FALSE(Machuca(ia.estado));
    // Sem bloco nenhum ele e derrotado em qualquer estado vivo (o Ponto Extra tambem os desfaz).
    Ia outra;
    outra.estado = Estado::Persegue;
    CHECK(Passo(outra, vazio, 0.016f, g));
    CHECK(outra.estado == Estado::Derrotado);
    // Derrotado, o power-up nao o acorda.
    Passo(ia, poder, 0.016f, g);
    CHECK(ia.estado == Estado::Derrotado);
    for (float t = 0.0f; t < kRespawn + 0.05f; t += 0.05f) Passo(ia, p, 0.05f, g);
    CHECK(ia.estado == Estado::Nascendo);
    // Cada estado tem um nome, e os nomes sao diferentes.
    std::set<std::string> nomes;
    for (const Estado e : {Estado::Nascendo, Estado::Patrulha, Estado::Alerta, Estado::Persegue, Estado::Atordoado,
                           Estado::Fugindo, Estado::Derrotado}) nomes.insert(Nome(e));
    CHECK(nomes.size() == 7u);
}

TEST_CASE("IaDoInimigo: ele anda dentro da arena, nasce longe do aluno, e o power-up nasce longe dele") {
    using namespace IaDoInimigo;
    // O centro fica onde o corpo cabe, abaixo da faixa do professor.
    for (const Vector2 p : {Vector2(-500.0f, -500.0f), Vector2(5000.0f, 5000.0f), Vector2(600.0f, 0.0f)}) {
        const Vector2 c = NaArena(p, kCampo);
        CHECK(c.x - kMeiaLargura >= kCampo.x);
        CHECK(c.x + kMeiaLargura <= kCampo.x + kCampo.w);
        CHECK(c.y - kMeiaAltura >= kCampo.y + kTopoDaArena);
        CHECK(c.y + kMeiaAltura <= kCampo.y + kCampo.h);
    }
    const auto ronda = Ronda(kCampo);
    for (const Vector2& k : ronda) CHECK((NaArena(k, kCampo) - k).Length() == doctest::Approx(0.0f));
    // O ninho e o canto mais longe do aluno.
    const Vector2 aluno(150.0f, 700.0f);
    const int n = Ninho(kCampo, aluno);
    for (const Vector2& k : ronda) CHECK((ronda[static_cast<size_t>(n)] - aluno).Length() >= (k - aluno).Length() - 0.01f);
    // O power-up: dentro do campo, abaixo da faixa do professor, e longe do inimigo.
    Variacao::Sorteio s(216u);
    for (int k = 0; k < 200; ++k) {
        const Vector2 inimigo = NaArena(Vector2(s.Real(0.0f, 1200.0f), s.Real(0.0f, 746.0f)), kCampo);
        const Vector2 poder = LugarDoPoder(s, kCampo, inimigo);
        CHECK(poder.x >= kCampo.x + 30.0f);
        CHECK(poder.x <= kCampo.x + kCampo.w - 30.0f);
        CHECK(poder.y >= kCampo.y + kTopoDaArena);
        CHECK(poder.y <= kCampo.y + kCampo.h - 20.0f);
        CHECK((poder - inimigo).Length() >= 300.0f);
    }
    // O Dificil persegue mais rapido, ve mais longe e o power-up dura menos.
    const Degrau normal = DegrauDo(Dificuldade::Nivel::Normal), dificil = DegrauDo(Dificuldade::Nivel::Dificil);
    CHECK(dificil.persegue > normal.persegue);
    CHECK(dificil.maxima > normal.maxima);
    CHECK(dificil.raioDeVisao > normal.raioDeVisao);
    CHECK(dificil.susto < normal.susto);
    CHECK(dificil.maxima < 300.0f);
    CHECK(dificil.foge < 300.0f);
}

TEST_CASE("JogosDigitais: quem foge vai para longe, escorrega na parede e sai do canto") {
    using JogosDigitais::Fugir;
    const float margem = 30.0f;
    // No meio do campo: para longe, reto.
    const Vector2 longe = Fugir(Vector2(600.0f, 400.0f), Vector2(500.0f, 400.0f), kCampo, margem);
    CHECK(longe.x == doctest::Approx(1.0f));
    CHECK(longe.y == doctest::Approx(0.0f));
    // Na parede de baixo, com o perseguidor em cima e um pouco a esquerda: escorrega para a direita.
    const Vector2 parede = Fugir(Vector2(600.0f, 740.0f), Vector2(590.0f, 500.0f), kCampo, margem);
    CHECK(parede.y <= 0.0f + 1e-4f);
    CHECK(parede.x > 0.9f);
    // No canto de baixo a esquerda, com o perseguidor na diagonal: sai por uma das paredes.
    const Vector2 canto = Fugir(Vector2(10.0f, 740.0f), Vector2(200.0f, 560.0f), kCampo, margem);
    CHECK(canto.Length() == doctest::Approx(1.0f));
    CHECK((canto.x > 0.5f || canto.y < -0.5f));
    // Na parede da esquerda, com o perseguidor bem a direita: anda pela parede (para cima ou para baixo).
    const Vector2 lado = Fugir(Vector2(5.0f, 400.0f), Vector2(300.0f, 400.0f), kCampo, margem);
    CHECK(lado.x == doctest::Approx(0.0f));
    CHECK(std::fabs(lado.y) == doctest::Approx(1.0f));
    // Sempre de tamanho 1, e nunca para fora do campo.
    Variacao::Sorteio s(7u);
    for (int k = 0; k < 300; ++k) {
        const Vector2 eu(s.Real(0.0f, 1200.0f), s.Real(0.0f, 746.0f));
        const Vector2 de(s.Real(0.0f, 1200.0f), s.Real(0.0f, 746.0f));
        const Vector2 d = Fugir(eu, de, kCampo, margem);
        CHECK(d.Length() == doctest::Approx(1.0f).epsilon(0.001));
        if (eu.x <= margem) CHECK(d.x >= -1e-4f);
        if (eu.x >= kCampo.w - margem) CHECK(d.x <= 1e-4f);
        if (eu.y <= margem) CHECK(d.y >= -1e-4f);
        if (eu.y >= kCampo.h - margem) CHECK(d.y <= 1e-4f);
    }
    CHECK(JogosDigitais::Rumo(Vector2(0.0f, 0.0f), Vector2(0.0f, 10.0f)).y == doctest::Approx(1.0f));
    CHECK(JogosDigitais::Rumo(Vector2(5.0f, 5.0f), Vector2(5.0f, 5.0f)).Length() == doctest::Approx(0.0f));
}

TEST_CASE("Gravidade: o primeiro lado e o chao de sempre, os outros tres sao sorteados, e cada um tem o seu desafio") {
    using namespace Gravidade;
    std::set<std::vector<int>> ordens;
    for (std::uint32_t semente = 1; semente <= 30; ++semente) {
        Variacao::Sorteio s(semente);
        const auto ordem = Ordem(s);
        CHECK(ordem[0] == Plataforma::Lado::Baixo);
        std::set<int> lados;
        std::vector<int> como;
        for (const Plataforma::Lado l : ordem) {
            lados.insert(static_cast<int>(l));
            como.push_back(static_cast<int>(l));
        }
        CHECK(lados.size() == 4u);
        ordens.insert(como);
    }
    CHECK(ordens.size() >= 3u);
    std::set<int> desafios;
    for (const Plataforma::Lado l : {Plataforma::Lado::Baixo, Plataforma::Lado::Esquerda, Plataforma::Lado::Cima,
                                     Plataforma::Lado::Direita}) {
        desafios.insert(static_cast<int>(DesafioDo(l)));
        CHECK(Oposto(Oposto(l)) == l);
        CHECK(Oposto(l) != l);
    }
    CHECK(desafios.size() == 4u);
    CHECK(DesafioDo(Plataforma::Lado::Baixo) == Desafio::Pulos);
}

TEST_CASE("Gravidade: (u, h) e o campo visto do chao - ida e volta, nos quatro lados") {
    using namespace Gravidade;
    for (const Plataforma::Lado l : {Plataforma::Lado::Baixo, Plataforma::Lado::Esquerda, Plataforma::Lado::Cima,
                                     Plataforma::Lado::Direita}) {
        CAPTURE(static_cast<int>(l));
        const float comprimento = Comprimento(l, kCampo);
        const float fundo = Profundidade(l, kCampo, kChao);
        CHECK(fundo > 400.0f);
        for (float u = 0.0f; u <= comprimento; u += 97.0f) {
            for (float h = -30.0f; h <= fundo; h += 83.0f) {
                const Vector2 p = Ponto(l, kCampo, kChao, u, h);
                const Vector2 volta = NoChao(l, kCampo, kChao, p);
                CHECK(volta.x == doctest::Approx(u).epsilon(1e-4));
                CHECK(volta.y == doctest::Approx(h).epsilon(1e-4));
                // Dentro do campo.
                CHECK(p.x >= kCampo.x - 0.5f);
                CHECK(p.x <= kCampo.x + kCampo.w + 0.5f);
                CHECK(p.y >= kCampo.y - 0.5f);
                CHECK(p.y <= kCampo.y + kCampo.h + 0.5f);
            }
        }
        // u anda como o chao (Plataforma::AoLongo), e h vai contra a gravidade.
        const Vector2 o = Ponto(l, kCampo, kChao, 100.0f, 0.0f);
        const Vector2 du = Ponto(l, kCampo, kChao, 110.0f, 0.0f) - o;
        const Vector2 dh = Ponto(l, kCampo, kChao, 100.0f, 10.0f) - o;
        CHECK(Vector2::Dot(du, Plataforma::AoLongo(l)) == doctest::Approx(10.0f));
        CHECK(Vector2::Dot(dh, Plataforma::Direcao(l)) == doctest::Approx(-10.0f));
        // h = 0 e onde o centro do aluno para (Player::PrenderNoCampo: um desenho da borda).
        const Vector2 g = Plataforma::Direcao(l);
        const float borda = Vector2::Dot(g, Vector2(g.x > 0.0f ? kCampo.x + kCampo.w : kCampo.x, g.y > 0.0f ? kCampo.y + kCampo.h : kCampo.y));
        CHECK(borda - Vector2::Dot(g, o) == doctest::Approx(kChao));
    }
}

TEST_CASE("Gravidade: o que pular e o que nao - as pilhas, as lancas e o pulo do aluno") {
    using namespace Gravidade;
    // A peca de baixo de uma pilha se apoia nos pes do aluno.
    CHECK(AlturaDaPeca(0, kPes) - kPeca / 2.0f == doctest::Approx(-kPes));
    const auto topo = [](const int altura) { return AlturaDaPeca(altura - 1, kPes); };
    const auto pilhaPega = [](const float h, const int altura) {
        for (int j = 0; j < altura; ++j) {
            if (Pega(h, AlturaDaPeca(j, kPes), kRaioDaPeca, kRaioDoAluno)) return true;
        }
        return false;
    };
    // Parado, ele e pego por qualquer pilha; o pulo segurado passa a mais alta, e sobra.
    for (const int altura : {2, 3, 5}) {
        CHECK(pilhaPega(0.0f, altura));
        CHECK_FALSE(pilhaPega(topo(altura) + kRaioDaPeca + kRaioDoAluno + 1.0f, altura));
        CHECK(Plataforma::AlturaSegurando() > topo(altura) + kRaioDaPeca + kRaioDoAluno + 60.0f);
    }
    // A pilha de dois se passa com um pulinho; a de cinco, nao.
    CHECK_FALSE(pilhaPega(45.0f, 2));
    CHECK(pilhaPega(45.0f, 5));
    // A lanca de baixo pega quem fica; a de cima, quem pula ate ela.
    CHECK(Pega(0.0f, kLancaBaixa, kRaioDaPeca, kRaioDoAluno));
    CHECK_FALSE(Pega(40.0f, kLancaBaixa, kRaioDaPeca, kRaioDoAluno));
    CHECK_FALSE(Pega(0.0f, kLancaAlta, kRaioDaPeca, kRaioDoAluno));
    CHECK(Pega(kLancaAlta, kLancaAlta, kRaioDaPeca, kRaioDoAluno));
    // Um espinho deitado no chao pega quem esta de pe nele.
    CHECK(Pega(0.0f, AlturaDaPeca(0, kPes), kRaioDaPeca, kRaioDoAluno));
}

TEST_CASE("Gravidade: os desafios caem dentro do lado, em ordem, e o Dificil e mais denso") {
    using namespace Gravidade;
    const Degrau n = DegrauDo(Dificuldade::Nivel::Normal), d = DegrauDo(Dificuldade::Nivel::Dificil);
    size_t pilhasN = 0, pilhasD = 0, lancasN = 0, lancasD = 0;
    for (std::uint32_t semente = 1; semente <= 20; ++semente) {
        Variacao::Sorteio s(semente), t(semente);
        const auto pn = Pulos(s, n), pd = Pulos(t, d);
        pilhasN += pn.size();
        pilhasD += pd.size();
        REQUIRE_FALSE(pn.empty());
        for (size_t k = 0; k < pn.size(); ++k) {
            CHECK(pn[k].quando >= kComecaODesafio);
            CHECK(pn[k].quando < kAcabaODesafio);
            CHECK((pn[k].altura == 2 || pn[k].altura == 3 || pn[k].altura == 5));
            CHECK((pn[k].largura == 1 || pn[k].largura == 2));
            CHECK(std::fabs(pn[k].sentido) == doctest::Approx(1.0f));
            if (k == 0) continue;
            const float vao = pn[k].quando - pn[k - 1].quando;
            CHECK(vao >= n.entrePilhasDe - 1e-4f);
            if (pn[k - 1].altura >= 5 || pn[k - 1].largura >= 2) CHECK(vao >= 1.15f - 1e-4f);
        }
        Variacao::Sorteio u(semente), w(semente);
        const auto ln = Lancas(u, n), ld = Lancas(w, d);
        lancasN += ln.size();
        lancasD += ld.size();
        REQUIRE_FALSE(ln.empty());
        for (size_t k = 0; k < ln.size(); ++k) {
            CHECK(ln[k].quando - kAvisoDaLanca >= kComecaODesafio - 1e-4f);
            CHECK(ln[k].quando < kAcabaODesafio + 0.33f);
            CHECK((ln[k].h == kLancaBaixa || ln[k].h == kLancaAlta));
            if (k > 0) CHECK(ln[k].quando > ln[k - 1].quando);
        }
        Variacao::Sorteio c(semente);
        const float comprimento = Comprimento(Plataforma::Lado::Cima, kCampo);
        const auto chuva = Chuva(c, n, comprimento);
        REQUIRE_FALSE(chuva.empty());
        bool moeda = false, bloco = false;
        for (size_t k = 0; k < chuva.size(); ++k) {
            CHECK(chuva[k].u >= 110.0f);
            CHECK(chuva[k].u <= comprimento - 110.0f);
            CHECK(chuva[k].quando < kAcabaODesafio - 0.8f);
            (chuva[k].moeda ? moeda : bloco) = true;
        }
        CHECK(bloco);
        (void)moeda;
        Variacao::Sorteio b(semente);
        for (const Buraco& x : Buracos(b, n)) {
            CHECK(x.espinhos >= 2);
            CHECK(x.espinhos <= 4);
            CHECK(x.quando >= kComecaODesafio);
        }
    }
    CHECK(pilhasD > pilhasN);
    CHECK(lancasD > lancasN);
    CHECK(d.esteira > n.esteira);
    // Contra a esteira o aluno anda, com folga.
    CHECK(d.esteira < 300.0f * 0.7f);
    CHECK(kVirada < kComecaODesafio);
    CHECK(kAcabaODesafio < kDuracoes[0]);
}

// ---- As regras ----

TEST_CASE("RegrasTrocadas: a inversao avisa, vale, avisa de novo e volta") {
    using namespace RegrasTrocadas;
    CHECK(RegraEm(0.0f) == Regra::Aviso);
    CHECK(RegraEm(kComecaAInversao + 0.1f) == Regra::Invertida);
    CHECK(RegraEm(kVoltaEm + 0.1f) == Regra::Voltando);
    CHECK(RegraEm(kVoltou + 0.1f) == Regra::Normal);
    CHECK(kVoltou < kDuracoes[0]);          // sobra etapa com as regras de sempre
    for (const Regra r : {Regra::Aviso, Regra::Invertida, Regra::Voltando, Regra::Normal}) {
        CHECK(TiroEMoeda(r) == AcertoCobra(r));
    }
    CHECK(TiroEMoeda(Regra::Invertida));
    CHECK(TiroEMoeda(Regra::Voltando));
    CHECK_FALSE(TiroEMoeda(Regra::Aviso));
    CHECK_FALSE(TiroEMoeda(Regra::Normal));
    CHECK_FALSE(MoedaPisca(Regra::Invertida, 5.0f));
    bool acesa = false, apagada = false;
    for (float t = kVoltaEm; t < kVoltou; t += 0.03f) (MoedaPisca(Regra::Voltando, t) ? acesa : apagada) = true;
    CHECK(acesa);
    CHECK(apagada);
    CHECK(kMultaPorAcerto > 2.0f * Nota::kGanhoPorAcerto);
    CHECK(kPremioDaMoeda > 0.0f);
}

TEST_CASE("RegrasTrocadas: no fogo amigo o campo da a volta") {
    using namespace RegrasTrocadas;
    CHECK(SaiuPorCima(5.0f, 0.0f));
    CHECK(SaiuPorCima(-12.0f, 0.0f));
    CHECK_FALSE(SaiuPorCima(kFaixaDeSaida + 1.0f, 0.0f));
    CHECK(kFaixaDeSaida > 1600.0f * 0.016f);
    CHECK(SaiuPorBaixo(760.0f, 746.0f));
    CHECK_FALSE(SaiuPorBaixo(740.0f, 746.0f));
    const Vector2 volta = OndeVolta(321.0f, 746.0f);
    CHECK(volta.x == doctest::Approx(321.0f));
    CHECK(volta.y > 746.0f);
    CHECK(kVelocidadeDoRetorno > 0.0f);
}

TEST_CASE("RegrasTrocadas: no FPS o foco derruba o jogo para 30, e o que foi feito sem deltaTime anda com ele") {
    using namespace RegrasTrocadas;
    const Degrau n = DegrauDo(Dificuldade::Nivel::Normal), d = DegrauDo(Dificuldade::Nivel::Dificil);
    // Ninguem focado, o teto; todos, 30; metade da dupla, a media geometrica.
    CHECK(FpsAlvo(0.0f, n.fpsMaximo) == doctest::Approx(n.fpsMaximo));
    CHECK(FpsAlvo(1.0f, n.fpsMaximo) == doctest::Approx(kFpsMinimo));
    CHECK(FpsAlvo(0.5f, 240.0f) == doctest::Approx(std::sqrt(240.0f * kFpsMinimo)));
    CHECK(n.fpsMaximo > kFpsDeReferencia);
    CHECK(d.fpsMaximo > n.fpsMaximo);
    // O passo: cai em kQuedaDoFps, sobe em kSubidaDoFps, e nunca passa do alvo.
    float fps = n.fpsMaximo, t = 0.0f;
    while (fps > kFpsMinimo + 0.01f && t < 5.0f) {
        fps = PassoDoFps(fps, kFpsMinimo, n.fpsMaximo, 0.004f);
        t += 0.004f;
    }
    CHECK(t == doctest::Approx(kQuedaDoFps).epsilon(0.05));
    CHECK(fps >= kFpsMinimo - 0.01f);
    t = 0.0f;
    while (fps < n.fpsMaximo - 0.01f && t < 5.0f) {
        fps = PassoDoFps(fps, n.fpsMaximo, n.fpsMaximo, 0.004f);
        t += 0.004f;
    }
    CHECK(t == doctest::Approx(kSubidaDoFps).epsilon(0.05));
    CHECK(kQuedaDoFps < kSubidaDoFps);
    CHECK(PassoDoFps(60.0f, 60.0f, n.fpsMaximo, 0.016f) == doctest::Approx(60.0f));
    // Soltar o foco: o FPS segura kFolgaAoSoltar (no maximo meio segundo) antes de subir; apertar
    // vale na hora.
    CHECK(kFolgaAoSoltar > 0.0f);
    CHECK(kFolgaAoSoltar <= 0.5f);
    Folga folga;
    CHECK(FocadosComFolga(folga, 1.0f, 0.016f) == doctest::Approx(1.0f));
    float segurou = 0.0f;
    while (FocadosComFolga(folga, 0.0f, 0.01f) > 0.5f && segurou < 2.0f) segurou += 0.01f;
    CHECK(segurou == doctest::Approx(kFolgaAoSoltar).epsilon(0.05));
    CHECK(FocadosComFolga(folga, 0.0f, 0.01f) == doctest::Approx(0.0f));
    CHECK(FocadosComFolga(folga, 1.0f, 0.01f) == doctest::Approx(1.0f));   // apertar: na hora
    FocadosComFolga(folga, 0.0f, 0.2f);
    CHECK(FocadosComFolga(folga, 1.0f, 0.01f) == doctest::Approx(1.0f));   // apertar de novo zera a folga
    CHECK(folga.ha == doctest::Approx(0.0f));
    // O impulso: so quem segurou o foco o bastante arranca ao solta-lo, e uma vez por soltada.
    Arranque arranque;
    CHECK_FALSE(Impulsiona(arranque, true, kFocoParaImpulso / 2.0f));
    CHECK_FALSE(Impulsiona(arranque, false, 0.016f));   // um toque: nada
    for (int k = 0; k < 40; ++k) CHECK_FALSE(Impulsiona(arranque, true, 0.016f));
    CHECK(Impulsiona(arranque, false, 0.016f));
    CHECK_FALSE(Impulsiona(arranque, false, 0.016f));
    // Com ele, quem estava num vao chega ao seguinte (o mais longe possivel) bem antes da parede.
    CHECK(kAlunoSemFoco * kFatorDoImpulso * kImpulso + kAlunoSemFoco * (n.entreParedes - kImpulso) >
          VaoAlcancavel(kAlunoSemFoco, n.entreParedes, 400.0f) * 1.2f);
    CHECK(kFatorDoImpulso > 1.0f);
    CHECK(PassoDoFps(900.0f, 900.0f, n.fpsMaximo, 0.016f) <= n.fpsMaximo + 0.01f);
    // Sem deltaTime: a 60 FPS, o que esta escrito; o dobro de quadros, o dobro da velocidade.
    CHECK(SemDeltaTime(kFpsDeReferencia) == doctest::Approx(1.0f));
    CHECK(SemDeltaTime(2.0f * kFpsDeReferencia) == doctest::Approx(2.0f));
    CHECK(SemDeltaTime(kFpsMinimo) == doctest::Approx(0.5f));
    // O grafico: 30 no chao, o teto no alto, 60 no meio do caminho.
    CHECK(NoGrafico(kFpsMinimo, n.fpsMaximo) == doctest::Approx(0.0f));
    CHECK(NoGrafico(n.fpsMaximo, n.fpsMaximo) == doctest::Approx(1.0f));
    CHECK(NoGrafico(kFpsDeReferencia, n.fpsMaximo) > 0.2f);
    CHECK(NoGrafico(kFpsDeReferencia, n.fpsMaximo) < 0.8f);
    // Os sete segmentos: o 8 acende todos, o 1 so os da direita, o espaco nenhum; o S e o 5.
    const auto acesos = [](const char c) {
        int k = 0;
        for (const bool s : Segmentos(c)) k += s ? 1 : 0;
        return k;
    };
    CHECK(acesos('8') == 7);
    CHECK(acesos('1') == 2);
    CHECK(Segmentos('1')[1]);
    CHECK(Segmentos('1')[2]);
    CHECK(acesos(' ') == 0);
    CHECK(acesos('0') == 6);
    CHECK_FALSE(Segmentos('0')[6]);
    CHECK(Segmentos('S') == Segmentos('5'));
    CHECK(acesos('F') == 4);
    CHECK(acesos('P') == 5);
}

TEST_CASE("RegrasTrocadas: a parede azul so deixa passar pelo vao, e o vao muda de lado") {
    using namespace RegrasTrocadas;
    // Entre dois tiros da parede nao cabe o aluno: os colisores quase se encostam.
    CHECK(kEntreTirosDaParede - 2.0f * kRaioDoTiro < 2.0f * kRaioDoAluno);
    // O vao cabe o aluno com folga.
    CHECK(kVaoDaParede > 6.0f * kRaioDoAluno + 2.0f * kRaioDoTiro);
    // O vao novo: longe do anterior o bastante para quem esta focado (150 px/s) nao chegar, e perto o
    // bastante para quem solta o foco (300 px/s) chegar antes da parede.
    const Degrau n0 = DegrauDo(Dificuldade::Nivel::Normal);
    const float longe = 1200.0f / 3.0f, perto = VaoAlcancavel(kAlunoSemFoco, n0.entreParedes, longe);
    CHECK(longe > 150.0f * n0.entreParedes);
    CHECK(perto < 300.0f * n0.entreParedes);
    CHECK(perto > longe);
    Variacao::Sorteio s(5u);
    float antes = -1.0f;
    for (int k = 0; k < 80; ++k) {
        const float vao = VaoDaParede(s, antes, 0.0f, 1200.0f, longe, perto);
        CHECK(vao - kVaoDaParede / 2.0f >= -0.01f);
        CHECK(vao + kVaoDaParede / 2.0f <= 1200.01f);
        if (antes >= 0.0f) {
            CHECK(std::fabs(vao - antes) >= longe - 0.01f);
            CHECK(std::fabs(vao - antes) <= perto + 0.01f);
        }
        antes = vao;
    }
    // O Dificil: o vermelho mais rapido e mais denso, as paredes mais frequentes e mais rapidas.
    const Degrau n = DegrauDo(Dificuldade::Nivel::Normal), d = DegrauDo(Dificuldade::Nivel::Dificil);
    CHECK(d.entreEspirais < n.entreEspirais);
    CHECK(d.velocidadeVermelha > n.velocidadeVermelha);
    CHECK(d.entreParedes < n.entreParedes);
    CHECK(d.velocidadeAzul > n.velocidadeAzul);
    // Com o foco, o aluno anda a 150 px/s: a parede azul do Normal desce o campo em mais tempo que
    // ele leva para cruza-lo pela metade - focado, so chega ao vao se ja estava perto.
    CHECK(n.velocidadeAzul > 150.0f);
}

TEST_CASE("RegrasTrocadas: o save foge quando vale mais, persegue quando vale menos, e o toque e o load") {
    using namespace RegrasTrocadas;
    // O humor: a nota do save contra a de agora.
    CHECK(HumorDoSave(70.0f, 60.0f) == Humor::Foge);
    CHECK(HumorDoSave(50.0f, 60.0f) == Humor::Persegue);
    CHECK(HumorDoSave(60.2f, 60.0f) == Humor::Parado);
    CHECK(HumorDoSave(59.8f, 60.0f) == Humor::Parado);
    // Parado, nao anda; quanto maior a diferenca, mais rapido - e sempre mais devagar que o aluno.
    CHECK(RapidezDoSave(60.0f, 60.0f) == doctest::Approx(0.0f));
    CHECK(RapidezDoSave(62.0f, 60.0f) < RapidezDoSave(70.0f, 60.0f));
    CHECK(RapidezDoSave(58.0f, 60.0f) < RapidezDoSave(50.0f, 60.0f));
    CHECK(RapidezDoSave(62.0f, 60.0f) == doctest::Approx(RapidezDoSave(58.0f, 60.0f)));
    CHECK(RapidezDoSave(100.0f, 0.0f) == doctest::Approx(kSaveRapido));
    CHECK(kSaveRapido < 300.0f);
    CHECK(RapidezDoSave(61.0f, 60.0f) >= kSaveDevagar);
    // O toque: o raio do disquete e o do aluno.
    CHECK(Encostou(Vector2(100.0f, 100.0f), Vector2(100.0f + kRaioDoSave + 5.0f, 100.0f), 6.4f));
    CHECK_FALSE(Encostou(Vector2(100.0f, 100.0f), Vector2(100.0f + kRaioDoSave + 8.0f, 100.0f), 6.4f));
    // Quando sai um save: logo no comeco, e de novo um pouco depois de cada load, ate o fim chegar perto.
    CHECK_FALSE(HoraDeSalvar(kPrimeiroSave - 0.01f, -1.0f));
    CHECK(HoraDeSalvar(kPrimeiroSave, -1.0f));
    CHECK_FALSE(HoraDeSalvar(4.0f, 3.5f));
    CHECK(HoraDeSalvar(3.5f + kEntreSaves, 3.5f));
    CHECK_FALSE(HoraDeSalvar(kUltimoSave + 0.01f, -1.0f));
    CHECK(kUltimoSave < kDuracoes[3] - 1.5f);
    CHECK(kPrimeiroSave + kEntreSaves < kUltimoSave);
}

TEST_CASE("RegrasTrocadas: o save que foge e alcancavel - encurralado ele trava, e o tiro o faz engasgar") {
    using namespace RegrasTrocadas;
    const JogosDigitais::Campo area{0.0f, 150.0f, 1200.0f, 580.0f};
    // O canto so prende com o aluno perto.
    const Vector2 canto(10.0f, 720.0f);
    CHECK(Encurralado(canto, canto + Vector2(120.0f, -80.0f), area));
    CHECK_FALSE(Encurralado(canto, canto + Vector2(400.0f, -80.0f), area));
    CHECK_FALSE(Encurralado(Vector2(600.0f, 720.0f), Vector2(640.0f, 680.0f), area));   // so uma parede
    // Encurralado, ele fica parado kEncurralado, e depois escapa pela parede; o canto so volta a
    // prender depois da recarga.
    Fuga f;
    const Vector2 aluno = canto + Vector2(150.0f, -100.0f);
    float parado = 0.0f;
    Vector2 eu = canto;
    for (int k = 0; k < 200; ++k) {
        const Vector2 passo = PassoDoSave(f, Humor::Foge, eu, aluno, area, kSaveRapido, 0, 0.01f);
        if (passo.Length() < 1e-6f) parado += 0.01f;
        else break;
    }
    CHECK(parado == doctest::Approx(kEncurralado).epsilon(0.05));
    CHECK(f.recarga > 0.0f);
    CHECK(PassoDoSave(f, Humor::Foge, eu, aluno, area, kSaveRapido, 0, 0.01f).Length() > 0.0f);
    // Em campo aberto, ele foge de quem chega.
    Fuga aberto;
    const Vector2 longe = PassoDoSave(aberto, Humor::Foge, Vector2(600.0f, 400.0f), Vector2(500.0f, 400.0f), area, 200.0f, 0, 0.1f);
    CHECK(longe.x > 0.0f);
    CHECK(longe.Length() == doctest::Approx(20.0f));
    // O tiro: engasga (parado), e logo depois fica imune por um tempo - anda aos trancos.
    Fuga tiro;
    CHECK(PassoDoSave(tiro, Humor::Foge, Vector2(600.0f, 400.0f), Vector2(600.0f, 600.0f), area, 200.0f, 1, 0.01f).Length() < 1e-6f);
    CHECK(Treme(tiro));
    float andou = 0.0f, trancos = 0.0f;
    for (int k = 0; k < 150; ++k) {
        const Vector2 p = PassoDoSave(tiro, Humor::Foge, Vector2(600.0f, 400.0f), Vector2(600.0f, 600.0f), area, 200.0f, 1, 0.01f);
        if (p.Length() > 0.0f) andou += 0.01f;
        else trancos += 0.01f;
    }
    CHECK(andou > 0.3f);     // atirar sem parar nao o congela
    CHECK(trancos > 0.3f);   // mas o para um bocado
    CHECK(kEngasgo * 4.0f > kEngasgoMaximo);
    // Perseguindo, o tiro tambem o segura: e assim que se foge do save que vale menos.
    Fuga persegue;
    CHECK(PassoDoSave(persegue, Humor::Persegue, Vector2(600.0f, 400.0f), Vector2(600.0f, 600.0f), area, 200.0f, 2, 0.01f).Length() < 1e-6f);
    CHECK(PassoDoSave(persegue, Humor::Persegue, Vector2(600.0f, 400.0f), Vector2(600.0f, 600.0f), area, 200.0f, 0, 0.5f).Length() < 1e-6f);
    Fuga solto;
    CHECK(PassoDoSave(solto, Humor::Persegue, Vector2(600.0f, 400.0f), Vector2(600.0f, 600.0f), area, 200.0f, 0, 0.1f).y > 0.0f);
    // Parado (empate), nao anda; e o teto da fuga fica bem abaixo do aluno.
    Fuga empate;
    CHECK(PassoDoSave(empate, Humor::Parado, Vector2(600.0f, 400.0f), Vector2(600.0f, 600.0f), area, 200.0f, 0, 0.1f).Length() < 1e-6f);
    CHECK(kSaveRapido < 0.75f * 300.0f);
}

// ---- O lancamento ----

TEST_CASE("Lancamento: o Ctrl+D duplica o aluno, e a hitbox pula quatro vezes, com aviso, e termina com ele") {
    using namespace Lancamento;
    CHECK(TrocasAte(0.0f) == -1);
    CHECK(TrocasAte(kDuplica) == 0);
    CHECK_FALSE(HitboxNoGemeo(0.0f));
    CHECK_FALSE(HitboxNoGemeo(kDuplica + 0.1f));
    for (size_t k = 0; k < kTrocas.size(); ++k) {
        CAPTURE(k);
        CHECK(TrocasAte(kTrocas[k] - 0.01f) == static_cast<int>(k));
        CHECK(TrocasAte(kTrocas[k] + 0.01f) == static_cast<int>(k) + 1);
        // A hitbox pula de quem estava para o outro.
        CHECK(HitboxNoGemeo(kTrocas[k] + 0.01f) != HitboxNoGemeo(kTrocas[k] - 0.01f));
        // O aviso vem antes, de 0 a 1, e acaba na troca.
        CHECK(AvisoDaTroca(kTrocas[k] - kAvisoDaTroca - 0.01f) < 0.0f);
        CHECK(AvisoDaTroca(kTrocas[k] - kAvisoDaTroca + 0.01f) >= 0.0f);
        CHECK(AvisoDaTroca(kTrocas[k] - kAvisoDaTroca + 0.01f) < 0.05f);
        CHECK(AvisoDaTroca(kTrocas[k] - 0.01f) > 0.95f);
        CHECK(AvisoDaTroca(kTrocas[k] + 0.01f) < 0.0f);
        // Entre uma troca e o aviso da seguinte, a chuva cai mais de um segundo.
        const float antes = k == 0 ? kDuplica : kTrocas[k - 1];
        CHECK(kTrocas[k] - kAvisoDaTroca > antes + kAtrasoDaChuva + 1.0f);
    }
    // Ela termina com o aluno, e a ultima troca vem antes de a chuva secar.
    CHECK(kTrocas.size() % 2 == 0);
    CHECK_FALSE(HitboxNoGemeo(kDuracoes[0] - 0.01f));
    CHECK(kTrocas.back() + kAtrasoDaChuva < kDuracoes[0] - kSecaDaHitbox);
    // A chuva para no aviso, volta pouco depois da troca e seca antes do crash.
    CHECK_FALSE(ChoveEm(0.0f));
    CHECK_FALSE(ChoveEm(kDuplica + kAtrasoDaChuva / 2.0f));
    CHECK(ChoveEm(kDuplica + kAtrasoDaChuva + 0.1f));
    for (const float t : kTrocas) {
        CHECK_FALSE(ChoveEm(t - 0.1f));
        CHECK_FALSE(ChoveEm(t + kAtrasoDaChuva / 2.0f));
        CHECK(ChoveEm(t + kAtrasoDaChuva + 0.05f));
    }
    CHECK_FALSE(ChoveEm(kDuracoes[0] - kSecaDaHitbox + 0.01f));
}

TEST_CASE("Lancamento: o gemeo e o espelho do aluno no meio do campo, e a chuva troca de metade com a hitbox") {
    using namespace Lancamento;
    const float meio = kCampo.x + kCampo.w / 2.0f;
    CHECK(Espelhar(meio, meio) == doctest::Approx(meio));
    CHECK(Espelhar(kCampo.x + 100.0f, meio) == doctest::Approx(kCampo.x + kCampo.w - 100.0f));
    CHECK(Espelhar(Espelhar(321.0f, meio), meio) == doctest::Approx(321.0f));
    CHECK(LadoDaChuva(kCampo.x + 100.0f, meio) == 0);
    CHECK(LadoDaChuva(kCampo.x + kCampo.w - 100.0f, meio) == 1);
    // O gemeo esta sempre do outro lado: a chuva da troca cai onde o aluno nao estava, e ele cruza.
    for (float x = kCampo.x + 40.0f; x < kCampo.x + kCampo.w - 40.0f; x += 37.0f) {
        if (std::fabs(x - meio) < 1.0f) continue;
        CHECK(LadoDaChuva(x, meio) != LadoDaChuva(Espelhar(x, meio), meio));
    }
}

TEST_CASE("Lancamento: o crash trava duas vezes, quem nao escolhe ve o jogo voltar acelerado, e o Esperar muda de lado") {
    using namespace Lancamento;
    CHECK(TravadaEm(0.0f) == -1);
    CHECK(TravadaEm(kTravadas[0] + 0.1f) == 0);
    CHECK(TravadaEm(kTravadas[0] + kEsperas[0] + 0.1f) == -1);
    CHECK(TravadaEm(kTravadas[1] + 0.1f) == 1);
    CHECK(kTravadas[1] > kTravadas[0] + kEsperas[0]);
    CHECK(kTravadas[1] + kEsperas[1] < kDuracoes[1]);
    CHECK(kEsperas[1] > kEsperas[0]);   // a janela arrastada da mais trabalho
    CHECK(FatorDaVolta(Escolha::Esperar) == doctest::Approx(1.0f));
    CHECK(FatorDaVolta(Escolha::Fechar) == doctest::Approx(1.0f));
    CHECK(FatorDaVolta(Escolha::Nenhuma) > 1.3f);
    CHECK(LadoDoEsperar(0) != LadoDoEsperar(1));
    CHECK(LadoDoEsperar(0) >= 0);
    CHECK(LadoDoEsperar(1) <= 1);
    CHECK(kPremioPorEsperar > 0.0f);
    // Os botoes cabem na janela.
    CHECK(kBotaoX + 40.0f < kMeiaLarguraDaJanela);
    CHECK(kBotaoY + 16.0f < kMeiaAlturaDaJanela);
}

TEST_CASE("Lancamento: na segunda travada a janela e arrastada pelo campo, sem saltos e sem sair dele") {
    using namespace Lancamento;
    // Antes do ponteiro pegar, a janela esta no primeiro ponto do caminho: onde as duas travadas abrem.
    const Vector2 abre = JanelaArrastada(0.0f, kCampo);
    CHECK(abre.x == doctest::Approx(kCampo.x + kCampo.w * kCaminho[0][0]));
    CHECK(abre.y == doctest::Approx(kCampo.y + kCampo.h * kCaminho[0][1]));
    CHECK_FALSE(Arrastando(0.0f));
    CHECK((JanelaArrastada(kPegaAJanela, kCampo) - abre).Length() < 1e-3f);
    // Ela anda sem saltos (menos de 1200 px/s), sempre inteira no campo, e cada trecho acaba parado.
    Vector2 antes = abre;
    bool arrastou = false, parou = false;
    for (float t = 0.0f; t < kEsperas[1]; t += 0.01f) {
        const Vector2 j = JanelaArrastada(t, kCampo);
        CHECK((j - antes).Length() < 12.0f);
        CHECK(j.x - kMeiaLarguraDaJanela >= kCampo.x);
        CHECK(j.x + kMeiaLarguraDaJanela <= kCampo.x + kCampo.w);
        CHECK(j.y - kMeiaAlturaDaJanela >= kCampo.y);
        CHECK(j.y + kMeiaAlturaDaJanela <= kCampo.y + kCampo.h);
        // E longe do chao do aluno: ha sempre por onde passar embaixo dela.
        CHECK(j.y + kMeiaAlturaDaJanela < kCampo.y + kCampo.h - 2.0f * kChao);
        if (t > kPegaAJanela) {
            arrastou = arrastou || Arrastando(t);
            parou = parou || !Arrastando(t);
        }
        antes = j;
    }
    CHECK(arrastou);
    CHECK(parou);
    // O arrasto acaba dentro da travada, no ultimo ponto do caminho.
    const float fim = kPegaAJanela + static_cast<float>(kCaminho.size() - 1) * (kArraste + kPausaDoArraste);
    CHECK(fim <= kEsperas[1]);
    CHECK_FALSE(Arrastando(fim + 0.01f));
    CHECK(JanelaArrastada(fim + 0.01f, kCampo).x == doctest::Approx(kCampo.x + kCampo.w * kCaminho.back()[0]));
    CHECK(JanelaArrastada(fim + 0.01f, kCampo).y == doctest::Approx(kCampo.y + kCampo.h * kCaminho.back()[1]));
    // O rastro: uma copia a cada passo dura o bastante para virar parede, mas some.
    CHECK(kPassoDoRastro < kMeiaLarguraDaJanela);
    CHECK(kVidaDoRastro > kArraste);
    CHECK(kVidaDoRastro < kEsperas[1]);
}

TEST_CASE("Lancamento: a janela machuca dentro do retangulo dela, e os circulos do piloto a cobrem") {
    using namespace Lancamento;
    const Vector2 meio(600.0f, 300.0f);
    const float hx = kMeiaLarguraDaJanela - kFolgaDaJanela, hy = kMeiaAlturaDaJanela - kFolgaDaJanela;
    CHECK(NaJanela(meio, 1.0f, meio));
    CHECK(NaJanela(meio + Vector2(hx + 5.0f, 0.0f), 6.0f, meio));
    CHECK_FALSE(NaJanela(meio + Vector2(hx + 7.0f, 0.0f), 6.0f, meio));
    CHECK(NaJanela(meio - Vector2(0.0f, hy + 5.0f), 6.0f, meio));
    CHECK_FALSE(NaJanela(meio + Vector2(0.0f, hy + 7.0f), 6.0f, meio));
    // A quina e redonda: na diagonal, o circulo so encosta se chegar nela.
    CHECK_FALSE(NaJanela(meio + Vector2(hx + 5.0f, hy + 5.0f), 6.0f, meio));
    // Os circulos que o piloto ve ficam dentro do retangulo e cobrem a linha do meio de ponta a ponta.
    const std::vector<Perigo> circulos = CirculosDaJanela(meio);
    REQUIRE(circulos.size() >= 3);
    for (const Perigo& c : circulos) {
        CHECK(std::fabs(c.onde.x - meio.x) + c.raio <= hx + 1e-3f);
        CHECK(c.raio <= hy + 1e-3f);
    }
    for (float x = -hx + 1.0f; x <= hx - 1.0f; x += 4.0f) {
        const Vector2 p = meio + Vector2(x, 0.0f);
        bool coberto = false;
        for (const Perigo& c : circulos) coberto = coberto || (p - c.onde).Length() <= c.raio;
        CHECK(coberto);
    }
}

TEST_CASE("Lancamento: a frota marcha, bate na borda, desce e volta") {
    using namespace Lancamento;
    const float folga = 260.0f;
    CHECK(MarchaEm(0, folga).dx == doctest::Approx(0.0f));
    CHECK(MarchaEm(3, folga).dx == doctest::Approx(3.0f * kPassoDaFrota));
    CHECK(MarchaEm(3, folga).descidas == 0);
    int descidas = 0;
    float menor = 0.0f, maior = 0.0f;
    for (int p = 0; p <= 80; ++p) {
        const Marcha m = MarchaEm(p, folga);
        CHECK(std::fabs(m.dx) <= folga + 1e-3f);
        CHECK(m.descidas >= descidas);
        descidas = m.descidas;
        menor = std::min(menor, m.dx);
        maior = std::max(maior, m.dx);
    }
    CHECK(descidas >= 3);
    CHECK(maior > folga - kPassoDaFrota);
    CHECK(menor < -(folga - kPassoDaFrota));
    const Vector2 topo(600.0f, 150.0f);
    const Marcha parada;
    CHECK(LugarNaFrota(0, kColunasDaFrota / 2, topo, parada).x == doctest::Approx(600.0f));
    CHECK(LugarNaFrota(0, 0, topo, parada).x == doctest::Approx(600.0f - 4.0f * kEspacoX));
    CHECK(LugarNaFrota(2, 0, topo, parada).y == doctest::Approx(150.0f + 2.0f * kEspacoY));
    const Marcha andou{60.0f, 2};
    CHECK(LugarNaFrota(1, 3, topo, andou).x == doctest::Approx(LugarNaFrota(1, 3, topo, parada).x + 60.0f));
    CHECK(LugarNaFrota(1, 3, topo, andou).y == doctest::Approx(LugarNaFrota(1, 3, topo, parada).y + 2.0f * kDescidaDaFrota));
}

TEST_CASE("Lancamento: a frota acelera quando encolhe e a cada onda, que chega mais baixa; a que chega nas barreiras invade") {
    using namespace Lancamento;
    const int total = kFileiras * kColunasDaFrota;
    CHECK(EntrePassos(0.3f, total, total, 0) == doctest::Approx(0.3f));
    CHECK(EntrePassos(0.3f, 1, total, 0) < EntrePassos(0.3f, total / 2, total, 0));
    CHECK(EntrePassos(0.3f, total, total, 1) < EntrePassos(0.3f, total, total, 0));
    CHECK(EntrePassos(0.3f, 1, total, 3) > 0.02f);   // nunca para de andar
    CHECK(TopoDaFrota(1, kCampo) == doctest::Approx(TopoDaFrota(0, kCampo) + kDescidaDaFrota));
    CHECK(TopoDaFrota(kOndasMaisBaixas + 5, kCampo) == doctest::Approx(TopoDaFrota(kOndasMaisBaixas, kCampo)));
    // A frota nasce longe das barreiras: mesmo a onda mais baixa desce duas vezes antes de invadir.
    const float baixa = TopoDaFrota(kOndasMaisBaixas, kCampo) + static_cast<float>(kFileiras - 1) * kEspacoY;
    CHECK_FALSE(Invadiu(baixa + 2.0f * kDescidaDaFrota, kCampo));
    CHECK(Invadiu(kCampo.y + kCampo.h - kAlturaDasBarreiras, kCampo));
    CHECK_FALSE(Invadiu(kCampo.y + kCampo.h - kAlturaDasBarreiras - kMeioDoBug - 1.0f, kCampo));
    // O trilho do aluno fica abaixo das barreiras, e dentro do campo.
    const float fundoDasBarreiras = LugarNaBarreira(0, kFileirasDaBarreira - 1, 0, kCampo).y + kBlocoDaBarreira / 2.0f;
    CHECK(AlturaDoTrilho(kCampo) - kPes > fundoDasBarreiras);
    CHECK(AlturaDoTrilho(kCampo) < kCampo.y + kCampo.h);
    // O Ponto Extra ajuda, mas nao e preciso: acertando um tiro em cada tres, a frota cheia cai em
    // menos de meia etapa.
    CHECK(kChegadaDaFrota + 3.0f * static_cast<float>(total) * PontoExtra::kEntreTiros < kDuracoes[2] / 2.0f);
    CHECK(kPremioDaFrotaLimpa > kPremioPorBug);
    const Degrau n = DegrauDo(Dificuldade::Nivel::Normal), d = DegrauDo(Dificuldade::Nivel::Dificil);
    CHECK(d.entrePassos < n.entrePassos);
    CHECK(d.entreQuedas < n.entreQuedas);
    CHECK(d.velocidadeDaQueda > n.velocidadeDaQueda);
}

TEST_CASE("Lancamento: as barreiras ficam embaixo, lado a lado, sem se encostar, e racham antes de cair") {
    using namespace Lancamento;
    const JogosDigitais::Campo c{40.0f, 20.0f, 1200.0f, 746.0f};
    std::vector<Vector2> blocos;
    for (int b = 0; b < kBarreiras; ++b) {
        for (int f = 0; f < kFileirasDaBarreira; ++f) {
            for (int k = 0; k < kColunasDaBarreira; ++k) blocos.push_back(LugarNaBarreira(b, f, k, c));
        }
    }
    for (size_t i = 0; i < blocos.size(); ++i) {
        CHECK(blocos[i].x > c.x);
        CHECK(blocos[i].x < c.x + c.w);
        CHECK(blocos[i].y > c.y + c.h / 2.0f);   // na metade de baixo, a do aluno
        CHECK(blocos[i].y < c.y + c.h - 60.0f);  // e com lugar para o aluno embaixo
        for (size_t j = i + 1; j < blocos.size(); ++j) {
            CHECK((blocos[i] - blocos[j]).Length() >= kBlocoDaBarreira - 1e-3f);
        }
    }
    // Entre uma barreira e outra ha um vao por onde o aluno passa.
    const float vao = LugarNaBarreira(1, 0, 0, c).x - LugarNaBarreira(0, 0, kColunasDaBarreira - 1, c).x - kBlocoDaBarreira;
    CHECK(vao > 120.0f);
    CHECK(std::string(CaraDaBarreira(kVidaDoBloco)) == "Barreira");
    CHECK(std::string(CaraDaBarreira(kVidaDoBloco - 1)) == "Rachada");
    CHECK(std::string(CaraDaBarreira(1)) == "Quebrando");
}

TEST_CASE("Lancamento: o disco cruza o alto do campo de tempos em tempos, de cada lado uma vez, e so dentro da etapa") {
    using namespace Lancamento;
    CHECK(DiscoEm(0.0f) == -1);
    CHECK(UltimoDisco(0.0f) == -1);
    float u = -1.0f;
    CHECK(DiscoEm(kPrimeiroDisco + kTravessiaDoDisco / 2.0f, &u) == 0);
    CHECK(u == doctest::Approx(0.5f));
    CHECK(DiscoEm(kPrimeiroDisco + kTravessiaDoDisco + 0.1f) == -1);
    CHECK(UltimoDisco(kPrimeiroDisco + kTravessiaDoDisco + 0.1f) == 0);
    CHECK(DiscoEm(kPrimeiroDisco + kEntreDiscos + 0.1f) == 1);
    CHECK(kEntreDiscos > kTravessiaDoDisco);
    // Toda travessia que comeca acaba dentro da etapa, e ha pelo menos tres.
    int travessias = 0, antes = -1;
    for (float t = 0.0f; t < kDuracoes[2]; t += 0.01f) {
        const int k = DiscoEm(t, &u);
        if (k >= 0 && k != antes) ++travessias;
        if (k >= 0) {
            antes = k;
            CHECK(kPrimeiroDisco + static_cast<float>(k) * kEntreDiscos + kTravessiaDoDisco <= kDuracoes[2]);
            CHECK(u >= 0.0f);
            CHECK(u <= 1.0f);
        }
        CHECK(UltimoDisco(t) >= k);
    }
    CHECK(travessias >= 3);
    // De fora a fora: as pares saem da esquerda, as impares da direita.
    CHECK(LugarDoDisco(0, 0.0f, kCampo).x < kCampo.x - 64.0f);
    CHECK(LugarDoDisco(0, 1.0f, kCampo).x > kCampo.x + kCampo.w + 64.0f);
    CHECK(LugarDoDisco(1, 0.0f, kCampo).x > kCampo.x + kCampo.w + 64.0f);
    CHECK(LugarDoDisco(1, 1.0f, kCampo).x < kCampo.x - 64.0f);
    // No alto, por cima da frota: o desenho dele e o disco embaixo nao encostam na primeira fileira.
    for (float s = 0.0f; s <= 1.0f; s += 0.05f) {
        CHECK(std::fabs(LugarDoDisco(0, s, kCampo).y - (kCampo.y + kAlturaDoDisco)) <= 8.0f + 1e-3f);
    }
    CHECK(kCampo.y + kAlturaDoDisco + 8.0f + 64.0f < TopoDaFrota(0, kCampo) - kMeioDoBug);
    CHECK(kFatorDoDisco > 1.0f);
}

TEST_CASE("Lancamento: os creditos sao letras, cada letra tem a sua cara, e todas cabem no campo") {
    using namespace Lancamento;
    // As letras sao lidas em UTF-8: o acento e uma letra so.
    CHECK(Letras("ÇA").size() == 2);
    CHECK(Letras("A · B").size() == 5);
    CHECK_FALSE(LetraSolida(U' '));
    CHECK_FALSE(LetraSolida(U'·'));
    CHECK(LetraSolida(U'A'));
    CHECK(CaraDaLetra(U'A', false) == "L65");
    CHECK(CaraDaLetra(U'A', true) == "O65");
    CHECK(CaraDaLetra(U' ', false).empty());
    std::set<std::string> linhas(kCreditos.begin(), kCreditos.end());
    CHECK(linhas.size() == kCreditos.size());
    const float meio = kCampo.x + kCampo.w / 2.0f;
    for (const char* linha : kCreditos) {
        CAPTURE(linha);
        const std::vector<char32_t> letras = Letras(linha);
        const int n = static_cast<int>(letras.size());
        REQUIRE(n > 0);
        for (const char32_t ch : letras) {
            if (LetraSolida(ch)) CHECK_FALSE(CaraDaLetra(ch, false).empty());
        }
        // Cabe no campo, com a meia letra de cada ponta.
        CHECK(XDaLetra(0, n, meio) - kPassoDaLetra / 2.0f > kCampo.x);
        CHECK(XDaLetra(n - 1, n, meio) + kPassoDaLetra / 2.0f < kCampo.x + kCampo.w);
        CHECK(XDaLetra(n / 2, n, meio) == doctest::Approx(meio).epsilon(kPassoDaLetra / meio));
    }
    // O obrigado e a ultima linha; os bugs conhecidos saem do NENHUM da linha deles.
    CHECK(UltimaLinha(static_cast<int>(kCreditos.size()) - 1));
    CHECK_FALSE(UltimaLinha(0));
    const std::vector<char32_t> bugs = Letras(kCreditos[static_cast<size_t>(kLinhaDosBugs)]);
    const std::vector<char32_t> nenhum = Letras("NENHUM");
    REQUIRE(bugs.size() >= static_cast<size_t>(kLetrasQueSoltamBugs));
    CHECK(std::equal(nenhum.begin(), nenhum.end(), bugs.end() - kLetrasQueSoltamBugs));
}

TEST_CASE("Lancamento: os creditos sobem, param inteiros na tela, longe do aluno, e ficam ate o fim") {
    using namespace Lancamento;
    const int ultima = static_cast<int>(kCreditos.size()) - 1;
    for (const Dificuldade::Nivel nivel : {Dificuldade::Nivel::Normal, Dificuldade::Nivel::Dificil}) {
        CAPTURE(static_cast<int>(nivel));
        const Degrau g = DegrauDo(nivel);
        const float parada = ParadaDosCreditos(g.subida, kCampo);
        // Param com folga: o obrigado fica parado na tela kSegurarOsCreditos, pelo menos.
        CHECK(parada + kSegurarOsCreditos <= kDuracoes[3]);
        // Antes de comecar, estao abaixo do campo; e sobem sem saltos, ate parar.
        CHECK(YDaLinha(0, 0.0f, g.subida, kCampo) > kCampo.y + kCampo.h);
        CHECK(YDaLinha(0, kComecoDosCreditos, g.subida, kCampo) > kCampo.y + kCampo.h);
        float antes = YDaLinha(3, 0.0f, g.subida, kCampo);
        for (float t = 0.0f; t < kDuracoes[3]; t += 0.05f) {
            const float y = YDaLinha(3, t, g.subida, kCampo);
            CHECK(y <= antes + 1e-3f);
            CHECK(antes - y <= g.subida * 0.05f + 1e-3f);
            antes = y;
        }
        CHECK(YDaLinha(3, parada + 3.0f, g.subida, kCampo) == doctest::Approx(YDaLinha(3, parada, g.subida, kCampo)));
        // Parados, cabem todos: a primeira linha abaixo do alto, e o obrigado na parada dele - longe
        // do chao do aluno.
        CHECK(YDaLinha(0, parada, g.subida, kCampo) > kCampo.y + 40.0f);
        CHECK(YDaLinha(ultima, parada, g.subida, kCampo) == doctest::Approx(kCampo.y + kCampo.h * kParadaDoObrigado));
        CHECK(YDaLinha(ultima, parada, g.subida, kCampo) < kCampo.y + kCampo.h - 3.0f * kChao);
        // As linhas nao se encostam: entre uma e outra cabe uma letra e meia.
        for (int i = 0; i < ultima; ++i) {
            CHECK(YDaLinha(i + 1, parada, g.subida, kCampo) - YDaLinha(i, parada, g.subida, kCampo) > 1.5f * kPassoDaLetra);
        }
    }
    const Degrau n = DegrauDo(Dificuldade::Nivel::Normal), d = DegrauDo(Dificuldade::Nivel::Dificil);
    // Os bugs param de sair antes do fim, com tempo para o ultimo fazer a curva.
    CHECK(kFimDosBugs >= n.cacaDoBug);
    CHECK(kFimDosBugs >= d.cacaDoBug);
    CHECK(d.entreBugs < n.entreBugs);
    CHECK(d.entreRevoadas < n.entreRevoadas);
    CHECK(d.bugsDaRevoada > n.bugsDaRevoada);
    CHECK(d.velocidadeDosBugs > n.velocidadeDosBugs);
    // No Dificil o bug corre mais e vira mais: a curva dele fecha mais que a do Normal.
    CHECK(d.velocidadeDosBugs / d.giroDoBug < n.velocidadeDosBugs / n.giroDoBug);
    CHECK(kPremioPorBugConhecido > 0.0f);
}

TEST_CASE("Lancamento: os bugs conhecidos saem do NENHUM em revoadas, em leque, sem um cruzar o outro") {
    using namespace Lancamento;
    for (const Dificuldade::Nivel nivel : {Dificuldade::Nivel::Normal, Dificuldade::Nivel::Dificil}) {
        const Degrau g = DegrauDo(nivel);
        REQUIRE(g.bugsDaRevoada >= 1);
        REQUIRE(g.bugsDaRevoada <= kLetrasQueSoltamBugs);
        for (int r = 0; r < 8; ++r) {
            // Cada bug da revoada sai de uma letra do NENHUM, e nenhuma letra solta dois.
            std::set<int> letras;
            for (int k = 0; k < g.bugsDaRevoada; ++k) {
                const int l = LetraDaRevoada(k, g.bugsDaRevoada, r);
                CHECK(l >= 0);
                CHECK(l < kLetrasQueSoltamBugs);
                letras.insert(l);
            }
            CHECK(letras.size() == static_cast<size_t>(g.bugsDaRevoada));
        }
    }
    // Com menos bugs que letras, a revoada seguinte sai de outras letras.
    CHECK(LetraDaRevoada(0, 3, 0) != LetraDaRevoada(0, 3, 1));
    // O leque: com o aluno embaixo, a letra da esquerda sai mais para a esquerda, e todas descem...
    for (int l = 0; l + 1 < kLetrasQueSoltamBugs; ++l) {
        const float a = Math::ToRadians(RumoDaRevoada(l, 90.0f)), b = Math::ToRadians(RumoDaRevoada(l + 1, 90.0f));
        CHECK(Math::Cos(a) < Math::Cos(b));
        CHECK(Math::Sin(a) > 0.0f);
        CHECK(Math::Sin(b) > 0.0f);
    }
    // ... e o leque e simetrico em volta do rumo ao aluno.
    CHECK(RumoDaRevoada(0, 90.0f) - 90.0f == doctest::Approx(90.0f - RumoDaRevoada(kLetrasQueSoltamBugs - 1, 90.0f)));
    // A revoada so sai quando a linha ja subiu, bem acima do chao do aluno.
    CHECK(kRevoadaDesde < 1.0f - 2.0f * kChao / kCampo.h);
}

TEST_CASE("Lancamento: o bug conhecido vira aos poucos para o aluno, pelo lado mais curto") {
    using namespace Lancamento;
    CHECK(Virar(0.0f, 10.0f, 5.0f) == doctest::Approx(5.0f));
    CHECK(Virar(0.0f, 3.0f, 5.0f) == doctest::Approx(3.0f));
    CHECK(Virar(0.0f, -10.0f, 5.0f) == doctest::Approx(-5.0f));
    CHECK(Virar(90.0f, 90.0f, 5.0f) == doctest::Approx(90.0f));
    // De 350 para 10 sao 20 graus para a frente, e nao 340 para tras.
    CHECK(Virar(350.0f, 10.0f, 5.0f) == doctest::Approx(355.0f));
    CHECK(Virar(10.0f, 350.0f, 5.0f) == doctest::Approx(5.0f));
    // Na caca, ele vira o bastante para fazer a curva, mas nao para dar a volta.
    for (const Dificuldade::Nivel nivel : {Dificuldade::Nivel::Normal, Dificuldade::Nivel::Dificil}) {
        const Degrau g = DegrauDo(nivel);
        CHECK(g.giroDoBug * g.cacaDoBug > 90.0f);
        CHECK(g.giroDoBug * g.cacaDoBug < 180.0f);
    }
}

// ---- A interface: a camera ----

TEST_CASE("HudHostil: a camera avisa, fica livre e volta; o aviso conta 3-2-1 e da tempo de deslizar") {
    using namespace HudHostil;
    CHECK(CameraEm(0.0f) == Camera::Aviso);
    CHECK(CameraEm(kAvisoDaCamera - 0.01f) == Camera::Aviso);
    CHECK(CameraEm(kAvisoDaCamera + 0.01f) == Camera::Livre);
    CHECK(CameraEm(kDevolveACamera + 0.01f) == Camera::Volta);
    CHECK(kDevolveACamera < kDuracoes[kEtapaDaCamera]);
    CHECK(kDeslizaAteAAncora < kAvisoDaCamera / 2.0f);
    // A contagem: nada no comeco, e depois 3, 2, 1, sem pular nenhum.
    CHECK(ContagemDaCamera(0.0f) == 0);
    std::vector<int> vistos;
    for (float te = 0.0f; te < kAvisoDaCamera; te += 0.01f) {
        const int n = ContagemDaCamera(te);
        if (n > 0 && (vistos.empty() || vistos.back() != n)) vistos.push_back(n);
    }
    CHECK(vistos == std::vector<int>{3, 2, 1});
    CHECK(ContagemDaCamera(kAvisoDaCamera + 0.1f) == 0);
    CHECK(std::string(kEtapas[kEtapaDaCamera]) == "Camera");
}

TEST_CASE("HudHostil: com a camera, o mundo anda ao contrario do manche, e o professor nao sai da tela") {
    using namespace HudHostil;
    const JogosDigitais::Campo c{0.0f, 0.0f, 1200.0f, 720.0f};
    // A camera vai para a direita: o mundo vai para a esquerda, o quanto o aluno andaria.
    const Vector2 passo = PassoDoMundo(Vector2(300.0f, -100.0f), 0.5f);
    CHECK(passo.x == doctest::Approx(-150.0f));
    CHECK(passo.y == doctest::Approx(50.0f));
    // A ancora: embaixo e no meio; na dupla, um de cada lado.
    const Vector2 sozinho = AncoraDaCamera(c, 0, 1);
    CHECK(sozinho.x == doctest::Approx(600.0f));
    CHECK(sozinho.y > c.h * 0.6f);
    CHECK(AncoraDaCamera(c, 0, 2).x < sozinho.x);
    CHECK(AncoraDaCamera(c, 1, 2).x > sozinho.x);
    // O professor fica dentro da tela, e nunca desce ate o aluno.
    const Vector2 fora = ProfessorNaTela(Vector2(-300.0f, 900.0f), c, 48.0f, kFundoDoProfessor);
    CHECK(fora.x == doctest::Approx(48.0f));
    CHECK(fora.y == doctest::Approx(c.h * kFundoDoProfessor));
    CHECK(fora.y < AncoraDaCamera(c, 0, 1).y - 100.0f);
    const Vector2 dentro = ProfessorNaTela(Vector2(500.0f, 200.0f), c, 48.0f, kFundoDoProfessor);
    CHECK(dentro.x == doctest::Approx(500.0f));
    CHECK(dentro.y == doctest::Approx(200.0f));
    // O Dificil atira mais.
    const Degrau n = DegrauDo(Dificuldade::Nivel::Normal), d = DegrauDo(Dificuldade::Nivel::Dificil);
    CHECK(d.entreAneisDaCamera < n.entreAneisDaCamera);
    CHECK(d.entreCaixas < n.entreCaixas);
    CHECK(kLongeDaCaixa > 150.0f);
}

TEST_CASE("HudHostil: a camera vem em tomadas, e o menu do professor pausa entre elas") {
    using namespace HudHostil;
    CHECK(CameraEm(kAvisoDaCamera + 0.1f) == Camera::Livre);
    CHECK(CameraEm(kMenusDaCamera[0] + 0.1f) == Camera::Menu);
    CHECK(CameraEm(kMenusDaCamera[0] + kDuracaoDosMenus[0] + 0.1f) == Camera::Invertida);
    CHECK(CameraEm(kMenusDaCamera[1] + 0.1f) == Camera::Menu);
    CHECK(CameraEm(kMenusDaCamera[1] + kDuracaoDosMenus[1] + 0.1f) == Camera::Suave);
    CHECK(CameraEm(kDevolveACamera + 0.1f) == Camera::Volta);
    CHECK(kDevolveACamera < kDuracoes[kEtapaDaCamera]);
    // Cada tomada dura pelo menos 4 s: tempo de entender o que mudou - e de apanhar por isso.
    CHECK(kMenusDaCamera[0] - kAvisoDaCamera >= 4.0f);
    CHECK(kMenusDaCamera[1] - (kMenusDaCamera[0] + kDuracaoDosMenus[0]) >= 4.0f);
    CHECK(kDevolveACamera - (kMenusDaCamera[1] + kDuracaoDosMenus[1]) >= 4.0f);
    // No menu (e no aviso) nada anda.
    CHECK_FALSE(CameraAnda(Camera::Menu));
    CHECK_FALSE(CameraAnda(Camera::Aviso));
    CHECK(CameraAnda(Camera::Livre));
    CHECK(CameraAnda(Camera::Invertida));
    CHECK(CameraAnda(Camera::Suave));
    CHECK(MenuDaCameraEm(kMenusDaCamera[0] + 0.5f) == 0);
    CHECK(MenuDaCameraEm(kMenusDaCamera[1] + 0.5f) == 1);
    CHECK(MenuDaCameraEm(kAvisoDaCamera + 1.0f) == -1);
    CHECK(MenuDaCameraEm(kDevolveACamera + 0.5f) == -1);
}

TEST_CASE("HudHostil: o menu do professor - a pausa, a linha dele, e cada clique muda uma opcao") {
    using namespace HudHostil;
    for (const bool dificil : {false, true}) {
        CAPTURE(dificil);
        for (int menu = 0; menu < 2; ++menu) {
            CAPTURE(menu);
            // Todo menu comeca na pausa, na primeira linha, e passa pela linha dele.
            const QuadroDoMenu abre = MenuDaCamera(menu, 0.0f, dificil);
            CHECK(abre.tela == TelaDoMenu::Pausa);
            CHECK(abre.foco == 0);
            int cliques = 0;
            bool linhaDele = false, opcoes = false;
            const float dura = kDuracaoDosMenus[static_cast<size_t>(menu)];
            for (float s = 0.0f; s <= dura; s += 0.005f) {
                const QuadroDoMenu q = MenuDaCamera(menu, s, dificil);
                CHECK(q.cliques >= cliques);
                CHECK(q.cliques <= cliques + 1);   // um clique de cada vez
                cliques = q.cliques;
                CHECK(q.foco >= 0);
                CHECK(q.foco <= kLinhaDeVoltar);
                if (q.tela == TelaDoMenu::Pausa && q.foco == kLinhaDoProfessor) linhaDele = true;
                if (q.tela == TelaDoMenu::Opcoes) opcoes = true;
            }
            CHECK(linhaDele);
            CHECK(opcoes);
            // Fecha antes do fim: um respiro antes de o jogo voltar.
            CHECK(MenuDaCamera(menu, dura - 0.05f, dificil).tela == TelaDoMenu::Fechado);
        }
        // O primeiro so inverte os eixos.
        const OpcoesDaCamera primeiro = MenuDaCamera(0, 1e9f, dificil).mostradas;
        CHECK(primeiro.inverter);
        CHECK(primeiro.suavizacao == 0);
        CHECK_FALSE(primeiro.tremor);
        // O segundo: a suavizacao a 90% e o tremor; no Normal desinverte, no Dificil nao.
        const OpcoesDaCamera segundo = MenuDaCamera(1, 1e9f, dificil).mostradas;
        CHECK(segundo.suavizacao == 90);
        CHECK(segundo.tremor);
        CHECK(segundo.inverter == dificil);
        // O que vale e o que o menu deixou - so quando ele fecha.
        CHECK_FALSE(OpcoesDaCameraEm(kMenusDaCamera[0] + 1.9f, dificil).inverter);
        CHECK(OpcoesDaCameraEm(kMenusDaCamera[0] + kDuracaoDosMenus[0] + 0.01f, dificil).inverter);
        CHECK(OpcoesDaCameraEm(kMenusDaCamera[1] + 1.0f, dificil).suavizacao == 0);
        const OpcoesDaCamera suave = OpcoesDaCameraEm(kMenusDaCamera[1] + kDuracaoDosMenus[1] + 0.01f, dificil);
        CHECK(suave.suavizacao == segundo.suavizacao);
        CHECK(suave.tremor == segundo.tremor);
        CHECK(suave.inverter == segundo.inverter);
        CHECK_FALSE(OpcoesDaCameraEm(0.0f, dificil).inverter);
    }
    // As linhas: cada opcao diz o seu valor, e a ultima volta ao jogo.
    const auto linhas = LinhasDasOpcoes(OpcoesDaCamera{true, 60, false});
    CHECK(linhas[0] == "Inverter eixos: SIM");
    CHECK(linhas[1] == "Suavização: 60%");
    CHECK(linhas[2] == "Tremor de tela: NÃO");
    CHECK(linhas[kLinhaDeVoltar] == "Voltar ao jogo");
    // A linha dele vem depois das da pausa de verdade.
    CHECK(kLinhaDoProfessor == Pausa::kQuantas);
}

TEST_CASE("HudHostil: invertida a camera vai ao contrario, suave ela escorrega, e o tremor e sempre o mesmo") {
    using namespace HudHostil;
    const Vector2 manche(300.0f, 0.0f);
    // Sem opcao: a camera faz o que o manche manda, na hora.
    CHECK(VelocidadeDaCamera(Vector2::Zero, manche, OpcoesDaCamera{}, 0.016f).x == doctest::Approx(300.0f));
    // Invertida: ao contrario, nos dois eixos.
    OpcoesDaCamera invertida;
    invertida.inverter = true;
    const Vector2 contrario = VelocidadeDaCamera(Vector2::Zero, Vector2(300.0f, -120.0f), invertida, 0.016f);
    CHECK(contrario.x == doctest::Approx(-300.0f));
    CHECK(contrario.y == doctest::Approx(120.0f));
    // Suave: na meia-vida chega a metade, depois chega inteira, e continua andando quando o manche solta.
    OpcoesDaCamera suave;
    suave.suavizacao = 90;
    Vector2 v = Vector2::Zero;
    for (int k = 0; k < 210; ++k) v = VelocidadeDaCamera(v, manche, suave, kMeiaVidaDaSuavizacao / 210.0f);
    CHECK(v.x == doctest::Approx(150.0f).epsilon(0.01));
    for (int k = 0; k < 400; ++k) v = VelocidadeDaCamera(v, manche, suave, 0.016f);
    CHECK(v.x == doctest::Approx(300.0f).epsilon(0.01));
    CHECK(VelocidadeDaCamera(v, Vector2::Zero, suave, 0.1f).x > 100.0f);
    // Menos suavizacao, menos escorrega.
    OpcoesDaCamera pouca;
    pouca.suavizacao = 30;
    CHECK(VelocidadeDaCamera(Vector2::Zero, manche, pouca, 0.1f).x > VelocidadeDaCamera(Vector2::Zero, manche, suave, 0.1f).x);
    // O tremor: sem sorteio, sem passar da amplitude, e o pisao e o mais forte.
    CHECK(Tremor(0.37f, 10.0f).x == doctest::Approx(Tremor(0.37f, 10.0f).x));
    float maior = 0.0f;
    for (float s = 0.0f; s < 5.0f; s += 0.005f) maior = std::max(maior, Tremor(s, 10.0f).Length());
    CHECK(maior <= 10.0f * 1.4143f);
    CHECK(maior > 5.0f);
    CHECK(ForcaDoTremor(0.0f) == doctest::Approx(1.0f));
    CHECK(ForcaDoTremor(kEntrePisoes * 0.9f) < 0.4f);
    CHECK(ForcaDoTremor(kEntrePisoes * 0.9f) >= kTremorDeFundo);
    // Os pisoes: um a cada kEntrePisoes, cada um contado uma vez.
    int pisoes = 0;
    float antes = -1.0f;
    for (float s = 0.0f; s < 4.0f * kEntrePisoes - 0.01f; s += 0.016f) {
        if (Pisou(antes, s)) ++pisoes;
        antes = s;
    }
    CHECK(pisoes == 4);
    // O Dificil treme mais.
    CHECK(DegrauDo(Dificuldade::Nivel::Dificil).tremorDaCamera > DegrauDo(Dificuldade::Nivel::Normal).tremorDaCamera);
}

TEST_CASE("IaDoInimigo: o hot reload ensina a investida - mira, avanca, bate na parede e fica tonto") {
    using namespace IaDoInimigo;
    const Degrau g = DegrauDo(Dificuldade::Nivel::Normal);
    CHECK(VersaoEm(0.0f) == 0);
    CHECK(VersaoEm(kRecargas[0] + 0.01f) == 1);
    CHECK(VersaoEm(kRecargas[1] + 0.01f) == 2);
    CHECK(kRecargas[1] + kMostraARecarga < HudHostil::kDuracoes[HudHostil::kEtapaDoInimigo]);
    Percepcao p;
    p.distancia = 200.0f;
    p.blocos = 40;
    p.rumo = Vector2(1.0f, 0.0f);
    // Sem a recarga, ele so persegue.
    Ia ia;
    ia.estado = Estado::Persegue;
    for (int k = 0; k < 300; ++k) Passo(ia, p, 0.016f, g);
    CHECK(ia.estado == Estado::Persegue);
    // Com a versao 1: corre um pouco e mira - parado, e a mira machuca.
    ia = Ia{};
    ia.estado = Estado::Persegue;
    ia.versao = 1;
    float t = 0.0f;
    while (ia.estado == Estado::Persegue && t < 5.0f) {
        Passo(ia, p, 0.016f, g);
        t += 0.016f;
    }
    REQUIRE(ia.estado == Estado::Mira);
    CHECK(t >= kPersegueAntesDaMira - 0.02f);
    CHECK(Rapidez(ia, g) == doctest::Approx(0.0f));
    CHECK(Machuca(Estado::Mira));
    CHECK(Machuca(Estado::Investida));
    // A linha segue o aluno...
    p.rumo = Vector2(0.0f, 1.0f);
    Passo(ia, p, 0.016f, g);
    CHECK(ia.rumoDaInvestida.y == doctest::Approx(1.0f));
    // ...e trava no fim da mira.
    while (ia.estado == Estado::Mira && ia.noEstado < g.mira - kTravaDaMira + 0.02f) Passo(ia, p, 0.016f, g);
    p.rumo = Vector2(-1.0f, 0.0f);
    Passo(ia, p, 0.016f, g);
    CHECK(ia.rumoDaInvestida.y == doctest::Approx(1.0f));
    while (ia.estado == Estado::Mira) Passo(ia, p, 0.016f, g);
    // A investida: em linha reta, muito mais rapido que a perseguicao.
    REQUIRE(ia.estado == Estado::Investida);
    CHECK(Rapidez(ia, g) == doctest::Approx(g.investida));
    CHECK(g.investida > 3.0f * g.maxima);
    // Bateu na parede: tonto pelo tempo da parede, e volta a perseguir.
    p.bateuNaParede = true;
    Passo(ia, p, 0.016f, g);
    REQUIRE(ia.estado == Estado::Atordoado);
    p.bateuNaParede = false;
    float tonto = 0.0f;
    while (ia.estado == Estado::Atordoado && tonto < 5.0f) {
        Passo(ia, p, 0.016f, g);
        tonto += 0.016f;
    }
    CHECK(tonto == doctest::Approx(g.tontoNaParede).epsilon(0.05));
    CHECK(ia.estado == Estado::Persegue);
    // A investida que nao bate em nada acaba, e ele volta a perseguir com folego para recuperar.
    ia = Ia{};
    ia.estado = Estado::Investida;
    ia.versao = 1;
    for (float s = 0.0f; s < g.duracaoDaInvestida + 0.05f; s += 0.016f) Passo(ia, p, 0.016f, g);
    CHECK(ia.estado == Estado::Persegue);
    CHECK(ia.folego > 0.0f);
    // O power-up e o olho tambem valem na mira e na investida.
    for (const Estado e : {Estado::Mira, Estado::Investida}) {
        Ia a;
        a.estado = e;
        a.versao = 1;
        Percepcao q = p;
        q.pegouOPoder = true;
        Passo(a, q, 0.016f, g);
        CHECK(a.estado == Estado::Fugindo);
        Ia b;
        b.estado = e;
        b.versao = 1;
        Percepcao r = p;
        r.olhoAtingido = true;
        Passo(b, r, 0.016f, g);
        CHECK(b.estado == Estado::Atordoado);
        CHECK(b.tontura == doctest::Approx(g.atordoado));
    }
    // O Dificil mira mais rapido e avanca mais forte.
    const Degrau d = DegrauDo(Dificuldade::Nivel::Dificil);
    CHECK(d.mira < g.mira);
    CHECK(d.investida > g.investida);
    CHECK(d.entreInvestidas < g.entreInvestidas);
}

TEST_CASE("IaDoInimigo: o painel da recarga escreve letra por letra, e a previsao mira adiante do aluno") {
    using namespace IaDoInimigo;
    const Degrau g = DegrauDo(Dificuldade::Nivel::Normal);
    // As linhas sao uma diff, com os numeros do degrau.
    for (int k = 0; k < 2; ++k) {
        const auto linhas = CodigoDaRecarga(k, g);
        REQUIRE(linhas.size() >= 3u);
        CHECK(linhas[0].rfind("//", 0) == 0);
        for (size_t i = 1; i < linhas.size(); ++i) CHECK((linhas[i][0] == '+' || linhas[i][0] == '-'));
    }
    CHECK(CodigoDaRecarga(0, g)[1].find(std::to_string(static_cast<int>(g.raioDaInvestida))) != std::string::npos);
    CHECK(CodigoDaRecarga(1, g).back().find("0,6") != std::string::npos);
    // Letra, e nao byte: o acento conta uma.
    const std::vector<std::string> linhas = {"ab", "ção"};
    CHECK(CodigoEscrito(linhas, 0.0f) == std::vector<std::string>{"", ""});
    CHECK(CodigoEscrito(linhas, 3.5f / kLetrasPorSegundo) == std::vector<std::string>{"ab", "ç"});
    CHECK(CodigoEscrito(linhas, 100.0f) == linhas);
    // A previsao: adiante, pela velocidade, sem sair do campo.
    const JogosDigitais::Campo c{0.0f, 0.0f, 1200.0f, 720.0f};
    const Vector2 adiante = Previsao(Vector2(100.0f, 100.0f), Vector2(300.0f, 0.0f), 0.5f, c);
    CHECK(adiante.x == doctest::Approx(250.0f));
    CHECK(adiante.y == doctest::Approx(100.0f));
    CHECK(Previsao(Vector2(1190.0f, 100.0f), Vector2(300.0f, 0.0f), 1.0f, c).x <= c.w);
}

TEST_CASE("HudHostil: a parede do cenario tem um vao que a camera alcanca, e a camera nao sai do mundo") {
    using namespace HudHostil;
    const JogosDigitais::Campo c{0.0f, 0.0f, 1200.0f, 720.0f};
    const int n = CaixasNaParede(c);
    CHECK(static_cast<float>(n) * kLadoDaCaixaDaParede >= c.w + 2.0f * kAlemDaBorda);
    Variacao::Sorteio s(7u);
    const float ancora = AncoraDaCamera(c, 0, 1).x;
    for (int k = 0; k < 200; ++k) {
        const bool dupla = k % 2 == 1;
        const float camera = s.Real(-kLimiteDaCameraX, kLimiteDaCameraX);
        const float de = ancora - kLimiteDaCameraX - camera + 40.0f, ate = ancora + kLimiteDaCameraX - camera - 40.0f;
        const int primeira = ComecoDoVao(s, c, 3, dupla, de, ate);
        const float meio = MeioDoVao(c, primeira, 3, dupla);
        // Dentro do campo, longe das bordas, e onde a camera presa no mundo ainda o leva ao aluno.
        const float meiaLargura = dupla ? 0.5f * static_cast<float>(kEntreOsVaos) * kLadoDaCaixaDaParede : 0.0f;
        CHECK(meio - meiaLargura >= c.x + 4.0f * kLadoDaCaixaDaParede);
        CHECK(meio + meiaLargura <= c.x + c.w - 4.0f * kLadoDaCaixaDaParede);
        CHECK(meio >= de - 1e-3f);
        CHECK(meio <= ate + 1e-3f);
        CHECK(std::fabs(CameraNoMundo(Vector2(camera + meio - ancora, 0.0f)).x - (camera + meio - ancora)) < 1e-3f);
        // Cada vao e de tres caixas, e a parede passa da borda dos dois lados.
        const auto caixas = CaixasDaParede(c, 150.0f, primeira, 3, dupla);
        CHECK(static_cast<int>(caixas.size()) == n - (dupla ? 6 : 3));
        CHECK(caixas.front().x < c.x - kAlemDaBorda + kLadoDaCaixaDaParede);
        CHECK(caixas.back().x > c.x + c.w + kAlemDaBorda - kLadoDaCaixaDaParede);
        // Com o meio alinhado no meio da camera, cada aluno tem o seu vao: nenhuma caixa a menos de
        // meio vao (e meia caixa) dele - na dupla, com 20 px de folga a menos.
        const std::vector<float> alunos = dupla ? std::vector<float>{meio - kAfastamentoNaDupla, meio + kAfastamentoNaDupla}
                                                : std::vector<float>{meio};
        for (const float x : alunos) {
            for (const Vector2& p : caixas) CHECK(std::fabs(p.x - x) >= 2.0f * kLadoDaCaixaDaParede - (dupla ? 20.0f : 0.0f) - 1e-3f);
        }
    }
    // A camera fica no mundo.
    CHECK(CameraNoMundo(Vector2(9999.0f, -9999.0f)).x == doctest::Approx(kLimiteDaCameraX));
    CHECK(CameraNoMundo(Vector2(9999.0f, -9999.0f)).y == doctest::Approx(-kLimiteDaCameraY));
    CHECK(CameraNoMundo(Vector2(10.0f, 20.0f)).x == doctest::Approx(10.0f));
    // O Dificil rola mais paredes, mais rapido.
    const Degrau g = DegrauDo(Dificuldade::Nivel::Normal), d = DegrauDo(Dificuldade::Nivel::Dificil);
    CHECK(d.entreParedes < g.entreParedes);
    CHECK(d.velocidadeDaParede > g.velocidadeDaParede);
    CHECK(g.primeiraParede < kMenusDaCamera[0] - kAvisoDaCamera);
}

// ---- A musica: as notas do tamanho do volume, e a pausa de verdade que desfaz em parte ----

TEST_CASE("HudHostil: a musica vem entre a barra e a camera, e as notas crescem com o volume") {
    using namespace HudHostil;
    CHECK(std::string(kEtapas[kEtapaDaMusica]) == "Musica");
    CHECK(kEtapaDaMusica == kEtapaDaBarraDePe + 1);
    CHECK(kEtapaDaCamera == kEtapaDaMusica + 1);
    CHECK(kDuracaoDaFase == doctest::Approx(80.0f));
    // O tamanho dobra a cada tres passos: no maximo e kLadoNoMaximo, no piso um quarto.
    CHECK(LadoDoBloco(kVolumeMaximo) == doctest::Approx(kLadoNoMaximo));
    CHECK(LadoDoBloco(kPisoDoVolume) == doctest::Approx(kLadoNoMaximo / 4.0f));
    CHECK(LadoDoBloco(kVolumeDeSempre) == doctest::Approx(25.4f).epsilon(0.01));
    for (int v = 1; v <= kVolumeMaximo; ++v) CHECK(LadoDoBloco(static_cast<float>(v)) > LadoDoBloco(static_cast<float>(v - 1)));
    CHECK(LadoDoBloco(99.0f) == doctest::Approx(kLadoNoMaximo));
    // E a musica acompanha: no de sempre, o volume de sempre.
    CHECK(FatorDaMusica(static_cast<float>(kVolumeDeSempre)) == doctest::Approx(1.0f));
    CHECK(FatorDaMusica(static_cast<float>(kVolumeMaximo)) > FatorDaMusica(static_cast<float>(kPisoDoVolume)));
    // Os pisos: o professor sobe do de sempre, e o aluno desce ate o piso - abaixo do de sempre, mas
    // nao ate o zero.
    CHECK(kPisoDoVolume > 0);
    CHECK(kPisoDoVolume < kVolumeDeSempre);
    // As duas notas: cada linha com a largura da nota, e a barra de cima nas colunas 2 a 6.
    for (const auto* forma : {&kColcheias, &kSemicolcheias}) {
        for (const char* linha : *forma) CHECK(std::string(linha).size() == static_cast<size_t>(kLarguraDaNota));
        CHECK(std::string((*forma)[0]) == "..#####");
    }
    // Os blocos: um por '#', no lado pedido, e a nota centrada na caixa de 7 x 8.
    for (int forma = 0; forma < 2; ++forma) {
        const auto& mapa = forma == 0 ? kColcheias : kSemicolcheias;
        int cheios = 0;
        for (const char* linha : mapa) cheios += static_cast<int>(std::count(linha, linha + kLarguraDaNota, '#'));
        const auto blocos = BlocosDaNota(forma, Vector2(500.0f, 300.0f), 10.0f);
        CHECK(static_cast<int>(blocos.size()) == cheios);
        float xmin = 1e9f, xmax = -1e9f, ymin = 1e9f, ymax = -1e9f;
        for (const Vector2& b : blocos) {
            xmin = std::min(xmin, b.x);
            xmax = std::max(xmax, b.x);
            ymin = std::min(ymin, b.y);
            ymax = std::max(ymax, b.y);
        }
        CHECK(xmin == doctest::Approx(470.0f));
        CHECK(xmax == doctest::Approx(530.0f));
        CHECK(ymin == doctest::Approx(265.0f));
        CHECK(ymax == doctest::Approx(335.0f));
    }
    // A fileira: um quarto do campo entre as notas, as pares meio passo para o lado, e todas ainda no
    // campo no tamanho maximo.
    const float passo = PassoDasNotas(kCampo);
    const float meia = 0.5f * static_cast<float>(kLarguraDaNota) * kLadoNoMaximo;
    for (int fileira = 0; fileira < 4; ++fileira) {
        const auto xs = NotasDaFileira(kCampo, fileira);
        REQUIRE(xs.size() >= 4u);
        for (size_t k = 1; k < xs.size(); ++k) CHECK(xs[k] - xs[k - 1] == doctest::Approx(passo));
        for (const float x : xs) {
            CHECK(x + meia > kCampo.x);
            CHECK(x - meia < kCampo.x + kCampo.w);
        }
        // Cobre o campo de ponta a ponta.
        CHECK(xs.front() - meia <= kCampo.x);
        CHECK(xs.back() + meia >= kCampo.x + kCampo.w);
        const float desvio = std::fmod(xs.front() - kCampo.x + 10.0f * passo, passo);
        CHECK(desvio == doctest::Approx(fileira % 2 == 0 ? 0.5f * passo : 0.0f).epsilon(0.001));
    }
    // No fim da etapa a musica acaba: as notas encolhem ate sumir.
    CHECK(FimDaMusica(0.0f) == doctest::Approx(1.0f));
    CHECK(FimDaMusica(kDuracoes[kEtapaDaMusica] - kSemFileirasNoFim) == doctest::Approx(1.0f));
    CHECK(FimDaMusica(kDuracoes[kEtapaDaMusica] - 0.5f * kSemFileirasNoFim) == doctest::Approx(0.5f));
    CHECK(FimDaMusica(kDuracoes[kEtapaDaMusica]) == doctest::Approx(0.0f));
    // O Dificil manda as fileiras mais juntas e mais rapidas.
    const Degrau g = DegrauDo(Dificuldade::Nivel::Normal), d = DegrauDo(Dificuldade::Nivel::Dificil);
    CHECK(d.entreFileiras < g.entreFileiras);
    CHECK(d.quedaDasNotas > g.quedaDasNotas);
    // Cada bloco tira menos que um tiro. Dentro da parede, o aluno e acertado a cada fim de
    // invencibilidade: por segundo, ela custa mais no Dificil, mas nao o triplo do Normal.
    CHECK(g.pesoDaNota > 0.0f);
    CHECK(g.pesoDaNota < 1.0f);
    CHECK(d.pesoDaNota > 0.0f);
    const float porSegundoNoNormal = g.pesoDaNota / Dificuldade::Invencibilidade(Dificuldade::Nivel::Normal);
    const float porSegundoNoDificil = d.pesoDaNota / Dificuldade::Invencibilidade(Dificuldade::Nivel::Dificil);
    CHECK(porSegundoNoDificil > porSegundoNoNormal);
    CHECK(porSegundoNoDificil <= 2.0f * porSegundoNoNormal);
}

TEST_CASE("HudHostil: no 10 a fileira de notas e uma parede; no piso que o aluno alcanca, ha por onde passar") {
    using namespace HudHostil;
    // Todo jeito de misturar as duas notas, nas duas fileiras.
    for (int fileira = 0; fileira < 2; ++fileira) {
        for (const unsigned formas : {0x00u, 0x3Fu, 0x15u, 0x2Au}) {
            CAPTURE(fileira);
            CAPTURE(formas);
            // No maximo, nem com o campo inteiro (o aluno so chega a um desenho da borda).
            CHECK_FALSE(AtravessaAFileira(BlocosDaFileira(kVolumeMaximo, fileira, formas), LadoDoBloco(kVolumeMaximo), 0.0f));
            CHECK_FALSE(AtravessaAFileira(BlocosDaFileira(9.0f, fileira, formas), LadoDoBloco(9.0f), 0.0f));
            // No piso, e no de sempre, passa - mesmo preso a um desenho da borda.
            CHECK(AtravessaAFileira(BlocosDaFileira(kPisoDoVolume, fileira, formas), LadoDoBloco(kPisoDoVolume), kChao));
            CHECK(AtravessaAFileira(BlocosDaFileira(kVolumeDeSempre, fileira, formas), LadoDoBloco(kVolumeDeSempre), kChao));
        }
    }
    // Entre uma fileira e a seguinte, no piso, sobra mais de meio segundo de campo livre.
    for (const auto nivel : {Dificuldade::Nivel::Normal, Dificuldade::Nivel::Dificil}) {
        const Degrau g = DegrauDo(nivel);
        const float altura = static_cast<float>(kAlturaDaNota) * LadoDoBloco(kPisoDoVolume);
        CHECK((g.entreFileiras * g.quedaDasNotas - altura) / g.quedaDasNotas > 0.5f);
        // No 10, as fileiras se encostam: nem entre elas ha onde ficar.
        CHECK(static_cast<float>(kAlturaDaNota) * LadoDoBloco(kVolumeMaximo) > g.entreFileiras * g.quedaDasNotas);
    }
}

TEST_CASE("HudHostil: o menu da musica - o cursor vai a linha dele, sobe o volume ate 10 e fecha") {
    using namespace HudHostil;
    for (int menu = 0; menu < 2; ++menu) {
        for (const int de : {kVolumeDeSempre, kPisoDoVolume, 8, 9}) {
            CAPTURE(menu);
            CAPTURE(de);
            const float dura = DuracaoDoMenuDaMusica(menu, de);
            const QuadroDaMusica abre = MenuDaMusica(menu, 0.0f, de);
            CHECK(abre.aberto);
            CHECK(abre.foco == 0);
            CHECK(abre.volume == de);
            int cliques = 0, volume = de;
            bool naLinha = false;
            for (float s = 0.0f; s <= dura; s += 0.005f) {
                const QuadroDaMusica q = MenuDaMusica(menu, s, de);
                CHECK(q.cliques >= cliques);
                CHECK(q.cliques <= cliques + 1);   // um clique de cada vez
                CHECK(q.volume >= volume);
                CHECK(q.volume <= volume + 1);
                // O volume so sobe com o cursor na linha dele.
                if (q.volume != volume) CHECK(q.foco == kLinhaDoProfessor);
                if (q.foco == kLinhaDoProfessor) naLinha = true;
                cliques = q.cliques;
                volume = q.volume;
            }
            CHECK(naLinha);
            CHECK(volume == kVolumeMaximo);
            CHECK(cliques == kVolumeMaximo - de + 1);   // os do volume e o do Continuar
            // Fecha no Continuar, com um respiro antes de o jogo voltar.
            const QuadroDaMusica fim = MenuDaMusica(menu, dura - 0.05f, de);
            CHECK_FALSE(fim.aberto);
            CHECK(fim.foco == 0);
            CHECK(MenuDaMusica(menu, dura - 0.3f, de).aberto);
        }
    }
    // O segundo ja sabe o caminho: e mais rapido.
    CHECK(DuracaoDoMenuDaMusica(1, kPisoDoVolume) < DuracaoDoMenuDaMusica(0, kPisoDoVolume));
    // Os dois cabem na etapa: o primeiro fecha bem antes do segundo, e o segundo bem antes do fim.
    CHECK(kPrimeiraFileira < kMenuDaMusica);
    CHECK(kMenuDaMusica + DuracaoDoMenuDaMusica(0, kVolumeDeSempre) + 3.0f < kSegundoMenuDaMusica);
    CHECK(kSegundoMenuDaMusica + DuracaoDoMenuDaMusica(1, kPisoDoVolume) + 2.0f < kDuracoes[kEtapaDaMusica] - kSemFileirasNoFim);
    // A linha dele, na pausa dele e na de verdade, vem depois das de sempre.
    CHECK(std::string(kLinhaDaMusica) == "Música");
}

TEST_CASE("HudHostil: na pausa de verdade o aluno desfaz o que o professor fez - mas so ate o piso") {
    using namespace HudHostil;
    // O SIM do professor e o grau cheio; o piso e o grau do meio.
    const GrausDaCamera tudo = GrausDe(OpcoesDaCamera{true, 90, true});
    CHECK(tudo.inverter == 2);
    CHECK(tudo.suavizacao == 90);
    CHECK(tudo.tremor == 2);
    const GrausDaCamera piso = PisoDe(tudo);
    CHECK(piso.inverter == 1);
    CHECK(piso.suavizacao == kPisoDaSuavizacao);
    CHECK(piso.tremor == 1);
    // O que o professor nao mexeu nao tem piso, nem cadeado.
    const GrausDaCamera nada = GrausDe(OpcoesDaCamera{});
    CHECK(PisoDe(nada).inverter == 0);
    CHECK(PisoDe(nada).suavizacao == 0);
    CHECK_FALSE(Travada(nada, nada, 0));
    const AjusteDaCamera parado = AjustarACamera(nada, nada, 1, -1);
    CHECK_FALSE(parado.mudou);
    CHECK_FALSE(parado.travou);

    // O inverter: do SIM ao "so horizontal", e dai nao passa - o cadeado.
    AjusteDaCamera a = AjustarACamera(tudo, tudo, 0, -1);
    CHECK(a.mudou);
    CHECK_FALSE(a.travou);
    CHECK(a.graus.inverter == 1);
    CHECK(Travada(a.graus, tudo, 0));
    a = AjustarACamera(a.graus, tudo, 0, -1);
    CHECK_FALSE(a.mudou);
    CHECK(a.travou);
    CHECK(a.graus.inverter == 1);
    // E volta para cima, mas so ate o que o professor pos.
    a = AjustarACamera(a.graus, tudo, 0, +1);
    CHECK(a.graus.inverter == 2);
    a = AjustarACamera(a.graus, tudo, 0, +1);
    CHECK_FALSE(a.mudou);
    CHECK_FALSE(a.travou);
    // A suavizacao desce de 10 em 10 ate o piso; o tremor, ao fraco.
    GrausDaCamera g = tudo;
    int passos = 0;
    for (;;) {
        const AjusteDaCamera s = AjustarACamera(g, tudo, 1, -1);
        if (!s.mudou) {
            CHECK(s.travou);
            break;
        }
        g = s.graus;
        ++passos;
    }
    CHECK(g.suavizacao == kPisoDaSuavizacao);
    CHECK(passos == (90 - kPisoDaSuavizacao) / kPassoDaSuavizacao);
    g = AjustarACamera(g, tudo, 2, -1).graus;
    CHECK(g.tremor == 1);
    CHECK(AjustarACamera(g, tudo, 2, -1).travou);
    // As outras opcoes nao mexem quando uma muda.
    CHECK(g.inverter == 2);
    CHECK_FALSE(Travada(g, tudo, 0));
    CHECK(Travada(g, tudo, 1));
    CHECK(Travada(g, tudo, 2));

    // As linhas que o aluno ve.
    const auto linhas = LinhasDoAluno(GrausDaCamera{1, 40, 1});
    CHECK(linhas[0] == "Inverter eixos: SÓ O X");
    CHECK(linhas[1] == "Suavização: 40%");
    CHECK(linhas[2] == "Tremor de tela: FRACO");
    CHECK(linhas[3] == "Voltar");
    CHECK(LinhasDoAluno(tudo)[0] == "Inverter eixos: SIM");
    CHECK(LinhasDoAluno(nada)[2] == "Tremor de tela: NÃO");

    // O volume: do 10 ao piso, e o cadeado; para cima, ate o que o professor pos.
    AjusteDoVolume v{kVolumeMaximo};
    int descidas = 0;
    for (;;) {
        const AjusteDoVolume s = AjustarOVolume(v.volume, kVolumeMaximo, -1);
        if (!s.mudou) {
            CHECK(s.travou);
            break;
        }
        v = s;
        ++descidas;
    }
    CHECK(v.volume == kPisoDoVolume);
    CHECK(descidas == kVolumeMaximo - kPisoDoVolume);
    CHECK(AjustarOVolume(kPisoDoVolume, kVolumeMaximo, +1).volume == kPisoDoVolume + 1);
    CHECK_FALSE(AjustarOVolume(kVolumeMaximo, kVolumeMaximo, +1).mudou);
    CHECK_FALSE(AjustarOVolume(kVolumeMaximo, kVolumeMaximo, +1).travou);
    CHECK(PisoDoVolume(kVolumeMaximo) == kPisoDoVolume);
    // Antes de o professor subir, o de sempre: nada a desfazer, e nada a travar.
    CHECK(PisoDoVolume(kVolumeDeSempre) == kVolumeDeSempre);
    CHECK_FALSE(AjustarOVolume(kVolumeDeSempre, kVolumeDeSempre, -1).mudou);

    // O menu seguinte dele vale por cima - mas so no que ele mexeu.
    const GrausDaCamera antes = GrausDe(OpcoesDaCamera{true, 0, false});
    const GrausDaCamera doAluno{1, 0, 0};
    // No Normal ele desinverte e liga o resto: o inverter vai a zero, o resto ao que ele pos.
    const GrausDaCamera normal = GrausDepoisDoMenu(doAluno, antes, GrausDe(OpcoesDaCamera{false, 90, true}));
    CHECK(normal.inverter == 0);
    CHECK(normal.suavizacao == 90);
    CHECK(normal.tremor == 2);
    // No Dificil ele nao toca no inverter: fica como o aluno deixou.
    const GrausDaCamera dificil = GrausDepoisDoMenu(doAluno, antes, GrausDe(OpcoesDaCamera{true, 90, true}));
    CHECK(dificil.inverter == 1);
    CHECK(dificil.suavizacao == 90);
    // A devolucao da camera zera tudo.
    const GrausDaCamera volta = GrausDepoisDoMenu(GrausDaCamera{1, 40, 1}, tudo, nada);
    CHECK(volta.inverter == 0);
    CHECK(volta.suavizacao == 0);
    CHECK(volta.tremor == 0);
}

TEST_CASE("HudHostil: o inverter do meio so troca o eixo horizontal, e o tremor fraco treme menos") {
    using namespace HudHostil;
    const Vector2 manche(300.0f, -120.0f);
    const Vector2 meio = VelocidadeDaCamera(Vector2::Zero, manche, GrausDaCamera{1, 0, 0}, 0.016f);
    CHECK(meio.x == doctest::Approx(-300.0f));
    CHECK(meio.y == doctest::Approx(-120.0f));
    const Vector2 cheio = VelocidadeDaCamera(Vector2::Zero, manche, GrausDaCamera{2, 0, 0}, 0.016f);
    CHECK(cheio.x == doctest::Approx(-300.0f));
    CHECK(cheio.y == doctest::Approx(120.0f));
    // As opcoes do professor sao os graus cheios, quadro a quadro.
    Vector2 a = Vector2::Zero, b = Vector2::Zero;
    const OpcoesDaCamera o{true, 90, true};
    for (int k = 0; k < 50; ++k) {
        a = VelocidadeDaCamera(a, manche, o, 0.016f);
        b = VelocidadeDaCamera(b, manche, GrausDe(o), 0.016f);
        CHECK(a.x == b.x);
        CHECK(a.y == b.y);
    }
    // Menos suavizacao, menos escorrega: o piso ja ajuda.
    CHECK(VelocidadeDaCamera(Vector2::Zero, manche, GrausDaCamera{0, kPisoDaSuavizacao, 0}, 0.1f).x >
          VelocidadeDaCamera(Vector2::Zero, manche, GrausDaCamera{0, 90, 0}, 0.1f).x);
    CHECK(AmplitudeDoTremor(0, 10.0f) == doctest::Approx(0.0f));
    CHECK(AmplitudeDoTremor(1, 10.0f) == doctest::Approx(10.0f * kTremorFraco));
    CHECK(AmplitudeDoTremor(2, 10.0f) == doctest::Approx(10.0f));
}

//
// O Lucas Ferreira (INF 216 - Projeto e Implementacao de Jogos Digitais): a camada pura das sete provas e
// dos creditos.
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
}

TEST_CASE("JogosDigitais: sete provas e os creditos, cada padrao uma fase, e so os creditos nao pagam a fase limpa") {
    using JogosDigitais::DuracaoDa;
    // A barra tem tres etapas, e a fisica quatro (um lado cada); as outras provas sao uma coisa so.
    ConferirEtapas(HudHostil::kDuracoes, DuracaoDa(HudHostil::kFase));
    ConferirEtapas(Gravidade::kDuracoes, DuracaoDa(Gravidade::kFase));
    CHECK(DuracaoDa(HudHostil::kFase) == doctest::Approx(HudHostil::kDuracaoDaFase));
    CHECK(DuracaoDa(HudHostil::kFaseDaCamera) == doctest::Approx(HudHostil::kDuracaoDaCamera));
    CHECK(DuracaoDa(RegrasTrocadas::kFaseDoFogoAmigo) == doctest::Approx(RegrasTrocadas::kDuracaoDoFogoAmigo));
    CHECK(DuracaoDa(RegrasTrocadas::kFaseDoFps) == doctest::Approx(RegrasTrocadas::kDuracaoDoFps));
    CHECK(DuracaoDa(RegrasTrocadas::kFaseDoSave) == doctest::Approx(RegrasTrocadas::kDuracaoDoSave));
    CHECK(DuracaoDa(TresPoderes::kFase) == doctest::Approx(TresPoderes::kDuracaoDaFase));
    CHECK(DuracaoDa(Lancamento::kFase) == doctest::Approx(Lancamento::kDuracaoDaFase));
    // Cada padrao e uma fase do jogo: oito nomes diferentes, na ordem dos States.
    const std::vector<std::string> ordem = {HudHostil::kFase, HudHostil::kFaseDaCamera, Gravidade::kFase,
                                            RegrasTrocadas::kFaseDoFogoAmigo, RegrasTrocadas::kFaseDoFps,
                                            RegrasTrocadas::kFaseDoSave, TresPoderes::kFase, Lancamento::kFase};
    CHECK(ordem == std::vector<std::string>{"StateOne", "StateTwo", "StateThree", "StateFour", "StateFive",
                                            "StateSix", "StateSeven", "StateFinal"});
    std::set<std::string> fases(ordem.begin(), ordem.end());
    CHECK(fases.size() == 8u);
    // Nenhuma e curta demais para o glitch que a abre, nem longa demais.
    for (const std::string& f : ordem) {
        CAPTURE(f);
        CHECK(DuracaoDa(f) >= 15.0f);
        CHECK(DuracaoDa(f) <= 40.0f);
        CHECK(JogosDigitais::kGlitch < 0.1f * DuracaoDa(f));
    }
    // A fase limpa: as sete provas pagam o mesmo, e os creditos (sem perigo) nada.
    for (size_t k = 0; k + 1 < ordem.size(); ++k) {
        CHECK(JogosDigitais::FatorDaFaseLimpa(ordem[k]) == doctest::Approx(JogosDigitais::kFatorDaFaseLimpa));
    }
    CHECK(JogosDigitais::FatorDaFaseLimpa(Lancamento::kFase) == doctest::Approx(0.0f));
    // Sete provas pagam, juntas, o que as tres de um professor de sempre pagam.
    CHECK(7.0f * JogosDigitais::kFatorDaFaseLimpa == doctest::Approx(3.0f));
    // Cada acerto paga o fator dele - menos na prova dos poderes, em que o poder ja multiplica os acertos.
    for (const std::string& f : ordem) {
        CAPTURE(f);
        const float fator = JogosDigitais::FatorDoGanhoDa(f);
        if (f == TresPoderes::kFase) {
            CHECK(fator == doctest::Approx(JogosDigitais::kFatorDoGanho * TresPoderes::kFatorDoGanhoNosPoderes));
            CHECK(fator < JogosDigitais::kFatorDoGanho);
        } else {
            CHECK(fator == doctest::Approx(JogosDigitais::kFatorDoGanho));
        }
    }
}

// ---- A barra da nota: a abertura ----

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
    CHECK(IdaDePe(d) >= doctest::Approx(1.0f));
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

// ---- As regras do jogo: o fogo amigo, o FPS e o save ----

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

TEST_CASE("RegrasTrocadas: a cobrinha anda na grade, da a volta nas bordas e nunca entra no proprio corpo") {
    using namespace RegrasTrocadas;
    const Grade g = GradeDo(kCampo);
    CHECK(g.colunas == static_cast<int>(kCampo.w / kCelula));
    CHECK(g.linhas == static_cast<int>(kCampo.h / kCelula));
    // A celula e o centro dela: ida e volta, e a grade fica dentro do campo.
    for (const Celula k : {Celula{0, 0}, Celula{g.colunas - 1, g.linhas - 1}, Celula{7, 9}}) {
        const Vector2 c = CentroDa(k, kCampo);
        CHECK(CelulaDe(c, kCampo) == k);
        CHECK(c.x > kCampo.x);
        CHECK(c.x < kCampo.x + kCampo.w);
        CHECK(c.y > kCampo.y);
        CHECK(c.y < kCampo.y + kCampo.h);
    }
    // Quem sai por uma borda volta pela do outro lado.
    CHECK(Vizinha(Celula{g.colunas - 1, 3}, 0, g) == Celula{0, 3});
    CHECK(Vizinha(Celula{0, 3}, 2, g) == Celula{g.colunas - 1, 3});
    CHECK(Vizinha(Celula{4, 0}, 3, g) == Celula{4, g.linhas - 1});
    CHECK(Vizinha(Celula{4, g.linhas - 1}, 1, g) == Celula{4, 0});
    // A distancia conta a volta, se for mais perto.
    CHECK(DistanciaNaVolta(Celula{0, 0}, Celula{g.colunas - 1, 0}, g) == 1);
    CHECK(DistanciaNaVolta(Celula{0, 0}, Celula{3, 4}, g) == 7);
    // A primeira entra pela esquerda, para a direita; a segunda, pela direita, para a esquerda.
    const Cobra a = CobraNova(0, 5, 9, g), b = CobraNova(1, 5, 9, g);
    CHECK(a.corpo.front() == Celula{0, 5});
    CHECK(a.rumo == 0);
    CHECK(b.corpo.front() == Celula{g.colunas - 1, 5});
    CHECK(b.rumo == 2);
    CHECK(a.comprimento == 9);

    for (const unsigned semente : {1u, 7u, 42u, 2026u}) {
        CAPTURE(semente);
        Variacao::Sorteio s(semente);
        Cobra c = CobraNova(0, 4, 6, g);
        // Antes de kReta celulas ela so segue, mesmo com o alvo atras dela.
        for (int k = 0; k < kReta; ++k) {
            RegrasTrocadas::Andar(c, Celula{g.colunas / 2, g.linhas - 2}, g, s);
            CHECK(c.rumo == 0);
        }
        // Cresce ate o comprimento, uma celula por passo, e nao passa dele.
        CHECK(static_cast<int>(c.corpo.size()) == kReta + 1);
        Celula alvo{g.colunas / 2, g.linhas / 2};
        for (int passo = 0; passo < 400; ++passo) {
            if (passo % 37 == 0) alvo = Celula{s.Inteiro(0, g.colunas - 1), s.Inteiro(0, g.linhas - 1)};
            const Celula antes = c.corpo.front();
            const int rumoAntes = c.rumo;
            RegrasTrocadas::Andar(c, alvo, g, s);
            // Uma celula por passo, e nunca para tras.
            CHECK(DistanciaNaVolta(antes, c.corpo.front(), g) == 1);
            CHECK(c.rumo != (rumoAntes + 2) % 4);
            CHECK(static_cast<int>(c.corpo.size()) <= c.comprimento);
            // A cabeca nunca cai no proprio corpo.
            for (size_t i = 1; i < c.corpo.size(); ++i) CHECK_FALSE(c.corpo[i] == c.corpo.front());
            // E o corpo e continuo: cada bloco encosta no seguinte.
            for (size_t i = 1; i < c.corpo.size(); ++i) CHECK(DistanciaNaVolta(c.corpo[i - 1], c.corpo[i], g) == 1);
        }
        CHECK(static_cast<int>(c.corpo.size()) == 6);
    }

    // Ela vai atras do aluno: chega perto pelo caminho mais curto e, como so vira depois de kReta
    // celulas, fica rondando ali - sem se enrolar nele de uma vez.
    for (unsigned semente = 1; semente <= 40; ++semente) {
        CAPTURE(semente);
        Variacao::Sorteio s(semente);
        Cobra c = CobraNova(0, 2, 5, g);
        const Celula alvo{g.colunas / 2, g.linhas - 3};
        int chegou = -1, longe = 0;
        for (int passo = 0; passo < 200; ++passo) {
            RegrasTrocadas::Andar(c, alvo, g, s);
            const int d = DistanciaNaVolta(c.corpo.front(), alvo, g);
            if (chegou < 0 && d <= 1) chegou = passo;
            if (chegou >= 0) longe = std::max(longe, d);
        }
        REQUIRE(chegou >= 0);
        // (o caminho mais curto aqui da a volta por cima: o alvo esta mais perto pela borda de baixo)
        CHECK(chegou <= 2 * DistanciaNaVolta(Celula{0, 2}, alvo, g));
        CHECK(longe <= 3 * kReta);
    }
    // Sao duas, e no Dificil andam mais rapido e crescem mais.
    const Degrau n = DegrauDo(Dificuldade::Nivel::Normal), d = DegrauDo(Dificuldade::Nivel::Dificil);
    CHECK(n.cobras == 2);
    CHECK(d.cobras == 2);
    CHECK(d.passoDaCobra < n.passoDaCobra);
    CHECK(d.maximoDaCobra >= n.maximoDaCobra);
    CHECK(n.comprimentoDaCobra <= n.maximoDaCobra);
    CHECK(kEntraACobra > kAvisoDaCobra);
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
    CHECK(kUltimoSave < kDuracaoDoSave - 1.5f);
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

// ---- A prova final: os creditos ----

TEST_CASE("RegrasTrocadas: o save so anda onde o centro do aluno chega") {
    using namespace RegrasTrocadas;
    // O aluno para o centro a um desenho das bordas (Player::PrenderNoCampo): o save nunca vai alem.
    const JogosDigitais::Campo area = AreaDoSave(kCampo, Vector2(kChao, kChao));
    CHECK(area.x == doctest::Approx(kCampo.x + kChao));
    CHECK(area.x + area.w == doctest::Approx(kCampo.x + kCampo.w - kChao));
    CHECK(area.y == doctest::Approx(kCampo.y + kTopoDoSave));
    CHECK(area.y + area.h == doctest::Approx(kCampo.y + kCampo.h - kChao));
    // Fugindo do aluno, encostado na parede, o save fica onde o aluno chega a ele.
    Variacao::Sorteio s(9u);
    for (int k = 0; k < 400; ++k) {
        const Vector2 p(kCampo.x + s.Real(-200.0f, kCampo.w + 200.0f), kCampo.y + s.Real(-200.0f, kCampo.h + 200.0f));
        const Vector2 preso = JogosDigitais::Prender(p, area, 20.0f, 20.0f);
        CHECK(preso.x >= kCampo.x + kChao - 1e-3f);
        CHECK(preso.x <= kCampo.x + kCampo.w - kChao + 1e-3f);
        CHECK(preso.y <= kCampo.y + kCampo.h - kChao + 1e-3f);
    }
    // E o save anda devagar: bem menos que o aluno, mesmo com a nota longe da dele.
    CHECK(kSaveRapido < 200.0f);
    CHECK(RapidezDoSave(90.0f, 10.0f) == doctest::Approx(kSaveRapido));
}

TEST_CASE("TresPoderes: tres poderes diferentes, uma capsula para cada, e o que sobra voa para o professor") {
    using namespace TresPoderes;
    std::set<int> vistos;
    for (unsigned semente = 1; semente <= 60; ++semente) {
        Variacao::Sorteio s(semente);
        const auto tres = Sortear(s);
        CHECK(tres[0] != tres[1]);
        CHECK(tres[0] != tres[2]);
        CHECK(tres[1] != tres[2]);
        for (const Poder p : tres) vistos.insert(static_cast<int>(p));
    }
    // Cada poder sai em alguma luta, e cada um tem o seu nome.
    CHECK(static_cast<int>(vistos.size()) == kPoderes);
    std::set<std::string> nomes;
    for (int k = 0; k < kPoderes; ++k) nomes.insert(NomeDo(static_cast<Poder>(k)));
    CHECK(static_cast<int>(nomes.size()) == kPoderes);
    CHECK(nomes.count("") == 0);
    // As capsulas descem de cima do campo e boiam lado a lado, longe uma da outra, antes de a escolha
    // acabar.
    for (int k = 0; k < 3; ++k) {
        CHECK(LugarDaCapsula(k, 0.0f, kCampo).y < kCampo.y);
        const Vector2 pouso = LugarDaCapsula(k, kChegadaDasCapsulas + 1.0f, kCampo);
        CHECK(pouso.y == doctest::Approx(kCampo.y + kCampo.h * kAlturaDasCapsulas).epsilon(0.02));
        CHECK(pouso.x == doctest::Approx(kCampo.x + kCampo.w * static_cast<float>(k + 1) / 4.0f));
    }
    CHECK(LugarDaCapsula(1, 3.0f, kCampo).x - LugarDaCapsula(0, 3.0f, kCampo).x > 4.0f * kRaioDaCapsula);
    CHECK(kChegadaDasCapsulas + 3.0f < kFimDaEscolha);
    // O voo: sai de onde a capsula estava e chega no dono.
    const Vector2 de(300.0f, 400.0f), para(600.0f, 120.0f);
    CHECK(NoVoo(de, para, 0.0f).x == doctest::Approx(de.x));
    CHECK(NoVoo(de, para, kVooDaCapsula).x == doctest::Approx(para.x));
    CHECK(NoVoo(de, para, kVooDaCapsula + 1.0f).y == doctest::Approx(para.y));
}

TEST_CASE("TresPoderes: o escudo liga em ciclos, o teleguiado vira sem acelerar, o ricochete so quica para dentro") {
    using namespace TresPoderes;
    // O escudo: kEscudo ligado a cada kCicloDoEscudo.
    CHECK(EscudoLigado(0.0f));
    CHECK(EscudoLigado(kEscudo - 0.01f));
    CHECK_FALSE(EscudoLigado(kEscudo + 0.01f));
    CHECK(EscudoLigado(kCicloDoEscudo + 0.01f));
    CHECK_FALSE(EscudoLigado(-0.5f));
    CHECK(kEscudo < kCicloDoEscudo / 2.0f);
    // O teleguiado vira ate o giro pedido, para o alvo, e a velocidade fica.
    const Vector2 p(600.0f, 600.0f), v(0.0f, -400.0f);
    const Vector2 alvo(900.0f, 600.0f);   // a direita: 90 graus de onde o tiro vai
    const Vector2 virado = Guiar(p, v, alvo, 30.0f);
    CHECK(virado.Length() == doctest::Approx(v.Length()));
    const float girou = std::acos(std::clamp(Vector2::Dot(virado, v) / (v.Length() * v.Length()), -1.0f, 1.0f));
    CHECK(girou == doctest::Approx(Math::ToRadians(30.0f)).epsilon(0.01));
    CHECK(virado.x > 0.0f);
    // Com giro de sobra, aponta direto para o alvo.
    const Vector2 direto = Guiar(p, v, alvo, 180.0f);
    CHECK(direto.y == doctest::Approx(0.0f).epsilon(0.001));
    CHECK(direto.x == doctest::Approx(400.0f));
    // O ricochete: quica so na borda que vale, e so de quem vai para fora.
    const Vector2 saindo(-300.0f, 0.0f);
    CHECK(Quicar(Vector2(kCampo.x - 1.0f, 300.0f), saindo, kCampo, true, false, false).x == doctest::Approx(300.0f));
    CHECK(Quicar(Vector2(kCampo.x - 1.0f, 300.0f), Vector2(300.0f, 0.0f), kCampo, true, false, false).x
          == doctest::Approx(300.0f));
    CHECK(Quicar(Vector2(kCampo.x - 1.0f, 300.0f), saindo, kCampo, false, true, true).x == doctest::Approx(-300.0f));
    CHECK(Quicar(Vector2(400.0f, kCampo.y - 1.0f), Vector2(0.0f, -200.0f), kCampo, false, true, false).y
          == doctest::Approx(200.0f));
    CHECK(Quicar(Vector2(400.0f, kCampo.y + kCampo.h + 1.0f), Vector2(0.0f, 200.0f), kCampo, false, false, true).y
          == doctest::Approx(-200.0f));
    CHECK(Quicar(Vector2(400.0f, 300.0f), Vector2(50.0f, 60.0f), kCampo, true, true, true).x == doctest::Approx(50.0f));
    // O drone orbita o dono a kRaioDoDrone, e da a volta em kVoltaDoDrone.
    const Vector2 dono(500.0f, 500.0f);
    for (float s = 0.0f; s < 5.0f; s += 0.37f) CHECK((LugarDoDrone(dono, s) - dono).Length() == doctest::Approx(kRaioDoDrone));
    CHECK((LugarDoDrone(dono, kVoltaDoDrone) - LugarDoDrone(dono, 0.0f)).Length() == doctest::Approx(0.0f).epsilon(0.01));
    // O gigante do aluno e maior que o do professor, e o Dificil atira mais.
    CHECK(kGiganteDoAluno > kGiganteDoProfessor);
    const Degrau n = DegrauDo(Dificuldade::Nivel::Normal), d = DegrauDo(Dificuldade::Nivel::Dificil);
    CHECK(d.entreAneis < n.entreAneis);
    CHECK(d.tirosDoAnel > n.tirosDoAnel);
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
    // O obrigado e a ultima linha.
    CHECK(UltimaLinha(static_cast<int>(kCreditos.size()) - 1));
    CHECK_FALSE(UltimaLinha(0));
}

TEST_CASE("Lancamento: os creditos sobem, param inteiros na tela, longe do aluno, e ficam ate o fim") {
    using namespace Lancamento;
    const int ultima = static_cast<int>(kCreditos.size()) - 1;
    for (const Dificuldade::Nivel nivel : {Dificuldade::Nivel::Normal, Dificuldade::Nivel::Dificil}) {
        CAPTURE(static_cast<int>(nivel));
        const Degrau g = DegrauDo(nivel);
        const float parada = ParadaDosCreditos(g.subida, kCampo);
        // Param com folga: o obrigado fica parado na tela kSegurarOsCreditos, pelo menos.
        CHECK(parada + kSegurarOsCreditos <= kDuracaoDaFase);
        // Antes de comecar, estao abaixo do campo; e sobem sem saltos, ate parar.
        CHECK(YDaLinha(0, 0.0f, g.subida, kCampo) > kCampo.y + kCampo.h);
        CHECK(YDaLinha(0, kComecoDosCreditos, g.subida, kCampo) > kCampo.y + kCampo.h);
        float antes = YDaLinha(3, 0.0f, g.subida, kCampo);
        for (float t = 0.0f; t < kDuracaoDaFase; t += 0.05f) {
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
    // No Dificil sobem um pouco mais depressa.
    CHECK(DegrauDo(Dificuldade::Nivel::Dificil).subida > DegrauDo(Dificuldade::Nivel::Normal).subida);
}

// ---- A camera ----

TEST_CASE("Lancamento: acender todas as letras vale pouco - o obrigado ja nasce aceso") {
    using namespace Lancamento;
    int todas = 0, doObrigado = 0;
    for (size_t i = 0; i < kCreditos.size(); ++i) {
        for (const char32_t c : Letras(kCreditos[i])) {
            if (!LetraSolida(c)) continue;
            ++todas;
            if (UltimaLinha(static_cast<int>(i))) ++doObrigado;
        }
    }
    CHECK(doObrigado > 0);
    CHECK(LetrasDosCreditos() == todas - doObrigado);
    // Todas juntas, uns cinco pontos crus: sem perigo nenhum, vale bem menos que uma prova.
    const float tudo = static_cast<float>(LetrasDosCreditos()) * kPremioPorLetra;
    CHECK(tudo > 3.0f);
    CHECK(tudo < 7.0f);
}

TEST_CASE("HudHostil: a camera avisa, fica livre e volta sozinha para casa, sem saltos") {
    using namespace HudHostil;
    CHECK(CameraEm(0.0f) == Camera::Aviso);
    CHECK(CameraEm(kAvisoDaCamera - 0.01f) == Camera::Aviso);
    CHECK(CameraEm(kAvisoDaCamera + 0.01f) == Camera::Livre);
    CHECK(CameraEm(kDevolveACamera + 0.01f) == Camera::Volta);
    CHECK(kDevolveACamera < kDuracaoDaCamera);
    CHECK(kDeslizaAteAAncora <= kAvisoDaCamera / 2.0f);
    // A volta: de onde ela estava ate a casa (zero) em kVoltaDaCamera, sem saltos, e la fica - antes
    // do fim da prova.
    CHECK(kDevolveACamera + kVoltaDaCamera < kDuracaoDaCamera);
    const Vector2 de(-380.0f, 150.0f);
    CHECK(CameraNaVolta(de, 0.0f).x == doctest::Approx(de.x));
    CHECK(CameraNaVolta(de, 0.0f).y == doctest::Approx(de.y));
    Vector2 antes = de;
    for (float s = 0.0f; s <= kVoltaDaCamera + 0.5f; s += 0.016f) {
        const Vector2 agora = CameraNaVolta(de, s);
        CHECK((agora - antes).Length() < 0.016f * 2.0f * de.Length() / kVoltaDaCamera);
        CHECK(agora.Length() <= de.Length() + 1e-3f);
        antes = agora;
    }
    CHECK(CameraNaVolta(de, kVoltaDaCamera).Length() == doctest::Approx(0.0f));
    CHECK(CameraNaVolta(de, kVoltaDaCamera + 3.0f).Length() == doctest::Approx(0.0f));
    // A camera so anda com o manche fora do aviso, do menu e da volta.
    CHECK_FALSE(CameraAnda(Camera::Volta));
    // O mundo da camera: ela nao sai dele, e a ancora fica no limite que ela alcanca.
    CHECK(CameraNoMundo(Vector2(9999.0f, -9999.0f)).x == doctest::Approx(kLimiteDaCameraX));
    CHECK(CameraNoMundo(Vector2(9999.0f, -9999.0f)).y == doctest::Approx(-kLimiteDaCameraY));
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
    CHECK(kDevolveACamera < kDuracaoDaCamera);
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
                CHECK(q.foco <= (q.tela == TelaDoMenu::Pausa ? kLinhaDoProfessor : kLinhaDeVoltar));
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

TEST_CASE("HudHostil: o vao de cada parede fica ao alcance do da anterior - a camera chega a tempo") {
    using namespace HudHostil;
    const JogosDigitais::Campo c{0.0f, 0.0f, 1200.0f, 720.0f};
    const float ancora = AncoraDaCamera(c, 0, 1).x;
    // A camera anda com o manche do aluno sem foco.
    CHECK(kRapidezDaCamera == doctest::Approx(RegrasTrocadas::kAlunoSemFoco));
    // A faixa so aperta; e, sem nada ao alcance, vira o ponto mais perto do vao de antes.
    float de = 100.0f, ate = 900.0f;
    PertoDoVaoAnterior(de, ate, 500.0f, 2.0f);
    CHECK(de == doctest::Approx(500.0f - AlcanceEntreVaos(2.0f)));
    CHECK(ate == doctest::Approx(500.0f + AlcanceEntreVaos(2.0f)));
    de = 100.0f;
    ate = 300.0f;
    PertoDoVaoAnterior(de, ate, 2000.0f, 2.0f);
    CHECK(de == doctest::Approx(300.0f));
    CHECK(ate == doctest::Approx(300.0f));
    for (const Dificuldade::Nivel nivel : {Dificuldade::Nivel::Normal, Dificuldade::Nivel::Dificil}) {
        CAPTURE(static_cast<int>(nivel));
        const Degrau g = DegrauDo(nivel);
        const float alcance = AlcanceEntreVaos(g.entreParedes);
        // O vao ainda varia (dois vaos para cada lado), e a camera anda isso entre as paredes, mesmo
        // presa um pouco no vao de agora.
        CHECK(alcance >= 2.0f * static_cast<float>(g.vaoDaParede) * kLadoDaCaixaDaParede);
        CHECK(alcance < kRapidezDaCamera * (g.entreParedes - kPresoNoVao));
        // Paredes seguidas, com a camera a caminho do vao de antes (o aluno indo para ele): cada vao novo
        // fica onde a camera o leva ao aluno, e perto do anterior, no mundo.
        Variacao::Sorteio s(11u);
        float camera = 0.0f;
        float vao = 0.0f;
        for (int k = 0; k < 300; ++k) {
            const float de0 = ancora - kLimiteDaCameraX - camera + 40.0f, ate0 = ancora + kLimiteDaCameraX - camera - 40.0f;
            float deX = de0, ateX = ate0;
            if (k > 0) PertoDoVaoAnterior(deX, ateX, vao - camera, g.entreParedes);
            CHECK(deX >= de0 - 1e-3f);
            CHECK(ateX <= ate0 + 1e-3f);
            const int primeira = ComecoDoVao(s, c, g.vaoDaParede, false, deX, ateX);
            const float meio = MeioDoVao(c, primeira, g.vaoDaParede, false);
            CHECK(meio >= de0 - 1e-3f);
            CHECK(meio <= ate0 + 1e-3f);
            if (k > 0) CHECK(std::fabs(meio + camera - vao) <= alcance + 1e-3f);
            vao = meio + camera;
            // Ate a proxima parede, a camera faz parte do caminho ate este vao.
            camera += (CameraNoMundo(Vector2(vao - ancora, 0.0f)).x - camera) * s.Real(0.0f, 1.0f);
        }
    }
}

TEST_CASE("HudHostil: duas paredes nunca nascem coladas - nem depois do menu, nem com a camera descendo") {
    using namespace HudHostil;
    for (const Dificuldade::Nivel nivel : {Dificuldade::Nivel::Normal, Dificuldade::Nivel::Dificil}) {
        CAPTURE(static_cast<int>(nivel));
        const Degrau g = DegrauDo(nivel);
        const auto cabe = [&g](const float y) { return CabeOutraParede(y, kAlturaDaParede, g.entreParedes, g.velocidadeDaParede); };
        // No ritmo de sempre, com a camera parada, a separacao nao atrasa ninguem - nem com o tremor.
        CHECK(cabe(kAlturaDaParede + g.entreParedes * g.velocidadeDaParede - g.tremorDaCamera));
        // O menu congelou a de antes meio segundo depois de nascer: a seguinte espera.
        CHECK_FALSE(cabe(kAlturaDaParede + 0.5f * g.velocidadeDaParede));
        // A camera desceu e levou a de antes para o alto (ou para acima dele): a seguinte espera.
        CHECK_FALSE(cabe(kAlturaDaParede));
        CHECK_FALSE(cabe(kAlturaDaParede + g.entreParedes * g.velocidadeDaParede - 2.0f * kLimiteDaCameraY));
        // Na menor separacao que passa, a camera ainda vai de um vao ao outro, o mais longe que se sorteia.
        const float tempo = kFolgaEntreAsParedes * g.entreParedes;
        CHECK(kRapidezDaCamera * (tempo - kPresoNoVao) > AlcanceEntreVaos(g.entreParedes));
    }
}

// ---- A pausa de verdade, que desfaz em parte o que ele mexeu na camera ----

TEST_CASE("HudHostil: na pausa de verdade o aluno desfaz o que o professor fez na camera - mas so ate o piso") {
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

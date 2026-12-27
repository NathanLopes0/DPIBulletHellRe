//
// A Fase Final da prova final do semestre (MotorDoJogo.h): as contas do motor do jogo, um ato para cada funcao do
// laco dele, e o que garante que cada um tem por onde passar.
//

#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <string>
#include <vector>

#include "../Source/Attacks/MotorDoJogo.h"
#include "../Source/Regras/Nota.h"

using namespace MotorDoJogo;

namespace {
    /// O campo da luta, em 1200 x 800.
    constexpr Campo kCampo{30.0f, 0.0f, 1140.0f, 715.0f};
    /// Quanto o aluno anda por segundo (Player::kVelocidade), e o raio do que o acerta mais o do pixel.
    constexpr float kAluno = 300.0f;
    constexpr float kCorpo = 26.0f;
    /// Um tempo de quem ve o aviso e aperta a tecla.
    constexpr float kReacao = 0.3f;
    constexpr Ato kAtos[] = {Ato::Entrada, Ato::Atualizacao, Ato::Desenho, Ato::Laco};
}

TEST_CASE("Motor do jogo: as sete provas duram o de sempre, e cada fase nova, o dela") {
    for (const char* fase : {"StateOne", "StateTwo", "StateThree", "StateFour", "StateFive", "StateSix", "StateSeven"}) {
        CAPTURE(fase);
        CHECK(DuracaoDa(fase) == doctest::Approx(JogosDigitais::DuracaoDa(fase)));
        CHECK(AtoDa(fase) == Ato::Nenhum);
        CHECK(FatorDoGanhoDa(fase) == doctest::Approx(JogosDigitais::FatorDoGanhoDa(fase)));
    }
    CHECK(DuracaoDa(kFaseDosCreditos) == doctest::Approx(kDuracaoDosCreditos));
    CHECK(DuracaoDa(kFaseDaQueda) == doctest::Approx(kDuracaoDaQueda));
    CHECK(DuracaoDa(kFaseDaEntrada) == doctest::Approx(kDuracaoDoAto));
    CHECK(DuracaoDa(kFaseDoLaco) == doctest::Approx(kDuracaoDoLaco));
    // Na queda nada machuca: limpa-la nao vale.
    CHECK(FatorDaFaseLimpaDa(kFaseDaQueda) == doctest::Approx(0.0f));
    CHECK(FatorDaFaseLimpaDa(kFaseDaEntrada) > 0.0f);
}

TEST_CASE("Motor do jogo: cada ato e uma funcao do laco, e o codigo do fundo acende a dela") {
    std::set<int> linhas;
    for (const Ato a : kAtos) {
        const std::string nome = NomeDo(a);
        CAPTURE(nome);
        REQUIRE(LinhaDo(a) >= 0);
        CHECK(std::string(kCodigo[static_cast<std::size_t>(LinhaDo(a))]).find(nome) != std::string::npos);
        linhas.insert(LinhaDo(a));
    }
    CHECK(linhas.size() == 4);
    CHECK(LinhaDo(Ato::Nenhum) == -1);
}

TEST_CASE("Motor do jogo: a nota de exame leva da setima prova aos creditos, e a de passar, deles a Fase Final") {
    CHECK(NotaMinimaNoFimDe(TresPoderes::kFase) == doctest::Approx(Nota::kNotaDeExame));
    CHECK(NotaMinimaNoFimDe(kFaseDosCreditos) == doctest::Approx(Nota::kNotaAprovacao));
    for (const char* fase : {"StateOne", "StateSix", kFaseDaQueda, kFaseDaEntrada, kFaseDoDesenho, kFaseDoLaco}) {
        CAPTURE(fase);
        CHECK(NotaMinimaNoFimDe(fase) == doctest::Approx(0.0f));
    }
}

TEST_CASE("Motor do jogo: o terminal escreve tudo antes de o motor acender, e ele se monta inteiro antes do primeiro ato") {
    const int ultima = static_cast<int>(kTerminal.size()) - 1;
    CHECK(LetrasNoTerminal(0, 20, kPrimeiraLinha) == 0);
    CHECK(LetrasNoTerminal(0, 20, kPrimeiraLinha + kEntreLinhasDoTerminal) == 20);
    CHECK(LetrasNoTerminal(1, 20, kPrimeiraLinha + kEntreLinhasDoTerminal * 0.9f) == 0);
    CHECK(LetrasNoTerminal(ultima, 30, kAcende) == 30);
    CHECK(Montado(kAcende) == doctest::Approx(0.0f));
    CHECK(Montado(kDuracaoDaQueda) == doctest::Approx(1.0f));
    CHECK(kAcende + kMontagem < kDuracaoDaQueda);
}

TEST_CASE("Motor do jogo: nenhum ato acaba antes de kMinimoDoAto, por mais que se acerte") {
    CHECK(PisoEm(0.0f, 27.0f) == doctest::Approx(1.0f));
    CHECK(PisoEm(27.0f * kMinimoDoAto * 0.5f, 27.0f) == doctest::Approx(0.5f));
    CHECK(PisoEm(27.0f * kMinimoDoAto - 0.1f, 27.0f) > 0.0f);
    CHECK(PisoEm(27.0f * kMinimoDoAto + 0.1f, 27.0f) == doctest::Approx(0.0f));
    CHECK(IntegridadeDo(Ato::Laco, 1) == 0.0f);
    for (const Ato a : kAtos) {
        if (a == Ato::Laco) continue;
        CHECK(IntegridadeDo(a, 1) > 0.0f);
        CHECK(IntegridadeDo(a, 2) == doctest::Approx(IntegridadeDo(a, 1) * kNaDupla));
    }
}

TEST_CASE("Motor do jogo: a selecao cabe no campo, nasce em cima do aluno, e ha tempo de sair dela") {
    for (std::uint32_t semente = 1; semente <= 200; ++semente) {
        CAPTURE(semente);
        Variacao::Sorteio s(semente);
        const Vector2 aluno(s.Real(kCampo.x + 34.0f, kCampo.x + kCampo.w - 34.0f), s.Real(kCampo.y + 200.0f, kCampo.y + kCampo.h - 34.0f));
        const Caixa c = SelecaoEm(s, aluno, kCampo);
        CHECK(c.Largura() == doctest::Approx(2.0f * kMeiaLargura));
        // So encolhe quando a saida ficaria longe, e nunca vira um risco.
        CHECK(c.Altura() <= 2.0f * kMeiaAltura + 0.01f);
        CHECK(c.Altura() > kMeiaAltura);
        CHECK(c.de.x >= kCampo.x);
        CHECK(c.de.y >= kCampo.y);
        CHECK(c.ate.x <= kCampo.x + kCampo.w);
        CHECK(c.ate.y <= kCampo.y + kCampo.h);
        CHECK(Dentro(c, aluno));
        // Quem ve o mouse apertar e corre para o lado mais perto sai antes de ele soltar.
        const Vector2 saida = Saida(c, aluno, kCampo, kCorpo);
        CHECK_FALSE(Dentro(c, saida, kCorpo - 1.0f));
        CHECK((saida - aluno).Length() / kAluno + kReacao < kArrasta);
        // Quem ja esta fora fica onde esta.
        CHECK((Saida(c, saida, kCampo, kCorpo - 1.0f) - saida).Length() == doctest::Approx(0.0f));
    }
    // O mouse cobre a caixa toda, de um canto ao outro.
    const Caixa c{Vector2(100.0f, 100.0f), Vector2(300.0f, 200.0f)};
    CHECK(Arrastada(c, 0.0f).Largura() == doctest::Approx(0.0f));
    CHECK(Arrastada(c, kArrasta).ate.x == doctest::Approx(300.0f));
    for (const Vector2& a : Alcas(c)) {
        CHECK(Dentro(c, a));
        CHECK_FALSE(Dentro(Caixa{c.de + Vector2(1.0f, 1.0f), c.ate - Vector2(1.0f, 1.0f)}, a));
    }
}

TEST_CASE("Motor do jogo: a sequencia do direcional tem um ponto que serve para todas as setas, e da tempo de chegar nele") {
    for (std::uint32_t semente = 1; semente <= 60; ++semente) {
        CAPTURE(semente);
        Variacao::Sorteio s(semente);
        const Vector2 aluno(s.Real(kCampo.x + 34.0f, kCampo.x + kCampo.w - 34.0f), kCampo.y + kCampo.h - 60.0f);
        const Sequencia q = Digitar(s, 4, aluno, kCampo);
        REQUIRE(q.teclas.size() == 4);
        for (std::size_t k = 0; k < q.teclas.size(); ++k) {
            CAPTURE(k);
            const Tecla& t = q.teclas[k];
            if (k > 0) CHECK(t.seta != q.teclas[k - 1].seta);
            // Parado no ponto, a parede passa com o corpo inteiro no vao.
            const float meio = NaVertical(t.seta) ? q.seguro.x : q.seguro.y;
            CHECK(std::fabs(t.vao - meio) + kCorpo < kVaoDaTecla / 2.0f + 10.0f);
            const std::vector<Vector2> parede = ParedeDa(t, kCampo);
            REQUIRE(parede.size() > 8);
            for (const Vector2& p : parede) CHECK(std::fabs((NaVertical(t.seta) ? p.x : p.y) - meio) > kCorpo);
        }
        // Enquanto ele mostra as setas, e ate a primeira parede chegar na metade de baixo do campo, da para ir ate la.
        const float temos = QuandoAperta(0, 4) + (q.seguro.y - kCampo.y) / kPixelNaVertical - kReacao;
        CHECK((q.seguro - aluno).Length() / kAluno < temos);
    }
    // Ele mostra todas antes de apertar a primeira.
    CHECK(QuandoAperta(0, 4) > kMostraCadaSeta * 4.0f);
}

TEST_CASE("Motor do jogo: os eventos do primeiro ato cabem nele, um de cada vez") {
    float livre = 0.0f;
    for (const Evento& e : kEventos) {
        CAPTURE(e.quando);
        CHECK(e.quando >= livre);
        // O que o evento ainda ocupa: a ultima selecao aberta, ou a ultima parede apertada.
        livre = e.quando + (e.comando == Comando::Selecao ? kEntreSelecoes * static_cast<float>(e.quantas - 1) + kArrasta
                                                          : QuandoAperta(e.quantas - 1, e.quantas));
        CHECK(livre < kDuracaoDoAto);
    }
}

TEST_CASE("Motor do jogo: cada fileira tem vaos de kVazias casas, e o da seguinte fica ao alcance") {
    Variacao::Sorteio s(5);
    int comeco = 0;
    // O mais curto que o passo fica entre uma fileira e a outra, com o pior caso do ato e o do laco.
    const float tempo = static_cast<float>(kPassosEntreFileiras) * std::min(kPassoRapido, 0.24f);
    for (int k = 0; k < 60; ++k) {
        CAPTURE(k);
        const std::vector<Andante> f = Fileira(comeco, kCampo);
        std::set<int> cheias;
        for (const Andante& a : f) {
            CHECK_FALSE(EhVao(a.onde.coluna, comeco));
            cheias.insert(a.onde.coluna);
        }
        // Toda janela de um periodo tem o vao inteiro.
        for (int c = 0; c + kCheias + kVazias <= Colunas(kCampo); ++c) {
            int vazias = 0;
            for (int d = 0; d < kCheias + kVazias; ++d) vazias += cheias.count(c + d) == 0;
            CHECK(vazias == kVazias);
        }
        const int depois = ProximoComeco(s, comeco);
        CHECK(depois != comeco);
        const int periodo = kCheias + kVazias;
        const int anda = std::min((depois - comeco + periodo) % periodo, (comeco - depois + periodo) % periodo);
        CHECK(anda <= kDesvioDaFileira);
        CHECK(static_cast<float>(anda) * kCasa / kAluno < tempo);
        comeco = depois;
    }
}

TEST_CASE("Motor do jogo: o passo so acelera, e os picos de dt cabem no ato") {
    float antes = EntrePassos(0.0f, kDuracaoDoAto);
    CHECK(antes == doctest::Approx(kPassoLento));
    for (float te = 1.0f; te <= kDuracaoDoAto; te += 1.0f) {
        const float agora = EntrePassos(te, kDuracaoDoAto);
        CHECK(agora < antes);
        antes = agora;
    }
    CHECK(antes == doctest::Approx(kPassoRapido));
    CHECK(PicosAte(0.0f) == 0);
    CHECK(PicosAte(kDuracaoDoAto) == static_cast<int>(kPicos.size()));
    for (std::size_t k = 1; k < kPicos.size(); ++k) CHECK(kPicos[k] - kPicos[k - 1] > kTravado * 2.0f);
    CHECK(kPicos.back() + kTravado < kDuracaoDoAto);
    // Travado, da tempo de ler tres casas adiante e sair de baixo.
    CHECK(kTravado > kReacao + 1.5f * kCasa / kAluno);
}

TEST_CASE("Motor do jogo: o trem anda numa linha so, e o anel sai para todos os lados de baixo") {
    for (const bool daDireita : {false, true}) {
        const std::vector<Andante> trem = Trem(9, daDireita, kCampo);
        REQUIRE(trem.size() == static_cast<std::size_t>(kVagoes));
        for (const Andante& a : trem) {
            CHECK(a.onde.linha == 9);
            CHECK(a.dl == 0);
            CHECK(a.dc == (daDireita ? -2 : 2));
        }
        CHECK(NoCampo(trem.front().onde, kCampo, 0));
        // O ultimo vagao ainda esta fora: ele entra andando.
        CHECK_FALSE(NoCampo(trem.back().onde, kCampo, 0));
    }
    const std::vector<Andante> anel = AnelNaGrade(Casa{14, 3});
    std::set<std::pair<int, int>> rumos;
    for (const Andante& a : anel) {
        CHECK(a.onde == Casa{14, 3});
        CHECK(a.dl >= 0);
        CHECK((a.dc != 0 || a.dl != 0));
        rumos.insert({a.dc, a.dl});
    }
    CHECK(rumos.size() == anel.size());
    CHECK(Depois(Andante{Casa{3, 4}, 1, 2}, 3) == Casa{6, 10});
}

TEST_CASE("Motor do jogo: na grade, a casa de um ponto e a que tem o centro mais perto dele") {
    for (const Casa k : {Casa{0, 0}, Casa{13, 8}, Casa{Colunas(kCampo) - 1, Linhas(kCampo) - 1}}) {
        CHECK(CasaDe(CentroDa(k, kCampo), kCampo) == k);
        CHECK(CasaDe(CentroDa(k, kCampo) + Vector2(kCasa * 0.45f, -kCasa * 0.45f), kCampo) == k);
    }
    // Fora do campo, a da borda.
    CHECK(CasaDe(Vector2(-500.0f, -500.0f), kCampo) == Casa{0, 0});
}

TEST_CASE("Motor do jogo: a varredura passa pelo campo inteiro, e so acende o que ficou logo atras") {
    CHECK(LinhaDeVarredura(0.0f, kCampo) == doctest::Approx(kCampo.y));
    CHECK(LinhaDeVarredura(kVarredura - 0.01f, kCampo) > kCampo.y + kCampo.h);
    CHECK(LuzDaVarredura(300.0f, 300.0f) == doctest::Approx(1.0f));
    CHECK(LuzDaVarredura(301.0f, 300.0f) == doctest::Approx(0.0f));
    CHECK(LuzDaVarredura(300.0f - kRastro - 1.0f, 300.0f) == doctest::Approx(0.0f));
    CHECK(LuzDaVarredura(250.0f, 300.0f) > LuzDaVarredura(200.0f, 300.0f));
}

TEST_CASE("Motor do jogo: entre um raio e o outro cabe quem joga, e o traco da tempo de sair") {
    const Vector2 motor(600.0f, 130.0f);
    const std::vector<float> raios = Raios(90.0f, 5);
    REQUIRE(raios.size() == 5);
    CHECK(raios[2] == doctest::Approx(90.0f));
    // Na altura de quem joga, o meio entre dois raios esta longe dos dois.
    for (const float y : {560.0f, 680.0f}) {
        const float a = Math::ToRadians(90.0f + kEntreRaios / 2.0f);
        const Vector2 meio = motor + Vector2(Math::Cos(a), Math::Sin(a)) * ((y - motor.y) / Math::Sin(a));
        for (const float graus : raios) CHECK(DistanciaAoRaio(meio, motor, graus) > kMeioRaio + kCorpo);
    }
    // Quem esta bem no meio de um sai no tempo do traco.
    CHECK((kMeioRaio + kCorpo) / kAluno + kReacao < kTraca);
    // Atras do motor o raio nao existe.
    CHECK(DistanciaAoRaio(motor - Vector2(0.0f, 80.0f), motor, 90.0f) == doctest::Approx(80.0f));
    CHECK(EntreRaiosEm(0.0f, 27.0f) > EntreRaiosEm(27.0f, 27.0f));
    CHECK(EntreRaiosEm(27.0f, 27.0f) > kTraca + kAcesos);
}

TEST_CASE("Motor do jogo: o laco da tres voltas, cada uma mais curta, e em cada uma passa pelas tres funcoes") {
    float soma = 0.0f;
    for (std::size_t v = 0; v < kVoltas.size(); ++v) {
        CAPTURE(v);
        if (v > 0) CHECK(kVoltas[v] < kVoltas[v - 1]);
        const float cada = kVoltas[v] / 3.0f;
        const Ato ordem[] = {Ato::Entrada, Ato::Atualizacao, Ato::Desenho};
        for (int k = 0; k < 3; ++k) {
            const NoLaco n = LacoEm(soma + cada * (static_cast<float>(k) + 0.5f));
            CHECK(n.volta == static_cast<int>(v));
            CHECK(n.ato == ordem[k]);
            CHECK(n.ha == doctest::Approx(cada / 2.0f).epsilon(0.01));
            CHECK(n.dura == doctest::Approx(cada));
        }
        soma += kVoltas[v];
    }
    CHECK(soma == doctest::Approx(kFimDoLaco));
    CHECK(LacoEm(kFimDoLaco + 0.1f).ato == Ato::Nenhum);
    // Depois delas ainda cabe o motor rachar e estourar.
    CHECK(kFimDoLaco + kRacha < kDuracaoDoLaco);
}

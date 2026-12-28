//
// O que o motor do jogo faz com o proprio jogo na Fase Final (TruquesDoMotor.h), a tela que se inclina
// (TelaInclinada.h), e a prova da cobra da prova final (CobrasDaFinal.h).
//

#include "doctest.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <string>
#include <vector>

#include "../Source/Attacks/CobrasDaFinal.h"
#include "../Source/Attacks/PalcoEm3D.h"
#include "../Source/Attacks/Trilha.h"
#include "../Source/Attacks/TruquesDoMotor.h"
#include "../Source/Interface/TelaInclinada.h"

namespace {
    /// O campo da luta, em 1200 x 800.
    constexpr JogosDigitais::Campo kCampo{0.0f, 0.0f, 1200.0f, 746.0f};
    constexpr float kAluno = 300.0f;    // Player::kVelocidade
    constexpr float kReacao = 0.3f;
    constexpr float kCorpo = 8.0f;

    float Longe(const Vector2 a, const Vector2 b) { return (a - b).Length(); }
}

// ---- A trilha ----

TEST_CASE("Trilha: a copia esta onde quem joga estava, e fica parada enquanto ele ficou") {
    Trilha t;
    for (int k = 0; k <= 60; ++k) t.Pisar(Vector2(100.0f + 5.0f * static_cast<float>(k), 500.0f), static_cast<float>(k) / 60.0f);
    // Parado de 1 s a 3 s; nada entra na trilha.
    for (int k = 61; k <= 180; ++k) t.Pisar(Vector2(400.0f, 500.0f), static_cast<float>(k) / 60.0f);
    CHECK(t.Em(0.5f).x == doctest::Approx(250.0f));
    CHECK(t.Em(2.9f).x == doctest::Approx(400.0f));
    // Antes do primeiro passo guardado, o primeiro.
    CHECK(t.Em(-5.0f).x == doctest::Approx(100.0f));
}

TEST_CASE("Trilha: o rabo segue o caminho, a distancias iguais, curva inclusive") {
    Trilha t;
    float quando = 0.0f;
    for (float x = 0.0f; x <= 200.0f; x += 5.0f) t.Pisar(Vector2(x, 0.0f), quando += 0.016f);
    for (float y = 5.0f; y <= 100.0f; y += 5.0f) t.Pisar(Vector2(200.0f, y), quando += 0.016f);
    const auto rabo = t.Atras(12, 24.0f);
    REQUIRE(rabo.size() == 12);
    // 24, 48, 72 e 96 px descendo a quina; o quinto, 20 px antes dela.
    CHECK(rabo[0].y == doctest::Approx(76.0f));
    CHECK(rabo[4].x == doctest::Approx(180.0f));
    CHECK(rabo[4].y == doctest::Approx(0.0f));
    // Sem caminho que chegue, menos pedacos.
    CHECK(t.Atras(40, 24.0f).size() == 12);
}

TEST_CASE("Trilha: ela nao cresce para sempre, e guarda o que a copia mais atrasada e o rabo inteiro pedem") {
    Trilha t;
    for (int k = 0; k < 60 * 60; ++k) {
        const float s = static_cast<float>(k) / 60.0f;
        t.Pisar(Vector2(600.0f + 300.0f * std::sin(s), 400.0f + 200.0f * std::cos(s * 1.3f)), s);
    }
    const auto rabo = t.Atras(CobrasDaFinal::kMaximoDoRabo, CobrasDaFinal::kEntrePedacos);
    CHECK(rabo.size() == static_cast<std::size_t>(CobrasDaFinal::kMaximoDoRabo));
    CHECK(TruquesDoMotor::kColadas.back().atraso < Trilha::kSegundos);
    const float de = 60.0f - TruquesDoMotor::kColadas.back().atraso;
    CHECK(Longe(t.Em(de), Vector2(600.0f + 300.0f * std::sin(de), 400.0f + 200.0f * std::cos(de * 1.3f))) < 10.0f);
}

// ---- As copias ----

TEST_CASE("Truques do motor: os tempos do ato 1 nao se atropelam") {
    using namespace TruquesDoMotor;
    using MotorDoJogo::kEventos;
    // O Ctrl+C vem depois da sequencia inteira, e o primeiro Ctrl+V depois do Ctrl+C.
    for (const auto& e : kEventos) {
        if (e.comando == MotorDoJogo::Comando::Sequencia) {
            CHECK(e.quando + MotorDoJogo::QuandoAperta(e.quantas - 1, e.quantas) + 1.9f <= kCopiaEm + 0.01f);
        } else {
            // Ninguem e selecionado enquanto e copiado, nem depois que a fila entra.
            const float fim = e.quando + MotorDoJogo::kEntreSelecoes * static_cast<float>(e.quantas - 1) + MotorDoJogo::kArrasta + MotorDoJogo::kSolta;
            CHECK((fim < kCopiaEm || e.quando > kColadas.front().quando));
            // E cada "Ctrl+V" so fica perigoso com o campo livre dela.
            for (const Colada& c : kColadas) CHECK((fim <= c.quando || e.quando >= c.quando + kMaterializa));
            CHECK(fim < kMontaAFila);
        }
    }
    CHECK(kCopiaEm + kPegaACopia < kColadas.front().quando);
    CHECK(kApagaAsCopias < kMontaAFila);
    // A fila entra a tempo de ser vista antes de o ato poder acabar.
    CHECK(kMontaAFila + 5.0f < MotorDoJogo::kDuracaoDoAto * MotorDoJogo::kMinimoDoAto);
    // Quem a apaga depressa ve outra; perto do fim, nao mais.
    CHECK(CabeOutraFila(kMontaAFila + 6.0f + kOutraFilaEm, MotorDoJogo::kDuracaoDoAto));
    CHECK_FALSE(CabeOutraFila(MotorDoJogo::kDuracaoDoAto - kFilaCabe + 0.1f, MotorDoJogo::kDuracaoDoAto));
}

TEST_CASE("Truques do motor: a fila anda de lado, desce na borda, vira, e nunca sai do campo nem passa do piso") {
    using namespace TruquesDoMotor;
    for (const float sentido : {1.0f, -1.0f}) {
        Fila f = FilaNova(kCampo, sentido);
        CHECK(Restam(f) == kNaFila);
        const float alto = f.canto.y;
        int viradas = 0;
        for (int passo = 0; passo < 200; ++passo) {
            const Vector2 antes = f.canto;
            const float ia = f.sentido;
            Marchar(f, kCampo);
            if (f.sentido != ia) {
                ++viradas;
                CHECK(f.canto.x == doctest::Approx(antes.x));
                CHECK(f.canto.y >= antes.y);
            } else {
                CHECK(std::fabs(f.canto.x - antes.x) == doctest::Approx(kPassoDaFila));
                CHECK(f.canto.y == doctest::Approx(antes.y));
            }
            for (int k = 0; k < kNaFila; ++k) {
                const Vector2 p = OndeNaFila(f, k);
                CHECK(p.x > kCampo.x + 30.0f);
                CHECK(p.x < kCampo.x + kCampo.w - 30.0f);
                CHECK(p.y <= PisoDaFila(kCampo) + 0.01f);
            }
        }
        CHECK(viradas > 5);
        CHECK(f.canto.y > alto);
    }
}

TEST_CASE("Truques do motor: a linha de baixo da fila e o espelho da de cima, e vai para o outro lado") {
    using namespace TruquesDoMotor;
    Fila f = FilaNova(kCampo, 1.0f);
    const float meio = kCampo.x + kCampo.w / 2.0f;
    for (int passo = 0; passo < 60; ++passo) {
        const float cima = OndeNaFila(f, 0).x, baixo = OndeNaFila(f, kColunasDaFila).x;
        const float sentido = f.sentido;
        for (int c = 0; c < kColunasDaFila; ++c) {
            const Vector2 a = OndeNaFila(f, c), b = OndeNaFila(f, kColunasDaFila + c);
            CHECK(a.x + b.x == doctest::Approx(2.0f * meio));
            CHECK(b.y - a.y == doctest::Approx(kEntreLinhas));
        }
        Marchar(f, kCampo);
        if (f.sentido == sentido) CHECK((OndeNaFila(f, 0).x - cima) * (OndeNaFila(f, kColunasDaFila).x - baixo) < 0.0f);
    }
}

TEST_CASE("Truques do motor: a fila corre quando restam poucas, e so atira quem nao tem ninguem embaixo") {
    using namespace TruquesDoMotor;
    // Na dupla cada uma aguenta mais.
    CHECK(FilaNova(kCampo, 1.0f, 10).vidas.front() == 10);
    Fila f = FilaNova(kCampo, 1.0f);
    const float cheia = EntrePassosDaFila(f);
    // Ao nascer as duas linhas estao alinhadas, com a de baixo ao contrario: embaixo da coluna c, a ultima menos c.
    const auto embaixoDa = [](const int c) { return kColunasDaFila + kColunasDaFila - 1 - c; };
    CHECK(OndeNaFila(f, 1).x == doctest::Approx(OndeNaFila(f, embaixoDa(1)).x));
    // Apagada a coluna 0 inteira, e a de baixo da coluna 1.
    f.vidas[0] = 0;
    f.vidas[static_cast<std::size_t>(embaixoDa(0))] = 0;
    f.vidas[static_cast<std::size_t>(embaixoDa(1))] = 0;
    CHECK(EntrePassosDaFila(f) < cheia);
    Variacao::Sorteio s(7);
    const auto quemAtira = [&s](const Fila& fila) {
        std::set<int> quem;
        for (int k = 0; k < 400; ++k) quem.insert(QuemAtiraNaFila(fila, s));
        return quem;
    };
    CHECK(quemAtira(f) == std::set<int>{1, embaixoDa(2), embaixoDa(3), embaixoDa(4), embaixoDa(5)});
    // Meia coluna adiante, uma nao tapa mais a outra: atiram todas as que sobraram.
    f.canto.x += kEntreColunas / 4.0f;
    CHECK(quemAtira(f).size() == static_cast<std::size_t>(Restam(f)));
    f.vidas.fill(0);
    CHECK(QuemAtiraNaFila(f, s) == -1);
}

// ---- Os professores ----

TEST_CASE("Truques do motor: voltam os professores das menores notas, o mais dificil por ultimo") {
    using namespace TruquesDoMotor;
    CHECK(QuemVolta({90.0f, 62.0f, 75.0f, 100.0f, 61.0f}, 3) == std::vector<int>{2, 1, 4});
    // No empate, a prova que veio depois conta como a mais dificil.
    CHECK(QuemVolta({80.0f, 80.0f, 80.0f}, 2) == std::vector<int>{1, 2});
    CHECK(QuemVolta({70.0f}, 3) == std::vector<int>{0});
    CHECK(QuemVolta({}, 3).empty());
}

TEST_CASE("Truques do motor: no pico do meio o dt e negativo, e tudo volta") {
    using namespace TruquesDoMotor;
    CHECK(CasasNoPico(0) == MotorDoJogo::kCasasNoPico);
    CHECK(CasasNoPico(1) == -MotorDoJogo::kCasasNoPico);
    CHECK(CasasNoPico(2) == MotorDoJogo::kCasasNoPico);
}

// ---- A tela inclinada ----

TEST_CASE("Tela inclinada: sem pose nada sai do lugar, e o pivo nunca sai") {
    TelaInclinada::Pose reta;
    reta.pivo = Vector2(600.0f, 400.0f);
    for (const Vector2 p : {Vector2(0.0f, 0.0f), Vector2(1200.0f, 800.0f), Vector2(333.0f, 700.0f)}) {
        CHECK(Longe(TelaInclinada::NaTela(p, reta).onde, p) < 0.01f);
    }
    TelaInclinada::Pose torta = reta;
    torta.tomba = 50.0f;
    torta.gira = 33.0f;
    torta.escala = 0.6f;
    CHECK(Longe(TelaInclinada::NaTela(reta.pivo, torta).onde, reta.pivo) < 0.01f);
}

TEST_CASE("Tela inclinada: tombada, o fundo fica longe e menor, a frente no lugar, e nada troca de ordem") {
    using namespace TruquesDoMotor;
    const TelaInclinada::Pose p = PoseTombada(1.0f, kCampo);
    const float chao = kCampo.y + kCampo.h;
    // O rodape inteiro continua onde estava.
    for (const float x : {0.0f, 400.0f, 1200.0f}) CHECK(Longe(TelaInclinada::NaTela(Vector2(x, chao), p).onde, Vector2(x, chao)) < 0.01f);
    float antes = -1e9f, perto = 0.0f;
    for (float y = 0.0f; y <= chao; y += 20.0f) {
        const TelaInclinada::Ponto k = TelaInclinada::NaTela(Vector2(200.0f, y), p);
        CHECK(k.onde.y > antes);
        CHECK(k.perto > perto);
        antes = k.onde.y;
        perto = k.perto;
    }
    // O horizonte deixa ceu para o motor, e onde se joga (o terco de baixo) ainda se ve quase do tamanho de sempre.
    const float horizonte = TelaInclinada::NaTela(Vector2(600.0f, 0.0f), p).onde.y;
    CHECK(horizonte > kCampo.h * 0.35f);
    CHECK(horizonte < kCampo.h * 0.62f);
    CHECK(TelaInclinada::NaTela(Vector2(600.0f, kCampo.h * 0.75f), p).perto > 0.85f);
    // Um cubo sobe para o alto da tela.
    CHECK(TelaInclinada::NaTela(Vector2(600.0f, 500.0f), p, kAlturaDoCubo).onde.y < TelaInclinada::NaTela(Vector2(600.0f, 500.0f), p).onde.y);
}

TEST_CASE("Tela inclinada: a gravidade de quem a segura aponta para o chao dele, com a tela virada para qualquer lado") {
    for (const float gira : {0.0f, -20.0f, 24.0f, 90.0f, 180.0f, 270.0f}) {
        CAPTURE(gira);
        TelaInclinada::Pose p;
        p.pivo = Vector2(600.0f, 400.0f);
        p.gira = gira;
        const Vector2 de = TelaInclinada::NaTela(p.pivo, p).onde;
        const Vector2 ate = TelaInclinada::NaTela(p.pivo + TelaInclinada::ParaBaixo(gira) * 100.0f, p).onde;
        CHECK(std::fabs(ate.x - de.x) < 0.1f);
        CHECK(ate.y - de.y == doctest::Approx(100.0f));
    }
}

TEST_CASE("Tela inclinada: nas maos dele ela cabe inteira na tela") {
    using namespace TruquesDoMotor;
    for (float gira = -30.0f; gira <= 360.0f; gira += 5.0f) {
        CAPTURE(gira);
        const TelaInclinada::Pose p = PoseNasMaos(1.0f, gira, 1200.0f, 800.0f);
        for (const Vector2 canto : {Vector2(0.0f, 0.0f), Vector2(1200.0f, 0.0f), Vector2(1200.0f, 800.0f), Vector2(0.0f, 800.0f)}) {
            const Vector2 k = TelaInclinada::NaTela(canto, p).onde;
            CHECK(k.x > 100.0f);
            CHECK(k.x < 1100.0f);
            // De pe ela passa um pouco das bordas; so de passagem.
            CHECK(k.y > -60.0f);
            CHECK(k.y < 960.0f);
        }
    }
    // Ela sai do lugar de sempre, e volta para ele.
    CHECK(Longe(TelaInclinada::NaTela(Vector2(0.0f, 0.0f), PoseNasMaos(0.0f, 0.0f, 1200.0f, 800.0f)).onde, Vector2(0.0f, 0.0f)) < 0.01f);
    CHECK(GiroEm(kPegaEm) == doctest::Approx(0.0f));
    CHECK(std::fmod(GiroEm(kDevolveEm), 360.0f) == doctest::Approx(0.0f));
}

// ---- Os cubos e o que cai ----

TEST_CASE("Truques do motor: a parede de cubos so tem o vao, e de um vao se chega ao seguinte") {
    using namespace TruquesDoMotor;
    Variacao::Sorteio s(3);
    float vao = 600.0f;
    for (int k = 0; k < 300; ++k) {
        const float antes = vao;
        vao = ProximoVao(s, vao, kCampo);
        CHECK(std::fabs(vao - antes) <= kDesvioDoVao + 0.01f);
        CHECK(vao - kVaoDosCubos / 2.0f >= kCampo.x);
        CHECK(vao + kVaoDosCubos / 2.0f <= kCampo.x + kCampo.w);
        std::vector<float> xs;
        for (const Vector2& c : FileiraDeCubos(vao, kCampo)) xs.push_back(c.x);
        std::sort(xs.begin(), xs.end());
        int vaos = 0;
        for (std::size_t i = 1; i < xs.size(); ++i) {
            if (xs[i] - xs[i - 1] < kCubo + 0.1f) continue;
            ++vaos;
            CHECK((xs[i] + xs[i - 1]) / 2.0f == doctest::Approx(vao));
            CHECK(xs[i] - xs[i - 1] - kCubo == doctest::Approx(kVaoDosCubos));
        }
        // Encostado na parede ele pode ser a propria beirada.
        CHECK(vaos <= 1);
        CHECK(xs.front() - kCubo / 2.0f <= std::max(kCampo.x + 1.0f, vaos == 0 ? vao + kVaoDosCubos / 2.0f + 1.0f : 0.0f));
    }
    // Entre uma parede e a outra (PalcoEm3D::kNoAto) da para reagir e andar de um vao ao outro.
    const float precisa = kReacao + (kDesvioDoVao - (kVaoDosCubos / 2.0f - kCorpo) * 0.5f) / kAluno;
    float antes = -10.0f;
    for (const PalcoEm3D::Chamada& c : PalcoEm3D::kNoAto) {
        if (c.coisa != PalcoEm3D::Coisa::Parede) continue;
        CHECK(precisa < c.quando - antes);
        antes = c.quando;
    }
}

TEST_CASE("Truques do motor: a gota nasce na beirada de cima de quem segura, e cai para dentro") {
    using namespace TruquesDoMotor;
    Variacao::Sorteio s(5);
    for (const float gira : {0.0f, -20.0f, 24.0f, 90.0f, 180.0f, 300.0f}) {
        CAPTURE(gira);
        for (int k = 0; k < 50; ++k) {
            const Vector2 p = NasceAGota(s, gira, kCampo);
            CHECK(p.x >= kCampo.x);
            CHECK(p.x <= kCampo.x + kCampo.w);
            CHECK(p.y >= kCampo.y);
            CHECK(p.y <= kCampo.y + kCampo.h);
            const bool naBeirada = p.x < 0.5f || p.y < 0.5f || p.x > kCampo.w - 0.5f || p.y > kCampo.h - 0.5f;
            CHECK(naBeirada);
            // Contra a gravidade nao ha mais campo.
            const Vector2 acima = p - TelaInclinada::ParaBaixo(gira) * 4.0f;
            const bool fora = acima.x < 0.0f || acima.y < 0.0f || acima.x > kCampo.w || acima.y > kCampo.h;
            CHECK(fora);
        }
        Vector2 v = Vector2::Zero;
        for (int k = 0; k < 120; ++k) v = CaindoPor(v, gira, 1.0f / 60.0f);
        CHECK(v.Length() == doctest::Approx(kMaximaDaGota));
        CHECK(Longe(v * (1.0f / kMaximaDaGota), TelaInclinada::ParaBaixo(gira)) < 0.01f);
        CHECK(Escorregao(gira).Length() <= kEscorrega + 0.01f);
    }
    // Com a tela direita ninguem escorrega; e quem escorrega ainda anda contra.
    CHECK(Escorregao(0.0f).Length() < 0.01f);
    CHECK(Escorregao(24.0f).Length() > 40.0f);
    CHECK(kEscorrega < kAluno * 0.5f);
}

TEST_CASE("Truques do motor: as caixas soltas caem mais devagar que as gotas, e de tudo se foge andando") {
    using namespace TruquesDoMotor;
    for (const float gira : {-22.0f, 26.0f, 90.0f, 180.0f}) {
        CAPTURE(gira);
        Vector2 v = Vector2::Zero;
        for (int k = 0; k < 120; ++k) v = CaindoPor(v, gira, 1.0f / 60.0f, kMaximaDaCaixa);
        CHECK(v.Length() == doctest::Approx(kMaximaDaCaixa));
    }
    CHECK(kMaximaDaCaixa < kMaximaDaGota);
    CHECK(kMaximaDaGota < kAluno);
}

TEST_CASE("Truques do motor: o mouse clica dentro do campo e longe de quem joga, e so mira o clique que vai sair") {
    using namespace TruquesDoMotor;
    Variacao::Sorteio s(13);
    const auto noCampo = [](const Vector2 p) { return p.x > 40.0f && p.x < kCampo.w - 40.0f && p.y > 40.0f && p.y < kCampo.h - 40.0f; };
    for (int vez = 0; vez < 400; ++vez) {
        const Vector2 a(s.Real(5.0f, 1195.0f), s.Real(5.0f, 740.0f)), b(s.Real(5.0f, 1195.0f), s.Real(5.0f, 740.0f));
        const Vector2 so = OndeClica(s, {a}, kCampo), dupla = OndeClica(s, {a, b}, kCampo);
        CHECK(noCampo(so));
        CHECK(noCampo(dupla));
        CHECK(Longe(so, a) >= kLongeDoClique);
        CHECK(std::min(Longe(dupla, a), Longe(dupla, b)) >= kLongeDoClique);
    }
    // O anel que sai do clique se ve chegar, e ele mira de novo so depois de clicar.
    CHECK(kLongeDoClique / kVelocidadeDoClique > kReacao + 1.0f);
    CHECK(kMiraOClique < kEntreCliques);
    CHECK(kPrimeiroClique - kMiraOClique > kLevaParaPegar);
    // Os que a musica marca: cinco no ato 3 e dois no laco, todos com a tela ainda nas maos dele.
    const auto cliques = [](const float pega, const float acaba) {
        std::vector<float> em;
        for (float q = pega + kPrimeiroClique; CabeOClique(q, acaba); q += kEntreCliques) em.push_back(q);
        return em;
    };
    CHECK(cliques(kPegaEm, kAcabaDeCair) == std::vector<float>{47.5f, 50.0f, 52.5f, 55.0f, 57.5f});
    CHECK(cliques(0.0f, kParaDeGirar) == std::vector<float>{2.5f, 5.0f});
    CHECK(kAcabaDeCair < kDevolveEm);
}

// ---- O laco ----

TEST_CASE("Truques do motor: no laco, cada selecao solta na grade da musica, dentro do trecho dela") {
    using namespace TruquesDoMotor;
    const auto confere = [](const float* de, const float* ate, const float trecho) {
        float antes = -1.0f;
        for (; de != ate; ++de) {
            CAPTURE(*de);
            CHECK(*de - antes >= kPassoNoLaco * 1.99f);
            CHECK(std::fabs(std::remainder(*de + MotorDoJogo::kArrasta, kPassoNoLaco)) < 0.01f);
            CHECK(*de + MotorDoJogo::kArrasta + MotorDoJogo::kSolta <= trecho);
            antes = *de;
        }
    };
    const float primeira = MotorDoJogo::kVoltas[0] / 3.0f, segunda = MotorDoJogo::kVoltas[1] / 3.0f;
    confere(kSelecoesComAFila.data(), kSelecoesComAFila.data() + kSelecoesComAFila.size(), primeira);
    confere(kSelecoesComAsCopias.data(), kSelecoesComAsCopias.data() + kSelecoesComAsCopias.size(), segunda);
    // As copias ja machucam antes de a segunda selecao comecar.
    CHECK(kEntreCopiasNoLaco * static_cast<float>(kCopiasNoLaco) + kMaterializa < kSelecoesComAsCopias[1]);
    // O pico trava e solta com tempo de se ver o que ele fez.
    CHECK(kPicoNoLaco + kTravaNoLaco + 2.0f < segunda);
}

TEST_CASE("Truques do motor: no laco a tela da a volta inteira, sem pressa, e volta direita para o lugar") {
    using namespace TruquesDoMotor;
    const float trecho = MotorDoJogo::kVoltas.back() / 3.0f;
    float antes = 0.0f;
    for (float ha = 0.0f; ha <= trecho; ha += 0.02f) {
        const float g = GiroNoLaco(ha);
        if (ha < kComecaAGirar) CHECK(g == doctest::Approx(0.0f));
        CHECK(g >= antes);
        // Devagar o bastante para se acompanhar.
        CHECK(g - antes < 110.0f * 0.02f);
        antes = g;
    }
    CHECK(GiroNoLaco(kParaDeGirar) == doctest::Approx(360.0f));
    CHECK(antes == doctest::Approx(360.0f));
    CHECK(kParaDeGirar + kLevaParaDevolver <= trecho);
}

// ---- bool jogando ----

TEST_CASE("Truques do motor: a variavel vira false letra a letra, e so no fim") {
    using namespace TruquesDoMotor;
    CHECK(ValorDoJogando(0.0f) == "true");
    CHECK(ValorDoJogando(0.99f) != "false");
    CHECK(ValorDoJogando(1.0f) == "false");
    CHECK(ValorDoJogando(3.0f) == "false");
    std::vector<std::string> vistos;
    for (int k = 0; k <= static_cast<int>(kVidaDoJogando); ++k) {
        const std::string v = ValorDoJogando(static_cast<float>(k) / kVidaDoJogando);
        if (vistos.empty() || vistos.back() != v) vistos.push_back(v);
    }
    CHECK(vistos.size() == 6);
    // O break ainda cabe no tempo do laco (a condicao dele em FerreiraMotor.cpp).
    CHECK(kMaisTardar < MotorDoJogo::kDuracaoDoLaco - MotorDoJogo::kRacha - 0.6f);
    CHECK(kMaisTardar > MotorDoJogo::kFimDoLaco + 2.5f);
}

// ---- A prova da cobra ----

TEST_CASE("Cobras da final: a que bate a cabeca noutra explode, e a outra segue") {
    using namespace CobrasDaFinal;
    Cobra a, b, c;
    a.corpo = {{5, 5}, {4, 5}, {3, 5}};
    b.corpo = {{5, 3}, {5, 4}, {5, 5}, {5, 6}};
    c.corpo = {{9, 9}, {8, 9}};
    CHECK(QuemBateu({&a, &b, &c}) == std::vector<std::size_t>{0});
    // Cabeca com cabeca, as duas; a que nao esta em campo nao conta.
    b.corpo.front() = {9, 9};
    CHECK(QuemBateu({nullptr, &b, &c}) == std::vector<std::size_t>{1, 2});
    CHECK(QuemBateu({&a, nullptr, &c}).empty());
}

TEST_CASE("Cobras da final: a cabeca bate no rabo de quem joga, menos nos dois pedacos colados nele") {
    using namespace CobrasDaFinal;
    std::vector<Vector2> rabo;
    for (int k = 1; k <= 6; ++k) rabo.emplace_back(600.0f - kEntrePedacos * static_cast<float>(k), 500.0f);
    CHECK(OndeBateNoRabo(rabo[4], rabo) >= 3);
    CHECK(OndeBateNoRabo(rabo[4], rabo) <= 4);
    CHECK(OndeBateNoRabo(Vector2(600.0f, 500.0f), rabo) == -1);
    CHECK(OndeBateNoRabo(rabo[0], {rabo[0], rabo[1]}) == -1);
    CHECK(OndeBateNoRabo(Vector2(500.0f, 300.0f), rabo) == -1);
}

TEST_CASE("Cobras da final: ela larga quem joga pela maca que esta bem mais perto") {
    using namespace CobrasDaFinal;
    const Grade g{37, 23};
    Cobra c;
    c.corpo = {{10, 10}};
    CHECK(AlvoDa(c, Celula{20, 10}, {Celula{13, 10}}, g) == Celula{13, 10});
    CHECK(AlvoDa(c, Celula{20, 10}, {Celula{16, 10}}, g) == Celula{20, 10});
    CHECK(AlvoDa(c, Celula{20, 10}, {}, g) == Celula{20, 10});
}

TEST_CASE("Cobras da final: ela come a maca em que encosta, e nao fica rodando em volta") {
    using namespace CobrasDaFinal;
    const Grade g = RegrasTrocadas::GradeDo(kCampo);
    Variacao::Sorteio s(4);
    for (int vez = 0; vez < 200; ++vez) {
        Cobra c = RegrasTrocadas::CobraNova(vez, s.Inteiro(4, 14), 14, g);
        const Celula maca{s.Inteiro(3, g.colunas - 4), s.Inteiro(7, g.linhas - 3)};
        int passos = 0;
        while (!Come(c, maca) && passos < 200) {
            Andar(c, maca, {}, g, s);
            ++passos;
        }
        CHECK(passos < 90);
    }
    Cobra c;
    c.corpo = {{10, 10}, {9, 10}};
    CHECK(Come(c, Celula{10, 10}));
    CHECK(Come(c, Celula{11, 11}));
    CHECK_FALSE(Come(c, Celula{12, 10}));
    CHECK_FALSE(Come(c, Celula{8, 10}));
}

TEST_CASE("Cobras da final: ela desvia do que ve na hora de virar, e bate no que lhe fecha a frente na reta") {
    using namespace CobrasDaFinal;
    const Grade g{37, 23};
    Variacao::Sorteio s(1);
    Cobra c;
    c.corpo = {{10, 10}, {9, 10}, {8, 10}};
    c.comprimento = 3;
    c.rumo = 0;
    const std::vector<Celula> parede = {{11, 9}, {11, 10}, {11, 11}};
    // Livre para virar: ela vira.
    c.reta = RegrasTrocadas::kReta;
    Cobra vira = c;
    Andar(vira, Celula{20, 10}, parede, g, s);
    CHECK_FALSE(vira.corpo.front() == Celula{11, 10});
    CHECK(vira.corpo.size() == 3);
    // Acabou de virar: a reta e obrigatoria, e ela bate.
    c.reta = 1;
    Cobra bate = c;
    Andar(bate, Celula{20, 10}, parede, g, s);
    CHECK(bate.corpo.front() == Celula{11, 10});
    // Sem nada na frente ela anda como a de sempre.
    Cobra livre = c, sempre = c;
    Variacao::Sorteio s1(9), s2(9);
    for (int k = 0; k < 80; ++k) {
        Andar(livre, Celula{20, 15}, {}, g, s1);
        RegrasTrocadas::Andar(sempre, Celula{20, 15}, g, s2);
        CHECK(livre.corpo == sempre.corpo);
    }
}

TEST_CASE("Cobras da final: a maca nasce ao alcance de quem joga, fora das cobras e das bordas") {
    using namespace CobrasDaFinal;
    const Grade g = RegrasTrocadas::GradeDo(kCampo);
    Variacao::Sorteio s(21);
    Cobra c;
    for (int k = 0; k < 15; ++k) c.corpo.push_back({12 + k, 14});
    for (int vez = 0; vez < 300; ++vez) {
        const Celula aluno{s.Inteiro(0, g.colunas - 1), s.Inteiro(g.linhas / 2, g.linhas - 1)};
        const Celula m = NasceAMaca(s, aluno, {&c, nullptr}, g);
        CHECK(std::find(c.corpo.begin(), c.corpo.end(), m) == c.corpo.end());
        CHECK(std::abs(m.coluna - aluno.coluna) <= kAlcanceDaMaca);
        CHECK(m.coluna >= 3);
        CHECK(m.coluna <= g.colunas - 4);
        CHECK(m.linha >= g.linhas / 3);
        CHECK(m.linha <= g.linhas - 3);
    }
    // A cobra que explode deixa macas ao longo do corpo dela, menos do que quantas celulas tinha.
    const auto macas = EmMacas(c);
    CHECK(macas.size() >= 3);
    CHECK(macas.size() < c.corpo.size() / 2);
    for (const Celula& m : macas) CHECK(std::find(c.corpo.begin(), c.corpo.end(), m) != c.corpo.end());
}

TEST_CASE("Cobras da final: com duas ou tres macas o rabo ja fecha a frente de uma cobra") {
    using namespace CobrasDaFinal;
    // Dois pedacos colados nao contam; os outros cobrem mais que o corpo da cabeca que vem.
    CHECK(static_cast<float>(2 * kPedacosPorMaca - 2) * kEntrePedacos > 2.0f * RegrasTrocadas::kCelula);
    CHECK(kMaximoDoRabo >= 4 * kPedacosPorMaca);
}

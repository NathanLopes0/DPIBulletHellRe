//
// O que acontece na tela em perspectiva da Fase Final (PalcoEm3D.h), e os solidos que ficam em pe sobre ela (Malhas.h).
//

#include "doctest.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "../Source/Attacks/PalcoEm3D.h"
#include "../Source/Attacks/TruquesDoMotor.h"
#include "../Source/Interface/Malhas.h"
#include "../Source/Interface/TelaInclinada.h"

namespace {
    /// O campo da luta, em 1200 x 800.
    constexpr JogosDigitais::Campo kCampo{0.0f, 0.0f, 1200.0f, 746.0f};
    constexpr float kAluno = 300.0f;    // Player::kVelocidade
    constexpr float kReacao = 0.3f;
    constexpr float kCorpo = 8.0f;

    using MotorDoJogo::Caixa;
    using PalcoEm3D::Coisa;

    float Longe(const Vector2 a, const Vector2 b) { return (a - b).Length(); }
    bool NoCampo(const Vector2 p, const float folga = 0.0f) { return MotorDoJogo::Dentro(Caixa{Vector2(0.0f, 0.0f), Vector2(kCampo.w, kCampo.h)}, p, folga); }
    /// A camera do ato, do chao para o alto: a das paredes e a das naves.
    TelaInclinada::Pose Camera(const float graus = TruquesDoMotor::kGrausDoTombo) { return TruquesDoMotor::PoseTombada(1.0f, kCampo, graus); }
}

// ---- Os solidos ----

TEST_CASE("Malhas: de uma caixa em pe se veem o alto, a frente e o lado de dentro, e nunca a base") {
    for (const float graus : {TruquesDoMotor::kGrausDoTombo, TruquesDoMotor::kGrausNoChao}) {
        for (const float x : {600.0f, 150.0f, 1050.0f}) {
            CAPTURE(graus);
            CAPTURE(x);
            std::vector<float> luz;
            for (const Malhas::Face& f : Malhas::Visiveis(Malhas::Caixa(Vector2(x, 400.0f), 24.0f, 48.0f), Camera(graus))) luz.push_back(f.luz);
            std::sort(luz.begin(), luz.end());
            // Da mais escura para a mais clara: o lado, a frente e o alto. A base, com 0,25, nao esta entre elas.
            REQUIRE(luz.size() == (x == 600.0f ? 2 : 3));
            CHECK(luz.back() == doctest::Approx(1.0f));
            CHECK(luz[luz.size() - 2] == doctest::Approx(0.62f));
            CHECK(luz.front() >= doctest::Approx(0.38f));
        }
    }
}

TEST_CASE("Malhas: a caixa pousa onde esta, e sobe na tela com a altura") {
    const Malhas::Malha m = Malhas::Caixa(Vector2(300.0f, 500.0f), 20.0f, 60.0f, 100.0f, 30.0f);
    CHECK(Longe(m.Centro().p, Vector2(300.0f, 500.0f)) < 0.01f);
    CHECK(m.Centro().h == doctest::Approx(130.0f));
    // Girada, ela continua do mesmo tamanho.
    for (int k = 0; k < m.quantos; ++k) CHECK(Longe(m.cantos[static_cast<std::size_t>(k)].p, Vector2(300.0f, 500.0f)) == doctest::Approx(20.0f * std::sqrt(2.0f)));
}

TEST_CASE("Malhas: o que tomba gira em volta da aresta, nunca entra no chao, e deitado o que era altura vira chao") {
    for (const Vector2 rumo : {Vector2(1.0f, 0.0f), Vector2(-1.0f, 0.0f), Vector2(0.0f, 1.0f)}) {
        for (float graus = 0.0f; graus <= 90.0f; graus += 7.5f) {
            CAPTURE(graus);
            const Malhas::Malha m = Malhas::Tombando(Vector2(500.0f, 300.0f), 30.0f, 0.0f, 400.0f, rumo, graus);
            float alto = 0.0f;
            for (int k = 0; k < m.quantos; ++k) {
                CHECK(m.cantos[static_cast<std::size_t>(k)].h > -0.01f);
                alto = std::max(alto, m.cantos[static_cast<std::size_t>(k)].h);
            }
            if (graus == 0.0f) CHECK(alto == doctest::Approx(400.0f));
            if (graus == 90.0f) CHECK(alto == doctest::Approx(60.0f));
        }
        // Um cubo que tomba uma face inteira esta na casa do lado.
        const Malhas::Ponto3 c = Malhas::Tombando(Vector2(500.0f, 300.0f), 30.0f, 0.0f, 60.0f, rumo, 90.0f).Centro();
        CHECK(Longe(c.p, Vector2(500.0f, 300.0f) + rumo * 60.0f) < 0.01f);
        CHECK(c.h == doctest::Approx(30.0f));
    }
}

TEST_CASE("Malhas: a nave aponta para quem joga, e se ve de qualquer jeito que se incline") {
    for (float inclina = -42.0f; inclina <= 42.0f; inclina += 14.0f) {
        CAPTURE(inclina);
        const Malhas::Malha m = Malhas::Nave(Vector2(600.0f, 300.0f), 26.0f, 36.0f, inclina);
        CHECK(Malhas::Visiveis(m, Camera()).size() >= 2);
        for (int k = 1; k < m.quantos; ++k) CHECK(m.cantos[0].p.y > m.cantos[static_cast<std::size_t>(k)].p.y);
    }
}

TEST_CASE("Malhas: um solido so tapa quem esta atras dele") {
    const TelaInclinada::Pose pose = Camera();
    const Malhas::Malha m = Malhas::Caixa(Vector2(600.0f, 500.0f), 40.0f, 120.0f);
    const std::vector<Malhas::Face> faces = Malhas::Visiveis(m, pose);
    const auto tapa = [&](const Vector2 p) { return Malhas::Cobre(faces, TelaInclinada::NaTela(p, pose).onde); };
    CHECK(tapa(Vector2(600.0f, 440.0f)));
    CHECK(tapa(Vector2(600.0f, 400.0f)));
    CHECK_FALSE(tapa(Vector2(600.0f, 560.0f)));
    CHECK_FALSE(tapa(Vector2(760.0f, 440.0f)));
    CHECK_FALSE(tapa(Vector2(600.0f, 100.0f)));
    // E quem esta na frente dele se pinta depois.
    CHECK(Malhas::Longe(Malhas::Ponto3{Vector2(600.0f, 420.0f), 0.0f}, pose) > Malhas::Longe(m, pose));
    CHECK(Malhas::Longe(Malhas::Ponto3{Vector2(600.0f, 580.0f), 0.0f}, pose) < Malhas::Longe(m, pose));
}

// ---- O roteiro ----

TEST_CASE("Palco em 3D: os roteiros andam na grade da musica, e o que eles chamam cabe antes de a tela se levantar") {
    using namespace PalcoEm3D;
    // Quanto tempo depois da chamada a coisa ja fez o que veio fazer. O cubo que caiu se desfaz com a tela: basta que caia
    // antes.
    const auto leva = [](const Chamada& c) {
        switch (c.coisa) {
            case Coisa::Parede: return kCampo.h / TruquesDoMotor::kVelocidadeDosCubos;
            case Coisa::Torres: return kAvisaATorre + kTombaATorre + kFicaDeitada + (c.qual == 4 ? 4.0f * kEntreDominos : 0.0f);
            case Coisa::Queda: return kCaiEm;
            case Coisa::Rolo: return kRoloCabe;
            default: return DuracaoDas(c.coisa);
        }
    };
    const auto confere = [&](const Chamada* de, const Chamada* ate, const float comeca, const float acaba, const float grade) {
        float antes = 0.0f;
        for (const Chamada* c = de; c != ate; ++c) {
            CAPTURE(c->quando);
            CHECK(c->quando >= comeca);
            CHECK(c->quando > antes);
            CHECK(c->quando + leva(*c) <= acaba);
            CHECK(std::fabs(std::remainder(c->quando - comeca, grade)) <= 0.03f);
            antes = c->quando;
        }
    };
    // No ato, de a tela acabar de tombar ate ela se levantar.
    confere(kNoAto.data(), kNoAto.data() + kNoAto.size(), TruquesDoMotor::kLevaParaTombar, TruquesDoMotor::kDestombaEm - TruquesDoMotor::kTombaEm,
            kMeioCompasso / 2.0f);
    // As paredes ainda com a camera no alto; as naves, com ela descendo.
    for (const Chamada& c : kNoAto) {
        if (c.coisa == Coisa::Parede) CHECK(TruquesDoMotor::kTombaEm + c.quando < TruquesDoMotor::kCameraDesce);
        if (c.coisa == Coisa::Cunha) CHECK(TruquesDoMotor::kTombaEm + c.quando == doctest::Approx(TruquesDoMotor::kCameraDesce));
    }
    // No laco, um terco da volta que tem a perspectiva: a primeira.
    confere(kNoLaco.data(), kNoLaco.data() + kNoLaco.size(), kMeioCompasso, MotorDoJogo::kVoltas[0] / 3.0f - TruquesDoMotor::kVoltaATela,
            TruquesDoMotor::kPassoNoLaco);
}

TEST_CASE("Palco em 3D: a perspectiva tem de tudo, e nunca fica vazia") {
    using namespace PalcoEm3D;
    for (const Coisa c : {Coisa::Parede, Coisa::Cunha, Coisa::Helice, Coisa::Roda, Coisa::Torres, Coisa::Queda, Coisa::Rolo}) {
        CHECK(std::any_of(kNoAto.begin(), kNoAto.end(), [c](const Chamada& k) { return k.coisa == c; }));
    }
    // De uma chamada a outra, no maximo o tempo da mais longa das formacoes.
    for (std::size_t k = 1; k < kNoAto.size(); ++k) CHECK(kNoAto[k].quando - kNoAto[k - 1].quando <= 5.01f);
    for (std::size_t k = 1; k < kNoLaco.size(); ++k) CHECK(kNoLaco[k].quando - kNoLaco[k - 1].quando <= kMeioCompasso + 0.01f);
}

TEST_CASE("Palco em 3D: o chao corre com as paredes, voa com as naves e para com o que cai nele") {
    using namespace PalcoEm3D;
    CHECK(VelocidadeDoChao(Coisa::Parede) == TruquesDoMotor::kVelocidadeDosCubos);
    for (const Coisa c : {Coisa::Cunha, Coisa::Helice, Coisa::Roda}) CHECK(VelocidadeDoChao(c) > TruquesDoMotor::kVelocidadeDosCubos);
    for (const Coisa c : {Coisa::Torres, Coisa::Queda, Coisa::Rolo}) CHECK(VelocidadeDoChao(c) == 0.0f);
}

// ---- As paredes ----

TEST_CASE("Palco em 3D: os cubos de ouro sao dois vizinhos, longe do vao, e abrem um caminho em que se cabe") {
    using namespace PalcoEm3D;
    Variacao::Sorteio s(3);
    float vao = 600.0f;
    for (int k = 0; k < 400; ++k) {
        vao = TruquesDoMotor::ProximoVao(s, vao, kCampo);
        CAPTURE(vao);
        const std::vector<Vector2> cubos = TruquesDoMotor::FileiraDeCubos(vao, kCampo);
        const std::vector<std::size_t> ouro = CubosDeOuro(s, cubos, vao);
        REQUIRE(ouro.size() == 2);
        const float a = cubos[ouro[0]].x, b = cubos[ouro[1]].x;
        CHECK(std::fabs(a - b) == doctest::Approx(TruquesDoMotor::kCubo));
        CHECK((a - vao) * (b - vao) > 0.0f);
        CHECK(std::min(std::fabs(a - vao), std::fabs(b - vao)) >= TruquesDoMotor::kVaoDosCubos / 2.0f + 2.0f * TruquesDoMotor::kCubo);
    }
    CHECK(2.0f * TruquesDoMotor::kCubo > 4.0f * kCorpo);
    CHECK(CubosDeOuro(s, {}, 600.0f).empty());
}

// ---- As naves ----

TEST_CASE("Palco em 3D: as naves entram pelo horizonte, cabem no campo, e vao embora antes de sumirem") {
    using namespace PalcoEm3D;
    for (const Coisa f : {Coisa::Cunha, Coisa::Helice, Coisa::Roda}) {
        for (const float aluno : {0.0f, 333.0f, 600.0f, 1200.0f}) {
            CAPTURE(static_cast<int>(f));
            CAPTURE(aluno);
            const float eixo = EixoDas(f, aluno, kCampo);
            for (int k = 0; k < QuantasNaves(f); ++k) {
                CAPTURE(k);
                CHECK(OndeANave(f, k, -1.0f, eixo, kCampo).y < 0.0f);
                CHECK(OndeANave(f, k, 0.0f, eixo, kCampo).y < 0.0f);
                CHECK_FALSE(NoCampo(OndeANave(f, k, DuracaoDas(f), eixo, kCampo), 10.0f));
                int noCampo = 0;
                for (float s = 0.0f; s < DuracaoDas(f); s += 0.05f) {
                    const Vector2 p = OndeANave(f, k, s, eixo, kCampo);
                    noCampo += NoCampo(p) ? 1 : 0;
                    // Antes de a roda se abrir, ninguem passa dos lados.
                    if (f != Coisa::Roda || s < 3.4f) {
                        CHECK(p.x > kTamanhoDaNave * 0.5f);
                        CHECK(p.x < kCampo.w - kTamanhoDaNave * 0.5f);
                    }
                }
                // Tempo de mirar nela.
                CHECK(noCampo * 0.05f > 2.0f);
            }
            // Fora da conta, nao ha nave.
            CHECK(OndeANave(f, QuantasNaves(f), 1.0f, eixo, kCampo).y < 0.0f);
        }
    }
    CHECK(QuantasNaves(Coisa::Torres) == 0);
}

TEST_CASE("Palco em 3D: a cunha e a helice atiram em quem joga, e a roda para fora; nenhuma antes de entrar") {
    using namespace PalcoEm3D;
    const Vector2 aluno(700.0f, 640.0f);
    for (const Coisa f : {Coisa::Cunha, Coisa::Helice, Coisa::Roda}) {
        CAPTURE(static_cast<int>(f));
        const float eixo = EixoDas(f, aluno.x, kCampo);
        const float s = kPrimeiroTiroDasNaves;
        const Vector2 meio = MeioDasNaves(f, s, eixo, kCampo);
        int prontas = 0;
        for (int k = 0; k < QuantasNaves(f); ++k) {
            const Vector2 onde = OndeANave(f, k, s, eixo, kCampo);
            if (!NoCampo(onde) || onde.y > kNaveAtiraAte * kCampo.h) continue;
            ++prontas;
            const Vector2 v = TiroDaNave(f, onde, meio, aluno), para = f == Coisa::Roda ? onde + (onde - meio) : aluno;
            CHECK(v.Length() == doctest::Approx(f == Coisa::Roda ? kTiroDaRoda : kTiroDaNave));
            CHECK(Longe(v * (1.0f / v.Length()), (para - onde) * (1.0f / Longe(para, onde))) < 0.01f);
        }
        CHECK(prontas >= 2);
        CHECK(EntreTirosDas(f) > 0.0f);
    }
    // De frente para ele a de baixo ainda deixa tempo de sair da frente do tiro.
    CHECK((0.8f - kNaveAtiraAte) * kCampo.h / kTiroDaNave > kReacao + kCorpo / kAluno);
}

// ---- As torres ----

TEST_CASE("Palco em 3D: em toda chamada uma torre cai em quem fica parado, onde quer que ele esteja") {
    using namespace PalcoEm3D;
    for (int qual = 0; qual <= 4; ++qual) {
        for (float x = 4.0f; x < kCampo.w; x += 44.0f) {
            for (float y = kCampo.h * 0.25f; y < kCampo.h; y += 42.0f) {
                CAPTURE(qual);
                CAPTURE(x);
                CAPTURE(y);
                const std::vector<Torre> t = Derrubar(qual, Vector2(x, y), kCampo);
                CHECK(t.size() >= 2);
                CHECK(std::any_of(t.begin(), t.end(), [&](const Torre& w) { return MotorDoJogo::Dentro(ChaoDa(w), Vector2(x, y)); }));
                // Todas saem de uma beirada, dentro do campo.
                for (const Torre& w : t) CHECK(NoCampo(w.pe, -kMeiaTorre + 0.5f));
            }
        }
    }
}

TEST_CASE("Palco em 3D: a torre avisa por meio compasso, so machuca deitada, e ocupa o chao que avisou") {
    using namespace PalcoEm3D;
    CHECK(kAvisaATorre + kTombaATorre == doctest::Approx(kMeioCompasso));
    CHECK(kSobeATorre < kAvisaATorre);
    CHECK(QuantoDaTorre(0.0f) == doctest::Approx(0.0f));
    CHECK(QuantoDaTorre(kSobeATorre) == doctest::Approx(1.0f));
    CHECK(GrausDaTorre(kAvisaATorre) == doctest::Approx(0.0f));
    float antes = 0.0f;
    for (float s = 0.0f; !TorreAcabou(s); s += 1.0f / 60.0f) {
        const float g = GrausDaTorre(s);
        CHECK(g >= antes);
        antes = g;
        if (TorreMachuca(s)) {
            CHECK(g == doctest::Approx(90.0f));
            CHECK(QuantoDaTorre(s) == doctest::Approx(1.0f));
        }
    }
    CHECK_FALSE(TorreMachuca(kMeioCompasso - 0.01f));
    CHECK(TorreMachuca(kMeioCompasso + 0.01f));
    CHECK_FALSE(TorreMachuca(kMeioCompasso + kFicaDeitada + 0.01f));
    for (int qual = 0; qual <= 4; ++qual) {
        for (const Torre& t : Derrubar(qual, Vector2(420.0f, 600.0f), kCampo)) {
            const Malhas::Malha m = Malhas::Tombando(PeDaTorre(t, 90.0f), kMeiaTorre, 0.0f, t.altura, t.rumo, 90.0f);
            Vector2 de(1e9f, 1e9f), ate(-1e9f, -1e9f);
            for (int k = 0; k < m.quantos; ++k) {
                const Vector2 p = m.cantos[static_cast<std::size_t>(k)].p;
                de = Vector2(std::min(de.x, p.x), std::min(de.y, p.y));
                ate = Vector2(std::max(ate.x, p.x), std::max(ate.y, p.y));
            }
            CHECK(Longe(de, ChaoDa(t).de) < 0.05f);
            CHECK(Longe(ate, ChaoDa(t).ate) < 0.05f);
        }
    }
}

namespace {
    /// Um pedaco de chao: quando se ve o aviso, e de quando a quando ele machuca.
    struct Perigo {
        Caixa chao;
        float avisa = 0.0f, de = 0.0f, ate = 0.0f;
    };

    /// Quem joga do jeito mais simples: kReacao depois de um aviso em cima dele, vai em linha reta ao lugar livre mais
    /// perto a que se chega sem passar por dentro do que machuca. Devolve em que segundo o pegaram, ou -1.
    float QuandoPegam(Vector2 onde, const std::vector<PalcoEm3D::Chamada>& chamadas) {
        using namespace PalcoEm3D;
        constexpr float kQuadro = 1.0f / 60.0f, kFolga = kCorpo + 4.0f;
        std::vector<Perigo> perigos;
        Vector2 alvo = onde;
        std::size_t proxima = 0;
        const auto livre = [&](const Vector2 p, const float t) {
            return std::none_of(perigos.begin(), perigos.end(), [&](const Perigo& k) {
                return t >= k.avisa + kReacao && t < k.ate && MotorDoJogo::Dentro(k.chao, p, kFolga);
            });
        };
        const auto daParaIr = [&](const Vector2 de, const Vector2 ate, const float t) {
            const float longe = Longe(de, ate);
            for (float d = 0.0f; d < longe; d += 8.0f) {
                const Vector2 p = de + (ate - de) * (d / longe);
                const float em = t + d / kAluno;
                for (const Perigo& k : perigos) {
                    if (em > k.de - 0.04f && em < k.ate + 0.04f && MotorDoJogo::Dentro(k.chao, p, kFolga)) return false;
                }
            }
            return true;
        };
        for (float t = chamadas.front().quando; t < chamadas.back().quando + 2.0f * kMeioCompasso + kFicaDeitada; t += kQuadro) {
            if (proxima < chamadas.size() && t >= chamadas[proxima].quando) {
                for (const Torre& w : Derrubar(chamadas[proxima].qual, onde, kCampo)) {
                    const float avisa = t + w.atraso;
                    perigos.push_back({ChaoDa(w), avisa, avisa + kMeioCompasso, avisa + kMeioCompasso + kFicaDeitada});
                }
                ++proxima;
            }
            if (!livre(alvo, t)) {
                float menor = 1e9f;
                for (float x = 16.0f; x < kCampo.w - 8.0f; x += 16.0f) {
                    for (float y = 16.0f; y < kCampo.h - 8.0f; y += 16.0f) {
                        const Vector2 p(x, y);
                        const float longe = Longe(p, onde);
                        if (longe >= menor || !livre(p, t) || !daParaIr(onde, p, t)) continue;
                        menor = longe;
                        alvo = p;
                    }
                }
            }
            const float falta = Longe(alvo, onde);
            onde = falta <= kAluno * kQuadro ? alvo : onde + (alvo - onde) * (kAluno * kQuadro / falta);
            for (const Perigo& k : perigos) {
                if (t >= k.de && t < k.ate && MotorDoJogo::Dentro(k.chao, onde, kCorpo)) return t;
            }
        }
        return -1.0f;
    }

    template <std::size_t N>
    std::vector<PalcoEm3D::Chamada> TorresDo(const std::array<PalcoEm3D::Chamada, N>& roteiro) {
        std::vector<PalcoEm3D::Chamada> torres;
        for (const PalcoEm3D::Chamada& c : roteiro) {
            if (c.coisa == Coisa::Torres) torres.push_back(c);
        }
        return torres;
    }
}

TEST_CASE("Palco em 3D: quem reage aos avisos passa por todas as torres, de onde quer que comece") {
    using namespace PalcoEm3D;
    const std::vector<Chamada> noAto = TorresDo(kNoAto), noLaco = TorresDo(kNoLaco);
    REQUIRE(noAto.size() == 5);
    REQUIRE(noLaco.size() == 3);
    for (float x = 20.0f; x < kCampo.w; x += 145.0f) {
        for (const float y : {330.0f, 460.0f, 590.0f, 720.0f}) {
            CAPTURE(x);
            CAPTURE(y);
            CHECK(QuandoPegam(Vector2(x, y), noAto) == -1.0f);
            CHECK(QuandoPegam(Vector2(x, y), noLaco) == -1.0f);
        }
    }
}

// ---- Os cubos que caem ----

TEST_CASE("Palco em 3D: o primeiro cubo cai em quem joga, os outros longe dele, e entre dois se passa") {
    using namespace PalcoEm3D;
    Variacao::Sorteio s(11);
    for (int vez = 0; vez < 300; ++vez) {
        const int quantos = 2 + vez % 3;
        const Vector2 aluno(s.Real(5.0f, 1195.0f), s.Real(300.0f, 740.0f));
        const std::vector<Vector2> onde = OndeCaem(s, quantos, aluno, kCampo);
        REQUIRE(onde.size() >= 2);
        CHECK(static_cast<int>(onde.size()) <= quantos);
        CHECK(MotorDoJogo::Dentro(Caixa{onde[0] - Vector2(kMeiaQueda, kMeiaQueda), onde[0] + Vector2(kMeiaQueda, kMeiaQueda)}, aluno, 10.0f));
        for (std::size_t a = 0; a < onde.size(); ++a) {
            CHECK(NoCampo(onde[a], -kMeiaQueda));
            for (std::size_t b = 0; b < a; ++b) CHECK(Longe(onde[a], onde[b]) >= kEntreQuedas);
        }
    }
    // Lado a lado, o corredor entre dois.
    CHECK(kEntreQuedas - 2.0f * kMeiaQueda > 4.0f * kCorpo);
    CHECK(OndeCaem(s, 0, Vector2(600.0f, 600.0f), kCampo).empty());
}

TEST_CASE("Palco em 3D: o cubo so cai no fim do aviso, e da tempo de sair de baixo") {
    using namespace PalcoEm3D;
    CHECK(kCaiEm == doctest::Approx(kMeioCompasso));
    float antes = kDeQueAltura;
    for (float s = 0.0f; !QuedaAcabou(s); s += 1.0f / 60.0f) {
        const float h = AlturaDaQueda(s);
        CHECK(h <= antes);
        antes = h;
        CHECK(QuedaMachuca(s) == (s >= kCaiEm));
        if (QuedaMachuca(s)) CHECK(h == doctest::Approx(0.0f));
    }
    CHECK(kReacao + (2.0f * kMeiaQueda + kCorpo) / kAluno < kCaiEm);
    CHECK(kVelocidadeDoEstilhaco < kAluno);
}

// ---- O cubo que rola ----

TEST_CASE("Palco em 3D: o cubo rola para o lado de quem joga, nunca sai pelos lados, e sempre vai embora por baixo") {
    using namespace PalcoEm3D;
    Variacao::Sorteio s(9);
    for (int vez = 0; vez < 300; ++vez) {
        Rolo r = RoloNovo(s.Real(0.0f, kCampo.w), kCampo);
        CHECK(r.centro.y < 0.0f);
        int passos = 0, deLado = 0;
        while (!RoloSaiu(r, kCampo) && passos < 60) {
            const Vector2 aluno(s.Real(5.0f, 1195.0f), s.Real(300.0f, 740.0f)), para = OndeORolo(r, kPassoDoRolo);
            Rolar(r, aluno, kCampo);
            ++passos;
            // Ele sai de onde parou.
            CHECK(Longe(r.centro, para) < 0.01f);
            const Vector2 depois = OndeORolo(r, kPassoDoRolo);
            CHECK(depois.x >= kMeioRolo - 0.01f);
            CHECK(depois.x <= kCampo.w - kMeioRolo + 0.01f);
            CHECK(r.rumo.y >= 0.0f);
            if (r.rumo.y == 0.0f) {
                ++deLado;
                CHECK(deLado <= kLadosSeguidos);
                CHECK((aluno.x - r.centro.x) * r.rumo.x > 0.0f);
            } else {
                deLado = 0;
            }
        }
        CHECK(RoloSaiu(r, kCampo));
    }
}

TEST_CASE("Palco em 3D: o cubo anda no tempo da musica, mais devagar que quem joga, e o que machuca anda com o que se ve") {
    using namespace PalcoEm3D;
    CHECK(kPassoDoRolo == doctest::Approx(kMeioCompasso / 2.0f));
    CHECK(kRola < kPassoDoRolo);
    CHECK(2.0f * kMeioRolo / kPassoDoRolo < kAluno * 0.7f);
    const Rolo r = RoloNovo(600.0f, kCampo);
    CHECK(GrausDoRolo(0.0f) == doctest::Approx(0.0f));
    CHECK(GrausDoRolo(kRola) == doctest::Approx(90.0f));
    CHECK(GrausDoRolo(kPassoDoRolo) == doctest::Approx(90.0f));
    for (float ha = 0.0f; ha <= kPassoDoRolo; ha += 0.02f) {
        const Vector2 seVe = Malhas::Tombando(r.centro, kMeioRolo, 0.0f, 2.0f * kMeioRolo, r.rumo, GrausDoRolo(ha)).Centro().p;
        CHECK(Longe(seVe, OndeORolo(r, ha)) < 0.06f * kMeioRolo);
    }
    // Em kRoloCabe ele ja chega onde se costuma jogar.
    Rolo reto = r;
    for (float t = kPassoDoRolo; t <= kRoloCabe; t += kPassoDoRolo) Rolar(reto, reto.centro, kCampo);
    CHECK(reto.centro.y + kMeioRolo > kCampo.h * 0.7f);
}

//
// A Fase Final da INF 216 na prova final do semestre: o que acontece na tela em perspectiva (PalcoEm3D.h).
//

#include "Ferreira.h"

#include <algorithm>
#include <cmath>

#include "../../../Components/AIComponents/FSMComponent.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTelaInclinadaComponent.h"
#include "../../../Interface/Devolutiva.h"
#include "../../../Interface/Malhas.h"
#include "../../../Scenes/Battle/Battle.h"
#include "../../../Scenes/Battle/ProjectileManager.h"
#include "../../Player/Player.h"
#include "BossesProjectiles/BossProjectile.h"

#include "FerreiraComum.h"

using namespace FerreiraComum;

namespace {
    const std::string kDaTorre = Devolutiva::kZona + "a torre que tomba";
    const std::string kDaQueda = Devolutiva::kZona + "o cubo que cai";
    const std::string kDoRolo = Devolutiva::kZona + "o cubo que rola";
    /// A torre e desenhada em andares, de cores alternadas.
    constexpr int kAndares = 5;
    constexpr size_t kMaximoDeCacos = 160;
    constexpr float kGravidadeDosCacos = 1100.0f;
    constexpr float kVidaDoCaco = 0.9f;

    /// O que se mira nao se perde na distancia.
    constexpr float kPoucaNeblina = 0.35f;
    constexpr SDL_Color kCorDaNave = {90, 225, 255, 255};
    constexpr float kMeioTiro = 6.5f;
    constexpr SDL_Color kCorDoFoton = {255, 236, 120, 255};
    constexpr SDL_Color kCorDoLixo = {255, 90, 225, 255};
    constexpr SDL_Color kCorDoCubo = {255, 150, 60, 255};
    constexpr SDL_Color kCorDoOuro = {255, 220, 90, 255};
    constexpr SDL_Color kCorDaTorre = {214, 70, 200, 255};
    constexpr SDL_Color kCorDoAndar = {120, 44, 150, 255};
    /// O cubo da cena vazia: cinza, com a selecao laranja em volta.
    constexpr SDL_Color kCorDoRolo = {190, 192, 204, 255};
    constexpr SDL_Color kFioDoRolo = {255, 150, 40, 255};
    constexpr SDL_Color kFio = {255, 240, 220, 200};
    constexpr SDL_Color kBranco = {255, 255, 255, 255};
    constexpr SDL_Color kSombra = {8, 4, 20, 150};
}

// ---- As chamadas ----

void Ferreira::Chamar(const PalcoEm3D::Chamada& c, const float te) {
    using namespace PalcoEm3D;
    EstadoDoPalco& p = mTruques.palco;
    const std::vector<Player*> alunos = Jogadores();
    const JogosDigitais::Campo campo = CampoPuro();
    // Na dupla, uma para cada um.
    const Vector2 aluno = alunos.empty() ? PosicaoDoAluno() : alunos[p.chamadas % alunos.size()]->GetPosition();
    ++p.chamadas;
    // O nome de cada coisa que ele poe na cena, uma vez; no laco nao ha tempo para ler.
    if (p.cena != c.coisa && MotorDoJogo::AtoDa(mFase) == MotorDoJogo::Ato::Desenho) {
        if (c.coisa == Coisa::Cunha) Anunciar("esquadrao.instanciar();", 1.1f);
        if (c.coisa == Coisa::Torres) Anunciar("torres.tombar();", 1.1f);
        if (c.coisa == Coisa::Rolo) Anunciar("new Cubo();  // Cubo (1)", 1.1f);
    }
    p.cena = c.coisa;
    switch (c.coisa) {
        case Coisa::Parede:
            NascerAParede();
            break;
        case Coisa::Cunha:
        case Coisa::Helice:
        case Coisa::Roda: {
            FormacaoViva f;
            f.forma = c.coisa;
            f.desde = te;
            f.eixo = EixoDas(c.coisa, aluno.x, campo);
            f.proximoTiro = te + kPrimeiroTiroDasNaves;
            const float vida = static_cast<float>(kVidaDaNave) * (alunos.size() > 1 ? MotorDoJogo::kNaDupla : 1.0f);
            f.naves.resize(static_cast<size_t>(QuantasNaves(c.coisa)));
            for (NaveViva& n : f.naves) n.vida = static_cast<int>(std::lround(vida));
            p.formacoes.push_back(f);
            TocarSom("toque.wav");
            break;
        }
        case Coisa::Torres:
            for (const Torre& t : Derrubar(c.qual, aluno, campo)) p.torres.push_back(TorreViva{t, te + t.atraso, false});
            TocarSom("sinal.wav");
            break;
        case Coisa::Queda:
            for (const Vector2& onde : OndeCaem(mSorteio, c.qual, aluno, campo)) {
                p.quedas.push_back(CuboQueCai{onde, te, mSorteio.Real(-160.0f, 160.0f), false});
            }
            break;
        case Coisa::Rolo:
            NascerORolo(aluno.x, te);
            break;
    }
}

void Ferreira::SeguirORoteiro(const PalcoEm3D::Chamada* de, const PalcoEm3D::Chamada* ate, const float ha, const float acaba, const float te) {
    EstadoDoPalco& p = mTruques.palco;
    p.acaba = te - ha + acaba;
    if (ha >= acaba) {
        if (!p.fechou) DissolverOPalco();
        p.fechou = true;
        return;
    }
    while (de + p.chamadas < ate && ha >= de[p.chamadas].quando) Chamar(de[p.chamadas], te);
}

void Ferreira::AtualizarOPalco(const float te, const float deltaTime) {
    using namespace PalcoEm3D;
    EstadoDoPalco& p = mTruques.palco;
    // La do horizonte, o motor atira no que as chamadas deixam livre.
    const bool noAto = MotorDoJogo::AtoDa(mFase) == MotorDoJogo::Ato::Desenho;
    const bool emCena = p.chamadas > 0 && !p.fechou;
    if (emCena && p.cena != Coisa::Roda && te >= p.proximoAnel) {
        p.proximoAnel = te + (noAto ? kMeioCompasso : kEntreAneisNoLaco);
        if (p.cena == Coisa::Parede) {
            Leque(MotorDoJogo::kGatilhoDoFoton, kTirosEntreParedes, kLequeEntreParedes, kVelocidadeDoLeque, "Foton");
        } else {
            Anel(MotorDoJogo::kGatilhoDoFoton, kFotonsDoAnel, kVelocidadeDoAnel, "Foton");
        }
        mMotor.atacou = 0.25f;
    }
    AtualizarOChao(deltaTime);
    AtualizarOsCubos(deltaTime);
    AtualizarAsNaves(te, deltaTime);
    AtualizarAsTorres(te);
    AtualizarOsQueCaem(te);
    AtualizarORolo(te, deltaTime);
    p.tremor = std::max(0.0f, p.tremor - deltaTime);
    for (Lasca& c : p.cacos) {
        c.vida -= deltaTime;
        c.p += c.v * deltaTime;
        c.sobe -= kGravidadeDosCacos * deltaTime;
        c.h += c.sobe * deltaTime;
        if (c.h < 0.0f) {
            c.h = 0.0f;
            c.sobe = std::fabs(c.sobe) * 0.35f;
            c.v = c.v * 0.6f;
        }
    }
    p.cacos.erase(std::remove_if(p.cacos.begin(), p.cacos.end(), [](const Lasca& c) { return c.vida <= 0.0f; }), p.cacos.end());
}

void Ferreira::DissolverOPalco() {
    EstadoDoPalco& p = mTruques.palco;
    p.cena = PalcoEm3D::Coisa::Parede;
    p.ouro.clear();
    for (BossProjectile*& c : mTruques.cubos) {
        if (Vivo(c)) Estilhacar(c->GetPosition(), 20.0f, kCorDoCubo, 3);
        Matar(c);
    }
    mTruques.cubos.clear();
    for (FormacaoViva& f : p.formacoes) {
        for (NaveViva& n : f.naves) Matar(n.p);
    }
    p.formacoes.clear();
    p.torres.clear();
    p.quedas.clear();
    if (p.rolo) Estilhacar(PalcoEm3D::OndeORolo(p.rolo->r, 0.0f), 60.0f, kCorDoRolo, 16);
    p.rolo.reset();
    p.outroRolo = -1.0f;
}

void Ferreira::Estilhacar(const Vector2 onde, const float altura, const SDL_Color cor, const int quantos) {
    EstadoDoPalco& p = mTruques.palco;
    // So desenho: o ruido e o do desenho, e o sorteio da luta nao anda.
    for (int k = 0; k < quantos && p.cacos.size() < kMaximoDeCacos; ++k) {
        const int s = static_cast<int>(p.cacosFeitos++) * 5;
        const float a = Math::TwoPi * Sorte(s), forca = 60.0f + 240.0f * Sorte(s + 1);
        p.cacos.push_back(Lasca{onde, altura, Vector2(Math::Cos(a), Math::Sin(a)) * forca, 180.0f + 380.0f * Sorte(s + 2),
                               5.0f + 7.0f * Sorte(s + 3), 360.0f * Sorte(s + 4), kVidaDoCaco, cor});
    }
}

void Ferreira::Pisotear(const MotorDoJogo::Caixa& chao, const std::string& causa) {
    Battle* b = Batalha();
    if (!b) return;
    for (Player* a : Jogadores()) {
        if (MotorDoJogo::Dentro(chao, a->GetPosition(), RaioDe(a) * 0.6f)) b->AcertarOAluno(*a, causa);
    }
}

// ---- As paredes ----

void Ferreira::NascerAParede() {
    using namespace TruquesDoMotor;
    const JogosDigitais::Campo campo = CampoPuro();
    mTruques.vao = ProximoVao(mSorteio, mTruques.vao < 0.0f ? PosicaoDoAluno().x : mTruques.vao, campo);
    const std::vector<Vector2> fileira = FileiraDeCubos(mTruques.vao, campo);
    const std::vector<size_t> ouro = PalcoEm3D::CubosDeOuro(mSorteio, fileira, mTruques.vao);
    const float vida = static_cast<float>(PalcoEm3D::kVidaDoCubo) * (Jogadores().size() > 1 ? MotorDoJogo::kNaDupla : 1.0f);
    for (size_t k = 0; k < fileira.size(); ++k) {
        BossProjectile* p = PecaAndando(kGatilhoDoCubo, fileira[k], "Quadro", Vector2(0.0f, kVelocidadeDosCubos));
        if (!p) continue;
        p->SetScale(p->GetScale() * kEscalaDoCubo);
        mTruques.cubos.push_back(p);
        if (std::find(ouro.begin(), ouro.end(), k) != ouro.end()) {
            mTruques.palco.ouro.push_back(CuboDeOuro{p, static_cast<int>(std::lround(vida)), 0.0f});
        }
    }
    mMotor.atacou = 0.3f;
    TocarSom("peca.wav");
}

void Ferreira::AtualizarOsCubos(const float deltaTime) {
    using namespace TruquesDoMotor;
    const JogosDigitais::Campo campo = CampoPuro();
    std::vector<CuboDeOuro>& ouro = mTruques.palco.ouro;
    for (CuboDeOuro& c : ouro) {
        const Vector2 onde = c.p->GetPosition();
        const int levou = onde.y > campo.y ? PerguntasEm(onde, kCubo * 0.62f) : 0;
        c.apanhou = levou > 0 ? 0.08f : std::max(0.0f, c.apanhou - deltaTime);
        if (levou <= 0) continue;
        mMotor.levados += static_cast<float>(levou);
        c.vida -= levou;
        if (c.vida > 0) continue;
        // Quebrou: por ali tambem se passa.
        Estilhacar(onde, 24.0f, kCorDoOuro, 9);
        if (Battle* b = Batalha()) b->Conquistar(PalcoEm3D::kPremioDoCubo);
        TocarSom("gamer_quebra1.wav");
        for (BossProjectile*& p : mTruques.cubos) {
            if (p == c.p) Matar(p);
        }
        c.p = nullptr;
    }
    for (BossProjectile*& p : mTruques.cubos) {
        if (!p) continue;
        if (p->GetPosition().y > campo.y + campo.h - 12.0f) {
            for (CuboDeOuro& c : ouro) {
                if (c.p == p) c.p = nullptr;
            }
            Matar(p);
        } else {
            p->RenovarTempoDeVida();
        }
    }
    ouro.erase(std::remove_if(ouro.begin(), ouro.end(), [](const CuboDeOuro& c) { return !c.p; }), ouro.end());
    Sanear(mTruques.cubos, true);
}

void Ferreira::AtualizarOChao(const float deltaTime) {
    EstadoDoPalco& p = mTruques.palco;
    // Com uma parede ainda no campo, ele corre com ela.
    const float quer = mTruques.cubos.empty() ? PalcoEm3D::VelocidadeDoChao(p.cena) : TruquesDoMotor::kVelocidadeDosCubos;
    p.velocidade += (quer - p.velocidade) * std::clamp(4.0f * deltaTime, 0.0f, 1.0f);
    // O chao tombado corre com eles: uma grade que se ve de longe.
    constexpr float kLado = 80.0f;
    p.correu = std::fmod(p.correu + p.velocidade * deltaTime, kLado);
    if (!mLinhasDoChao || mTruques.tombada <= 0.0f) return;
    const JogosDigitais::Campo campo = CampoPuro();
    const SDL_Color fio = ComAlfa(kMagenta, 0.75f * mTruques.tombada);
    for (float y = campo.y + p.correu; y < campo.y + campo.h; y += kLado) {
        mLinhasDoChao->Preencher(Vector2(campo.x, y - 1.5f), Vector2(campo.x + campo.w, y + 1.5f), fio);
    }
    for (float x = campo.x; x <= campo.x + campo.w; x += kLado) {
        mLinhasDoChao->Preencher(Vector2(x - 1.0f, campo.y), Vector2(x + 1.0f, campo.y + campo.h), fio);
    }
}

// ---- As naves ----

void Ferreira::AtualizarAsNaves(const float te, const float deltaTime) {
    using namespace PalcoEm3D;
    Battle* b = Batalha();
    const JogosDigitais::Campo campo = CampoPuro();
    for (FormacaoViva& f : mTruques.palco.formacoes) {
        const float s = te - f.desde;
        std::vector<size_t> atiram;
        for (size_t k = 0; k < f.naves.size(); ++k) {
            NaveViva& n = f.naves[k];
            if (n.vida <= 0) continue;
            const Vector2 antes = n.onde;
            n.onde = OndeANave(f.forma, static_cast<int>(k), s, f.eixo, campo);
            if (deltaTime > 0.0f && antes.LengthSq() > 0.0f) {
                const float deLado = (n.onde.x - antes.x) / deltaTime;
                n.inclina += (std::clamp(deLado * 0.09f, -42.0f, 42.0f) - n.inclina) * std::clamp(8.0f * deltaTime, 0.0f, 1.0f);
            }
            n.apanhou = std::max(0.0f, n.apanhou - deltaTime);
            if (!DentroDoCampo(n.onde, 10.0f)) {
                Matar(n.p);
                continue;
            }
            // O corpo, um colisor sem cara no chao embaixo dela, onde esta a sombra.
            if (!n.p) {
                n.p = Peca(kGatilhoDaNave, n.onde, "Vazia");
                if (n.p) n.p->DefinirCenario(true);
            }
            if (n.p) {
                n.p->SetPosition(n.onde);
                n.p->RenovarTempoDeVida();
            }
            if (mLinhasDoChao) {
                mLinhasDoChao->Triangulo(n.onde + Vector2(0.0f, kTamanhoDaNave * 1.2f), n.onde + Vector2(-kTamanhoDaNave, -kTamanhoDaNave * 0.7f),
                                         n.onde + Vector2(kTamanhoDaNave, -kTamanhoDaNave * 0.7f), kSombra);
            }
            if (n.onde.y < campo.y + kNaveAtiraAte * campo.h) atiram.push_back(k);
            const int levou = PerguntasEm(n.onde, kRaioDaNave);
            if (levou <= 0) continue;
            mMotor.levados += static_cast<float>(levou);
            n.apanhou = 0.08f;
            n.vida -= levou;
            if (n.vida > 0) continue;
            Matar(n.p);
            Estilhacar(n.onde, kAlturaDaNave, kCorDaNave, 10);
            if (b) {
                b->Faiscar(n.onde, Hud::Faisca::Derrubada);
                b->Conquistar(kPremioDaNave);
            }
            TocarSom("gamer_quebra1.wav");
        }
        if (te < f.proximoTiro) continue;
        // Sem ninguem para atirar a vez passa, e nao se acumula.
        f.proximoTiro += EntreTirosDas(f.forma);
        if (atiram.empty()) continue;
        if (f.forma == Coisa::Helice) atiram = {atiram[static_cast<size_t>(mSorteio.Inteiro(0, static_cast<int>(atiram.size()) - 1))]};
        const std::vector<Player*> alunos = Jogadores();
        const Vector2 alvo = alunos.empty() ? PosicaoDoAluno() : alunos[static_cast<size_t>(mSorteio.Inteiro(0, static_cast<int>(alunos.size()) - 1))]->GetPosition();
        const Vector2 meio = MeioDasNaves(f.forma, s, f.eixo, campo);
        for (const size_t k : atiram) {
            const Vector2 de = f.naves[k].onde;
            Um(MotorDoJogo::kGatilhoDoFoton, de, "Foton", TiroDaNave(f.forma, de, meio, alvo));
        }
        SomDoDisparo();
    }
    auto& fs = mTruques.palco.formacoes;
    fs.erase(std::remove_if(fs.begin(), fs.end(), [&](FormacaoViva& f) {
        const bool acabou = te - f.desde >= DuracaoDas(f.forma);
        if (acabou) {
            for (NaveViva& n : f.naves) Matar(n.p);
        }
        return acabou;
    }), fs.end());
}

// ---- As torres ----

void Ferreira::AtualizarAsTorres(const float te) {
    using namespace PalcoEm3D;
    std::vector<TorreViva>& torres = mTruques.palco.torres;
    for (TorreViva& t : torres) {
        const float s = te - t.desde;
        if (s < 0.0f) continue;
        const Caixa chao = ChaoDa(t.t);
        const float caiEm = kAvisaATorre + kTombaATorre;
        if (s < caiEm && mLinhasDoChao) {
            // O chao em que ela vai cair, que se enche no rumo dela.
            const float u = std::clamp(s / caiEm, 0.0f, 1.0f);
            const Vector2 tamanho = chao.ate - chao.de;
            const Vector2 de(t.t.rumo.x < 0.0f ? chao.ate.x - tamanho.x * u : chao.de.x, chao.de.y);
            const Vector2 ate(t.t.rumo.x > 0.0f ? chao.de.x + tamanho.x * u : chao.ate.x, t.t.rumo.y > 0.0f ? chao.de.y + tamanho.y * u : chao.ate.y);
            mLinhasDoChao->Preencher(chao.de, chao.ate, ComAlfa(kPerigo, Aceso(te, 0.07f) ? 0.32f : 0.22f));
            mLinhasDoChao->Preencher(de, ate, ComAlfa(kPerigo, 0.35f));
            Retangulo(chao.de, chao.ate, kPerigo);
        }
        if (!t.caiu && s >= caiEm) {
            t.caiu = true;
            mTruques.palco.tremor = 0.22f;
            for (int k = 0; k < 4; ++k) {
                Estilhacar(t.t.pe + t.t.rumo * (t.t.altura * (0.25f + 0.25f * static_cast<float>(k))), 20.0f, k % 2 == 0 ? kCorDaTorre : kCorDoAndar, 4);
            }
            TocarSom("gamer_quebra2.wav");
        }
        if (TorreMachuca(s)) Pisotear(chao, kDaTorre);
    }
    torres.erase(std::remove_if(torres.begin(), torres.end(), [te](const TorreViva& t) { return TorreAcabou(te - t.desde); }), torres.end());
}

// ---- Os cubos que caem ----

void Ferreira::AtualizarOsQueCaem(const float te) {
    using namespace PalcoEm3D;
    std::vector<CuboQueCai>& quedas = mTruques.palco.quedas;
    const Vector2 meia(kMeiaQueda, kMeiaQueda);
    for (CuboQueCai& q : quedas) {
        const float s = te - q.desde;
        if (s < kCaiEm && mLinhasDoChao) {
            const float u = std::clamp(s / kCaiEm, 0.0f, 1.0f);
            mLinhasDoChao->Preencher(q.onde - meia * u, q.onde + meia * u, ComAlfa(kSombra, 0.6f + 1.0f * u));
            Retangulo(q.onde - meia, q.onde + meia, Aceso(te, 0.08f) ? kPerigo : ComAlfa(kPerigo, 0.5f));
        }
        if (!q.caiu && s >= kCaiEm) {
            q.caiu = true;
            mTruques.palco.tremor = 0.18f;
            Estilhacar(q.onde, 30.0f, kCorDoCubo, 6);
            const float giro = mSorteio.Real(0.0f, 360.0f);
            for (int k = 0; k < kEstilhacos; ++k) {
                const float a = Math::ToRadians(giro + 360.0f * static_cast<float>(k) / static_cast<float>(kEstilhacos));
                const Vector2 rumo(Math::Cos(a), Math::Sin(a));
                Um(MotorDoJogo::kGatilhoDoFoton, q.onde + rumo * kMeiaQueda, "Lixo", rumo * kVelocidadeDoEstilhaco);
            }
            TocarSom("peca.wav");
        }
        if (QuedaMachuca(s)) Pisotear(Caixa{q.onde - meia, q.onde + meia}, kDaQueda);
        if (QuedaAcabou(s)) Estilhacar(q.onde, 40.0f, kCorDoCubo, 8);
    }
    quedas.erase(std::remove_if(quedas.begin(), quedas.end(), [te](const CuboQueCai& q) { return QuedaAcabou(te - q.desde); }), quedas.end());
}

// ---- O cubo que rola ----

void Ferreira::NascerORolo(const float x, const float te) {
    EstadoDoPalco& p = mTruques.palco;
    RoloVivo v;
    v.r = PalcoEm3D::RoloNovo(x, CampoPuro());
    v.passo = te;
    v.vida = PalcoEm3D::kVidaDoRolo * (Jogadores().size() > 1 ? MotorDoJogo::kNaDupla : 1.0f);
    p.rolo = v;
    ++p.rolos;
    TocarSom("gamer_racha.wav");
}

void Ferreira::AtualizarORolo(const float te, const float deltaTime) {
    using namespace PalcoEm3D;
    EstadoDoPalco& p = mTruques.palco;
    const JogosDigitais::Campo campo = CampoPuro();
    if (!p.rolo && p.outroRolo >= 0.0f && te >= p.outroRolo) {
        p.outroRolo = -1.0f;
        NascerORolo(PosicaoDoAluno().x, te);
        Anunciar("new Cubo();  // Cubo (" + std::to_string(p.rolos) + ")", 0.9f);
    }
    if (!p.rolo) return;
    RoloVivo& v = *p.rolo;
    const Vector2 meia(kMeioRolo, kMeioRolo);
    const std::vector<Player*> alunos = Jogadores();
    // Atras de quem estiver mais perto.
    Vector2 aluno = PosicaoDoAluno();
    for (const Player* a : alunos) {
        if ((a->GetPosition() - v.r.centro).LengthSq() < (aluno - v.r.centro).LengthSq()) aluno = a->GetPosition();
    }
    while (te - v.passo >= kPassoDoRolo) {
        v.passo += kPassoDoRolo;
        Rolar(v.r, aluno, campo);
        v.bateu = false;
    }
    const auto chamarOutro = [&] {
        if (te + kOutroRolo + kRoloCabe <= p.acaba) p.outroRolo = te + kOutroRolo;
        p.rolo.reset();
    };
    if (RoloSaiu(v.r, campo)) {
        chamarOutro();
        return;
    }
    const float ha = te - v.passo;
    if (!v.bateu && ha >= kRola) {
        // Cada face que bate no chao: um tranco.
        v.bateu = true;
        p.tremor = std::max(p.tremor, 0.14f);
        TocarSom("peca.wav");
    }
    const Vector2 onde = OndeORolo(v.r, ha), para = v.r.centro + v.r.rumo * (2.0f * kMeioRolo);
    if (mLinhasDoChao) {
        mLinhasDoChao->Preencher(onde - meia * 1.08f, onde + meia * 1.08f, kSombra);
        if (ha < kRola) mLinhasDoChao->Preencher(para - meia, para + meia, ComAlfa(kPerigo, 0.35f));
    }
    if (ha < kRola) Retangulo(para - meia, para + meia, kPerigo);
    v.apanhou = std::max(0.0f, v.apanhou - deltaTime);
    Pisotear(Caixa{onde - meia * 0.92f, onde + meia * 0.92f}, kDoRolo);
    if (const int levou = PerguntasEm(onde, kMeioRolo * 1.1f); levou > 0) {
        v.levou += static_cast<float>(levou);
        v.apanhou = 0.06f;
        mMotor.levados += static_cast<float>(levou);
    }
    if (v.levou < v.vida) return;
    Battle* b = Batalha();
    if (b) {
        b->Conquistar(kPremioDoRolo);
        for (int k = 0; k < 6; ++k) b->Faiscar(onde + Vector2(130.0f * (Sorte(k * 5) - 0.5f), 130.0f * (Sorte(k * 5 + 2) - 0.5f)), Hud::Faisca::Derrubada);
    }
    Estilhacar(onde, 70.0f, kCorDoRolo, 40);
    p.tremor = 0.3f;
    mClarao = 0.12f;
    mCorDoClarao = kOuro;
    TocarSom("gamer_quebra2.wav");
    chamarOutro();
}

// ---- O desenho ----

void Ferreira::PorOsSolidos(std::vector<DrawTelaInclinadaComponent::Solido>& s, const float te) const {
    using namespace PalcoEm3D;
    const EstadoDoPalco& p = mTruques.palco;
    const JogosDigitais::Campo campo = CampoPuro();
    const float u = mTruques.tombada;
    for (const BossProjectile* c : mTruques.cubos) {
        if (!c || c->GetPosition().y <= campo.y) continue;
        const auto ouro = std::find_if(p.ouro.begin(), p.ouro.end(), [c](const CuboDeOuro& o) { return o.p == c; });
        const float meio = TruquesDoMotor::kCubo / 2.0f * c->GetScale() / TruquesDoMotor::kEscalaDoCubo - 1.0f;
        // Eles saem do chao no fundo, e chegam inteiros.
        const float sobe = std::clamp((c->GetPosition().y - campo.y) / 60.0f, 0.0f, 1.0f);
        s.push_back({Malhas::Caixa(c->GetPosition(), meio, 2.0f * meio * u * sobe),
                     ouro == p.ouro.end() ? kCorDoCubo : ouro->apanhou > 0.0f ? kBranco : kCorDoOuro, kFio});
    }
    // Os tiros tambem ganham corpo, um pouco acima do desenho deles, que fica de sombra: no fundo do plano, onde ele quase
    // se apaga, ainda se ve cada um chegando.
    Battle* b = Batalha();
    if (const ProjectileManager* gerente = b ? b->GerenteDeProjeteis() : nullptr) {
        for (const auto& t : gerente->GetBossProjectiles()) {
            if (!t || t->GetState() != ActorState::Active || t->Cenario() || !DentroDoCampo(t->GetPosition())) continue;
            const auto* d = t->GetComponent<DrawAnimatedComponent>();
            const bool foton = d && d->GetAnimation() == "Foton";
            if (!foton && !(d && d->GetAnimation() == "Lixo")) continue;
            s.push_back({Malhas::Caixa(t->GetPosition(), kMeioTiro, 2.0f * kMeioTiro * u, 5.0f * u, 260.0f * mRelogio), foton ? kCorDoFoton : kCorDoLixo,
                         kBranco, kPoucaNeblina});
        }
    }
    for (const FormacaoViva& f : p.formacoes) {
        for (const NaveViva& n : f.naves) {
            if (n.vida <= 0 || !DentroDoCampo(n.onde, 10.0f)) continue;
            const float boia = 5.0f * Math::Sin(5.0f * mRelogio + n.onde.x * 0.02f);
            s.push_back({Malhas::Nave(n.onde, (kAlturaDaNave + boia) * u, kTamanhoDaNave, n.inclina), n.apanhou > 0.0f ? kBranco : kCorDaNave, kFio, kPoucaNeblina});
        }
    }
    for (const TorreViva& t : p.torres) {
        const float ha = te - t.desde;
        if (ha < 0.0f) continue;
        const float quanto = QuantoDaTorre(ha), graus = GrausDaTorre(ha);
        // De pe ela sobe do chao; deitada, ela afunda nele.
        const float altura = t.caiu ? t.t.altura : t.t.altura * quanto;
        const float meio = t.caiu ? std::max(1.0f, kMeiaTorre * quanto) : kMeiaTorre;
        const Vector2 pe = PeDaTorre(t.t, graus) + t.t.rumo * (kMeiaTorre - meio);
        const float treme = graus <= 0.0f && ha > kSobeATorre ? 1.2f * Math::Sin(46.0f * ha) : 0.0f;
        for (int k = 0; k < kAndares; ++k) {
            const float de = altura * static_cast<float>(k) / kAndares, ate = altura * static_cast<float>(k + 1) / kAndares;
            s.push_back({Malhas::Tombando(pe, meio, de, ate, t.t.rumo, graus + treme), k % 2 == 0 ? kCorDaTorre : kCorDoAndar, kFio});
        }
    }
    for (const CuboQueCai& q : p.quedas) {
        const float ha = te - q.desde, h = AlturaDaQueda(ha);
        if (h >= kDeQueAltura) continue;
        s.push_back({Malhas::Caixa(q.onde, kMeiaQueda, 2.0f * kMeiaQueda, h, q.gira * h / kDeQueAltura), kCorDoCubo, kFio});
    }
    if (p.rolo) {
        const RoloVivo& v = *p.rolo;
        const float falta = std::clamp(1.0f - v.levou / v.vida, 0.0f, 1.0f);
        // Quanto mais ele apanha, mais vermelho.
        const SDL_Color cor{kCorDoRolo.r, static_cast<Uint8>(static_cast<float>(kCorDoRolo.g) * (0.35f + 0.65f * falta)),
                            static_cast<Uint8>(static_cast<float>(kCorDoRolo.b) * (0.35f + 0.65f * falta)), 255};
        s.push_back({Malhas::Tombando(v.r.centro, kMeioRolo, 0.0f, 2.0f * kMeioRolo, v.r.rumo, GrausDoRolo(te - v.passo)),
                     v.apanhou > 0.0f ? kBranco : cor, kFioDoRolo, kPoucaNeblina});
    }
    for (const Lasca& c : p.cacos) {
        const float some = std::clamp(c.vida / 0.25f, 0.0f, 1.0f);
        s.push_back({Malhas::Caixa(c.p, c.lado * some, 2.0f * c.lado * some, c.h, c.gira + 400.0f * c.vida), c.cor, ComAlfa(kFio, 0.4f)});
    }
}

// ---- O piloto da simulacao ----

std::vector<Ferreira::ZonaDoPiloto> Ferreira::ZonasDoPiloto() const {
    using namespace PalcoEm3D;
    std::vector<ZonaDoPiloto> zonas;
    const auto* fsm = GetComponent<FSMComponent>();
    if (!mVestido || !fsm) return zonas;
    const float te = fsm->GetStateTime();
    for (const SelecaoViva& s : mMotor.selecoes) {
        const float ha = te - s.aperta;
        if (ha < MotorDoJogo::kArrasta + MotorDoJogo::kSolta) {
            zonas.push_back({s.caixa, ha, MotorDoJogo::kArrasta - ha, MotorDoJogo::kArrasta + MotorDoJogo::kSolta - ha});
        }
    }
    // As copias (CopiasDaFinal.h): o chao, e o ponto por onde o bote e a mira travada vao passar.
    for (const ZonaNoChao& x : mTruques.zonas) {
        const float ha = te - x.desde;
        zonas.push_back({x.z.caixa, ha, x.z.avisa - ha, x.z.avisa + x.z.dura - ha});
    }
    for (const VezDaCopia& v : mTruques.vezes) {
        const CopiasDaFinal::Tempos t = CopiasDaFinal::TemposDe(v.papel.golpe);
        const float ha = te - v.desde;
        const bool mirada = v.papel.golpe == CopiasDaFinal::Golpe::Bote || v.papel.golpe == CopiasDaFinal::Golpe::Mira;
        if (!mirada || ha < t.trava || ha > t.faz + 0.4f) continue;
        const Vector2 meia(40.0f, 40.0f);
        zonas.push_back({Caixa{v.alvo - meia, v.alvo + meia}, ha - t.trava, t.faz - ha, t.faz + 0.4f - ha});
    }
    const EstadoDoPalco& p = mTruques.palco;
    for (const TorreViva& t : p.torres) {
        const float ha = te - t.desde, cai = kAvisaATorre + kTombaATorre;
        if (ha >= 0.0f && ha < cai + kFicaDeitada) zonas.push_back({ChaoDa(t.t), ha, cai - ha, cai + kFicaDeitada - ha});
    }
    const Vector2 meia(kMeiaQueda, kMeiaQueda), meio(kMeioRolo, kMeioRolo);
    for (const CuboQueCai& q : p.quedas) {
        const float ha = te - q.desde;
        zonas.push_back({Caixa{q.onde - meia, q.onde + meia}, ha, kCaiEm - ha, kCaiEm + kFicaNoChao - ha});
    }
    if (p.rolo) {
        // Onde ele esta, para onde vai, e, dali, a casa de baixo.
        const float ha = te - p.rolo->passo;
        const Vector2 aqui = p.rolo->r.centro, para = aqui + p.rolo->r.rumo * (2.0f * kMeioRolo), depois = para + Vector2(0.0f, 2.0f * kMeioRolo);
        zonas.push_back({Caixa{aqui - meio, aqui + meio}, 1.0f, 0.0f, std::max(0.05f, kRola - ha)});
        zonas.push_back({Caixa{para - meio, para + meio}, 1.0f, std::max(0.0f, 0.1f - ha), kPassoDoRolo - ha + kRola});
        zonas.push_back({Caixa{depois - meio, depois + meio}, 1.0f, kPassoDoRolo - ha + 0.1f, 2.0f * kPassoDoRolo - ha + kRola});
    }
    return zonas;
}

std::optional<Vector2> Ferreira::LugarLivre(const Vector2 aluno) const {
    const std::vector<ZonaDoPiloto> zonas = ZonasDoPiloto();
    if (zonas.empty()) return std::nullopt;
    const JogosDigitais::Campo campo = CampoPuro();
    const auto livre = [&](const Vector2 onde) {
        return std::none_of(zonas.begin(), zonas.end(), [&](const ZonaDoPiloto& z) { return MotorDoJogo::Dentro(z.area, onde, 20.0f); });
    };
    // Ja fora deles, ele fica: voltar para o lugar de sempre seria entrar outra vez.
    if (livre(aluno)) return aluno;
    std::optional<Vector2> melhor;
    float menor = 1e9f;
    for (float dx = -320.0f; dx <= 320.0f; dx += 20.0f) {
        for (float dy = -320.0f; dy <= 320.0f; dy += 20.0f) {
            const Vector2 onde = aluno + Vector2(dx, dy);
            const float longe = Vector2(dx, dy).Length();
            if (longe >= menor || onde.y < campo.y + 0.4f * campo.h || !DentroDoCampo(onde, -30.0f) || !livre(onde)) continue;
            menor = longe;
            melhor = onde;
        }
    }
    return melhor;
}

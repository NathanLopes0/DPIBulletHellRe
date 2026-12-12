//
// Os aprendizados do Modo Semestre valendo na luta (AprendizadosEmCampo.h).
//

#include "AprendizadosEmCampo.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <unordered_set>

#include "Battle.h"
#include "ProjectileManager.h"
#include "../TextoDeCena.h"
#include "../../Actors/Actor.h"
#include "../../Actors/Player/Player.h"
#include "../../Actors/Player/PlayerProjectile.h"
#include "../../Actors/Teachers/Boss.h"
#include "../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../Components/DrawComponents/DrawTextComponent.h"
#include "../../Components/RigidBodyComponent.h"
#include "../../Interface/Hud.h"
#include "../../Motor/AudioSystem.h"
#include "../../Motor/Game.h"

using namespace Aprendizados;

namespace {
    /// O branco do que esquenta e do texto, e o verde de quem restaura (o da aprovada).
    constexpr SDL_Color kBranco{255, 255, 255, 255};
    constexpr SDL_Color kVerde{130, 215, 150, 255};
    /// Quanto o rastro do arranque fica na tela depois de passar (s).
    constexpr float kVidaDoRastro = 0.35f;
    /// Quanto o carimbo dura (s): pula e some em menos de um segundo (V5).
    constexpr float kVidaDoCarimbo = 0.8f;
    /// A onda do reboot abre neste tempo (s).
    constexpr float kAberturaDoReboot = 0.25f;
    /// O titulo da janela da VM, acima do centro dela (px).
    constexpr float kAlturaDoTitulo = -47.0f;

    SDL_Color ComAlfa(SDL_Color c, const float alfa) {
        c.a = static_cast<Uint8>(std::clamp(static_cast<float>(c.a) * alfa, 0.0f, 255.0f));
        return c;
    }

    Vector3 ParaVector3(const SDL_Color& c) {
        return Vector3(static_cast<float>(c.r) / 255.0f, static_cast<float>(c.g) / 255.0f, static_cast<float>(c.b) / 255.0f);
    }

    void Circulo(DrawLinhasComponent& l, const Vector2 centro, const float raio, const SDL_Color cor, const int lados = 16) {
        for (int k = 0; k < lados; ++k) {
            const float a0 = Math::TwoPi * static_cast<float>(k) / static_cast<float>(lados);
            const float a1 = Math::TwoPi * static_cast<float>(k + 1) / static_cast<float>(lados);
            l.Acrescentar(centro + Vector2(Math::Cos(a0), Math::Sin(a0)) * raio,
                          centro + Vector2(Math::Cos(a1), Math::Sin(a1)) * raio, cor);
        }
    }

    void Retangulo(DrawLinhasComponent& l, const Vector2 de, const Vector2 ate, const SDL_Color cor) {
        l.Acrescentar(de, Vector2(ate.x, de.y), cor);
        l.Acrescentar(Vector2(ate.x, de.y), ate, cor);
        l.Acrescentar(ate, Vector2(de.x, ate.y), cor);
        l.Acrescentar(Vector2(de.x, ate.y), de, cor);
    }

    /// A onda quadrada de 'x0' a 'x1' em volta de 'y': cada meio periodo com 'meio' px, andando com
    /// 'fase' (px).
    void OndaQuadrada(DrawLinhasComponent& l, const float x0, const float x1, const float y, const float meio,
                      const float altura, const float fase, const SDL_Color cor) {
        if (meio <= 0.5f || x1 <= x0) return;
        float desloc = std::fmod(fase, 2.0f * meio);
        if (desloc < 0.0f) desloc += 2.0f * meio;
        float borda = x0 - desloc;
        int k = 0;
        while (borda < x1) {
            const float yNivel = (k % 2 == 0) ? y - altura / 2.0f : y + altura / 2.0f;
            const float a = std::max(borda, x0);
            const float b = std::min(borda + meio, x1);
            if (b > a) l.Acrescentar(Vector2(a, yNivel), Vector2(b, yNivel), cor);
            const float proxima = borda + meio;
            if (proxima > x0 && proxima < x1) {
                l.Acrescentar(Vector2(proxima, y - altura / 2.0f), Vector2(proxima, y + altura / 2.0f), cor);
            }
            borda = proxima;
            ++k;
        }
    }

    /// O aluno em contorno: a cabeca e os ombros, para a janela da VM e as copias do pipeline.
    void Contorno(DrawLinhasComponent& l, const Vector2 c, const SDL_Color cor) {
        Circulo(l, c + Vector2(0.0f, -9.0f), 6.0f, cor, 10);
        l.Acrescentar(c + Vector2(-6.0f, -1.0f), c + Vector2(6.0f, -1.0f), cor);
        l.Acrescentar(c + Vector2(-6.0f, -1.0f), c + Vector2(-10.0f, 15.0f), cor);
        l.Acrescentar(c + Vector2(6.0f, -1.0f), c + Vector2(10.0f, 15.0f), cor);
        l.Acrescentar(c + Vector2(-10.0f, 15.0f), c + Vector2(10.0f, 15.0f), cor);
    }
}

AprendizadosEmCampo::AprendizadosEmCampo(Battle& batalha, Player& aluno, const Caderno& caderno)
    : mBatalha(batalha), mAluno(aluno) {
    mNivelDoOverclock = caderno.Nivel(Id::Overclock);
    mNivelDaArvore = caderno.Nivel(Id::ArvoreDeBusca);
    mNivelDoSnapshot = caderno.Nivel(Id::Snapshot);

    // O aluno para no campo com o centro a uma altura do desenho do fundo, e o desenho dele vai ate
    // meia altura abaixo disso (Player::PrenderNoCampo, MolduraDoCampo).
    const SDL_FRect campo = batalha.GetPlayfieldBounds();
    const auto* desenho = aluno.GetComponent<DrawAnimatedComponent>();
    const float altura = desenho ? static_cast<float>(desenho->GetSpriteHeight()) : 48.0f;
    mFundoVisivel = campo.y + campo.h - altura / 2.0f;

    auto efeitos = std::make_unique<Actor>(&batalha);
    mLinhas = efeitos->AddComponent<DrawLinhasComponent>(kOrdem);
    batalha.AddActor(std::move(efeitos));

    Font* fonte = batalha.FonteDoPlacar();
    const auto texto = [&](const int tamanho, const int largura) {
        DrawTextComponent* t = CriarTexto(batalha, fonte, " ", Vector2::Zero, tamanho, largura, tamanho + 8, kOrdem + 2);
        t->SetIsVisible(false);
        return t;
    };
    mMostrador = texto(15, 80);
    mTituloDaJanela = texto(12, 140);
    mCarimbo = texto(18, 160);
}

Vector2 AprendizadosEmCampo::Centro() const {
    const auto* c = mAluno.GetComponent<CircleColliderComponent>();
    return c ? c->GetCenter() : mAluno.GetPosition();
}

SDL_Color AprendizadosEmCampo::Cor(const Uint8 alfa) const {
    const Hud::Rgb c = Hud::CorDoAluno(0);
    return SDL_Color{c.r, c.g, c.b, alfa};
}

void AprendizadosEmCampo::AoPassarOTempo(Battle& /*b*/, const float deltaTime, const bool emPausa) {
    if (emPausa) return;
    mRelogio += deltaTime;
    if (mNivelDoOverclock > 0) AtualizarOOverclock(deltaTime);
    if (mNivelDaArvore > 0) AtualizarAArvore(deltaTime);
    if (mNivelDoSnapshot > 0) AtualizarOSnapshot(deltaTime);
    AndarOCarimbo(deltaTime);
}

void AprendizadosEmCampo::AoFimDoQuadro(Battle& /*b*/) {
    mLinhas->Limpar();
    if (mNivelDoSnapshot > 0) DesenharOSnapshot();
    if (mNivelDaArvore > 0) DesenharAArvore();
    if (mNivelDoOverclock > 0) DesenharOOverclock();
}

void AprendizadosEmCampo::AoSerAcertado(Battle& /*b*/, const Player& aluno, const bool /*porUmTiro*/) {
    if (&aluno == &mAluno) mSao = 0.0f;
}

void AprendizadosEmCampo::Carimbar(const std::string& texto, const Vector2 onde, const SDL_Color cor) {
    mCarimbo->SetText(texto);
    mCarimbo->SetColor(ParaVector3(cor));
    mCarimbo->SetIsVisible(true);
    mOndeDoCarimbo = onde;
    mIdadeDoCarimbo = 0.0f;
    mCarimbo->GetOwner()->SetPosition(onde);
}

void AprendizadosEmCampo::AndarOCarimbo(const float deltaTime) {
    if (mIdadeDoCarimbo < 0.0f) return;
    mIdadeDoCarimbo += deltaTime;
    if (mIdadeDoCarimbo >= kVidaDoCarimbo) {
        mIdadeDoCarimbo = -1.0f;
        mCarimbo->SetIsVisible(false);
        return;
    }
    // Pula: sobe depressa, quica de leve e para.
    const float u = mIdadeDoCarimbo / kVidaDoCarimbo;
    const float pulo = 22.0f * (1.0f - (1.0f - u) * (1.0f - u)) + 6.0f * Math::Sin(Math::Pi * std::min(1.0f, u * 3.0f));
    mCarimbo->GetOwner()->SetPosition(mOndeDoCarimbo - Vector2(0.0f, pulo));
}

// ---- O overclock: segurar o foco carrega o clock; soltar arranca ----

void AprendizadosEmCampo::AtualizarOOverclock(const float deltaTime) {
    const bool focado = mAluno.Focado();
    if (focado) {
        mSegurado += deltaTime;
    } else {
        if (mFocadoAntes) {
            const float clock = Overclock::Clock(mSegurado);
            if (clock >= Overclock::kClockParaArrancar) {
                const Overclock::Arranque a = Overclock::DoClock(clock);
                mAluno.Impulsionar(a.segundos, a.fator);
                mArranque = a.segundos;
                mDuracaoDoArranque = a.segundos;
                mClockDoArranque = clock;
                mProximaBorda = 0.0f;
                // O nivel 3: o primeiro ciclo atravessa os tiros.
                if (mNivelDoOverclock >= 3) mAluno.Proteger(Overclock::kPrimeiroCiclo);
                Carimbar(std::to_string(static_cast<int>(std::lround(clock))) + " GHz", Centro() + Vector2(0.0f, -42.0f), kBranco);
                if (auto* audio = mBatalha.GetGame()->GetAudio()) {
                    audio->SetSoundVolume(audio->PlaySound("powerup.wav", false), 40);
                }
            }
        }
        mSegurado = 0.0f;
    }
    mFocadoAntes = focado;

    for (PontoDoRastro& p : mRastroDoArranque) p.idade += deltaTime;
    while (!mRastroDoArranque.empty() && mRastroDoArranque.front().idade > kVidaDoRastro) mRastroDoArranque.pop_front();

    if (mArranque <= 0.0f) return;
    mArranque = std::max(0.0f, mArranque - deltaTime);
    mRastroDoArranque.push_back({Centro(), 0.0f});
    // O nivel 2: uma Duvida a mais em cada borda do clock.
    if (mNivelDoOverclock >= 2) {
        mProximaBorda -= deltaTime;
        if (mProximaBorda <= 0.0f) {
            mProximaBorda += Overclock::EntreBordas(mClockDoArranque);
            mAluno.DispararExtra(Centro(), Vector2(0.0f, -1.0f));
        }
    }
}

void AprendizadosEmCampo::DesenharOOverclock() {
    DrawLinhasComponent& l = *mLinhas;
    const Vector2 c = Centro();

    // Focado: a onda quadrada embaixo dele acelera com o clock, e o mostrador diz quanto. Colado no
    // fundo do campo nao cabe embaixo: os dois vao para cima da cabeca.
    // Restaurando, a volta e da VM: o clock nao aparece por cima dela.
    const bool carregando = mAluno.Focado() && mSegurado > 0.08f && mRestaurando < 0.0f;
    bool mostrador = carregando;
    if (carregando) {
        const SDL_FRect campo = mBatalha.GetPlayfieldBounds();
        const float precisa = c.y + 58.0f;
        if (!mOndaEmCima && precisa > mFundoVisivel) mOndaEmCima = true;
        if (mOndaEmCima && precisa + 16.0f <= mFundoVisivel) mOndaEmCima = false;
        const bool embaixo = !mOndaEmCima;
        const float x0 = std::max(c.x - 34.0f, campo.x + 2.0f);
        const float x1 = std::min(c.x + 34.0f, campo.x + campo.w - 2.0f);
        const float clock = Overclock::Clock(mSegurado);
        const bool pronto = clock >= Overclock::kClockParaArrancar;
        const SDL_Color cor = pronto ? Cor(230) : Cor(120);
        OndaQuadrada(l, x0, x1, embaixo ? c.y + 30.0f : c.y - 36.0f, 34.0f / clock, 9.0f, mRelogio * 40.0f * clock, cor);
        mMostrador->SetText(std::to_string(static_cast<int>(std::floor(clock))) + " GHz");
        mMostrador->SetColor(ParaVector3(pronto ? kBranco : Cor()));
        const Vector2 onde(std::clamp(c.x, campo.x + 40.0f, campo.x + campo.w - 40.0f), embaixo ? c.y + 46.0f : c.y - 52.0f);
        mMostrador->GetOwner()->SetPosition(onde);
        // Em cima do titulo da janela da VM o mostrador sai; a onda fica, e ela tambem diz o clock.
        if (mCentroDoSnapshot) {
            const Vector2 titulo = *mCentroDoSnapshot + Vector2(0.0f, kAlturaDoTitulo);
            mostrador = std::fabs(onde.x - titulo.x) >= 80.0f || std::fabs(onde.y - titulo.y) >= 18.0f;
        }
    }
    mMostrador->SetIsVisible(mostrador);

    // O rastro do arranque e a propria onda quadrada, que apaga atras dele.
    for (size_t i = 1; i < mRastroDoArranque.size(); ++i) {
        const PontoDoRastro& a = mRastroDoArranque[i - 1];
        const PontoDoRastro& b = mRastroDoArranque[i];
        const Vector2 d = b.onde - a.onde;
        if (d.LengthSq() < 0.25f) continue;
        Vector2 lado(-d.y, d.x);
        lado.Normalize();
        const float sa = (i % 2 == 0) ? 5.0f : -5.0f;
        const SDL_Color cor = ComAlfa(Cor(), 1.0f - b.idade / kVidaDoRastro);
        l.Acrescentar(a.onde + lado * sa, b.onde + lado * sa, cor);
        l.Acrescentar(b.onde + lado * sa, b.onde - lado * sa, cor);
    }
    if (mArranque <= 0.0f) return;

    // No arranque, o aluno fica branco de quente e o ar treme em cima dele.
    const float u = 1.0f - mArranque / std::max(0.01f, mDuracaoDoArranque);
    Circulo(l, c, 17.0f + 2.0f * Math::Sin(mRelogio * 40.0f), ComAlfa(kBranco, 0.85f - 0.4f * u), 14);
    for (int k = -1; k <= 1; ++k) {
        const float x = c.x + 9.0f * static_cast<float>(k);
        for (int s = 0; s < 3; ++s) {
            const float y0 = c.y - 22.0f - 7.0f * static_cast<float>(s);
            const float onda = 3.0f * Math::Sin(mRelogio * 26.0f + static_cast<float>(s + k));
            l.Acrescentar(Vector2(x + onda, y0), Vector2(x - onda, y0 - 7.0f), ComAlfa(kBranco, 0.7f));
        }
    }
    // O nivel 3: o rastro vira copias dele em fila, como as instrucoes no pipeline.
    if (mNivelDoOverclock >= 3) {
        const size_t n = mRastroDoArranque.size();
        for (int k = 1; k <= 3; ++k) {
            const size_t passo = static_cast<size_t>(k) * 4;
            if (passo >= n) break;
            const Vector2 onde = mRastroDoArranque[n - 1 - passo].onde;
            Contorno(l, onde, ComAlfa(Cor(), 0.75f - 0.18f * static_cast<float>(k)));
        }
    }
}

// ---- A arvore de busca: a Duvida desce ate o professor comparando ----

float AprendizadosEmCampo::AlvoDe(const Vector2 onde) const {
    float melhor = -1.0f;
    float alvo = onde.x;
    for (const Boss* corpo : mBatalha.Corpos()) {
        if (!corpo || corpo->GetState() != ActorState::Active) continue;
        const float d = (corpo->GetPosition() - onde).LengthSq();
        if (melhor < 0.0f || d < melhor) {
            melhor = d;
            alvo = corpo->GetPosition().x;
        }
    }
    return alvo;
}

void AprendizadosEmCampo::CompararEVirar(PlayerProjectile& duvida, Busca& b) {
    const Vector2 onde = duvida.GetPosition();
    const int sinal = ArvoreDeBusca::Comparar(onde.x, AlvoDe(onde));
    mGalhos.push_back({b.ultimoNo, onde, sinal, 0.0f});
    b.ultimoNo = onde;
    if (auto* corpo = duvida.GetComponent<RigidBodyComponent>()) {
        corpo->SetVelocity(ArvoreDeBusca::Rumo(b.passo, sinal) * ArvoreDeBusca::kRapidez);
    }
}

void AprendizadosEmCampo::AtualizarAArvore(const float deltaTime) {
    for (Galho& g : mGalhos) g.idade += deltaTime;
    mGalhos.erase(std::remove_if(mGalhos.begin(), mGalhos.end(),
                                 [](const Galho& g) { return g.idade > ArvoreDeBusca::kVidaDoGalho; }),
                  mGalhos.end());

    ProjectileManager* gerente = mBatalha.GerenteDeProjeteis();
    if (!gerente) return;
    // O outro filho fica para depois da volta pelas Duvidas: pedi-lo no meio dela mexeria no vetor.
    struct Filho {
        Vector2 onde;
        Vector2 rumo;
    };
    std::vector<Filho> filhos;
    std::unordered_set<std::uint64_t> vivas;

    for (const auto& tiro : gerente->GetPlayerProjectiles()) {
        if (!tiro || tiro->GetState() != ActorState::Active || tiro->Murchando() || tiro->Dono() != &mAluno) continue;
        vivas.insert(tiro->Id());
        auto [it, nova] = mBuscas.try_emplace(tiro->Id());
        Busca& b = it->second;
        if (nova) {
            b.busca = ArvoreDeBusca::Busca(mNivelDaArvore, mDuvidasVistas++);
            if (!b.busca) continue;
            // A primeira comparacao e onde ela nasce: a raiz da arvore e o aluno.
            b.ultimoNo = tiro->GetPosition();
        } else {
            if (!b.busca || b.passo >= ArvoreDeBusca::kPassos) continue;
            const auto* corpo = tiro->GetComponent<RigidBodyComponent>();
            b.subida -= std::fabs(corpo ? corpo->GetVelocity().y : 0.0f) * deltaTime;
            if (b.subida > 0.0f) continue;
        }
        CompararEVirar(*tiro, b);
        const int sinal = mGalhos.back().sinal;
        if (mNivelDaArvore >= 3 && b.passo < ArvoreDeBusca::kPassosComOutroFilho && sinal != 0) {
            filhos.push_back({tiro->GetPosition(), ArvoreDeBusca::Rumo(b.passo, -sinal)});
        }
        ++b.passo;
        b.subida += ArvoreDeBusca::kAlturaDoPasso;
    }

    // As que sumiram saem da conta.
    for (auto it = mBuscas.begin(); it != mBuscas.end();) {
        it = vivas.count(it->first) ? std::next(it) : mBuscas.erase(it);
    }

    // O outro filho: uma Duvida menor, para o outro lado, que nao busca - derruba o que achar.
    for (const Filho& f : filhos) {
        if (PlayerProjectile* t = mAluno.DispararExtra(f.onde, f.rumo)) {
            t->SetScale(t->GetScale() * ArvoreDeBusca::kEscalaDoOutroFilho);
            mBuscas[t->Id()] = Busca{};
        }
    }
}

void AprendizadosEmCampo::DesenharAArvore() {
    DrawLinhasComponent& l = *mLinhas;
    for (const Galho& g : mGalhos) {
        const float vida = 1.0f - g.idade / ArvoreDeBusca::kVidaDoGalho;
        const SDL_Color linha = Cor(static_cast<Uint8>(200.0f * vida));
        const SDL_Color miolo = ComAlfa(kBranco, 0.9f * vida);
        if ((g.ate - g.de).LengthSq() > 1.0f) l.Acrescentar(g.de, g.ate, linha);
        // O no: um circulo pequeno com o '<' ou o '>' da comparacao (e o '=' de quem achou).
        Circulo(l, g.ate, 6.0f, linha, 10);
        const Vector2 c = g.ate;
        if (g.sinal == 0) {
            l.Acrescentar(c + Vector2(-3.0f, -1.5f), c + Vector2(3.0f, -1.5f), miolo);
            l.Acrescentar(c + Vector2(-3.0f, 1.5f), c + Vector2(3.0f, 1.5f), miolo);
        } else {
            const float s = static_cast<float>(g.sinal);
            l.Acrescentar(c + Vector2(-2.5f * s, -3.0f), c + Vector2(2.5f * s, 0.0f), miolo);
            l.Acrescentar(c + Vector2(2.5f * s, 0.0f), c + Vector2(-2.5f * s, 3.0f), miolo);
        }
    }
    // O galho que ainda cresce: do ultimo no ate a Duvida, so enquanto ela busca. Na folha a busca
    // acabou, e a Duvida segue sem galho.
    ProjectileManager* gerente = mBatalha.GerenteDeProjeteis();
    if (!gerente) return;
    for (const auto& tiro : gerente->GetPlayerProjectiles()) {
        if (!tiro || tiro->GetState() != ActorState::Active) continue;
        const auto it = mBuscas.find(tiro->Id());
        if (it == mBuscas.end() || !it->second.busca || it->second.passo >= ArvoreDeBusca::kPassos) continue;
        l.Acrescentar(it->second.ultimoNo, tiro->GetPosition(), Cor(200));
    }
}

// ---- O snapshot: a VM guarda um ponto; o acerto restaura ----

void AprendizadosEmCampo::AtualizarOSnapshot(const float deltaTime) {
    mEsperaDaVm = std::max(0.0f, mEsperaDaVm - deltaTime);
    if (mRestaurando >= 0.0f) {
        Restaurar(deltaTime);
        return;
    }

    // O reboot do nivel 3 abre do snapshot e apaga, com o efeito dele, os tiros que alcanca (V3).
    if (mReboot >= 0.0f) {
        mReboot += deltaTime;
        const float raio = Snapshot::kRaioDoReboot * std::min(1.0f, mReboot / kAberturaDoReboot);
        if (ProjectileManager* gerente = mBatalha.GerenteDeProjeteis()) {
            for (const auto& p : gerente->GetBossProjectiles()) {
                if (!p || p->Enfeite() || p->GetState() != ActorState::Active) continue;
                if ((p->GetPosition() - mCentroDoReboot).Length() > raio) continue;
                const Vector2 onde = p->GetPosition();
                p->Kill();
                mBatalha.Faiscar(onde, Hud::Faisca::Dissolvido);
            }
        }
        if (mReboot >= kAberturaDoReboot + 0.15f) mReboot = -1.0f;
    }

    // Sao: sem levar tiro ha um tempo, e sem tiro colado nele.
    const Vector2 c = Centro();
    bool colado = false;
    if (ProjectileManager* gerente = mBatalha.GerenteDeProjeteis()) {
        for (const auto& p : gerente->GetBossProjectiles()) {
            if (!p || p->Enfeite() || p->GetState() != ActorState::Active) continue;
            if ((p->GetPosition() - c).LengthSq() < Snapshot::kColado * Snapshot::kColado) {
                colado = true;
                break;
            }
        }
    }
    mSao = colado ? 0.0f : mSao + deltaTime;

    if (mEsperaDaVm <= 0.0f && mSao >= Snapshot::kIntervalo) {
        mSnapshot = mAluno.GetPosition();
        mCentroDoSnapshot = c;
        ++mSnapshots;
        mSao = 0.0f;
        mRastro.clear();
        mRastro.push_back(*mSnapshot);
        mPassoDoRastro = 0.0f;
    }

    // O caminho desde o snapshot: e por ele que a restauracao puxa o aluno de volta.
    if (!mSnapshot) return;
    mPassoDoRastro += deltaTime;
    if (mPassoDoRastro >= Snapshot::kPassoDoRastro) {
        mPassoDoRastro = 0.0f;
        mRastro.push_back(mAluno.GetPosition());
        // Cheio: sai o mais velho depois do proprio snapshot, que fica.
        if (static_cast<int>(mRastro.size()) > Snapshot::kPontosDoRastro) mRastro.erase(mRastro.begin() + 1);
    }
}

bool AprendizadosEmCampo::DesfazerOAcerto(const Player& aluno) {
    if (&aluno != &mAluno || mNivelDoSnapshot <= 0) return false;
    // Ja voltando: a VM esta restaurando, e o que encostar no caminho nao conta.
    if (mRestaurando >= 0.0f) return true;
    if (!mSnapshot) return false;

    mVolta.clear();
    mVolta.push_back(mAluno.GetPosition());
    for (auto it = mRastro.rbegin(); it != mRastro.rend(); ++it) mVolta.push_back(*it);
    mVolta.push_back(*mSnapshot);
    mRestaurando = 0.0f;
    // O acerto nao houve: sem o pisca de quem apanhou (Colisoes ja o ligou), so a protecao da volta
    // e um pouco depois dela.
    mAluno.DefinirInvencivel(false);
    mAluno.Proteger(Snapshot::kRestaurar + Snapshot::kGraca);
    if (auto* audio = mBatalha.GetGame()->GetAudio()) audio->PlaySound("destrancou.wav", false);
    return true;
}

void AprendizadosEmCampo::Restaurar(const float deltaTime) {
    mRestaurando += deltaTime;
    const float u = std::min(1.0f, mRestaurando / Snapshot::kRestaurar);
    // Pelo caminho que fez, de tras para frente.
    const float i = u * static_cast<float>(mVolta.size() - 1);
    const size_t a = std::min(mVolta.size() - 1, static_cast<size_t>(i));
    const size_t b = std::min(mVolta.size() - 1, a + 1);
    const float f = i - static_cast<float>(a);
    mAluno.SetPosition(mVolta[a] + (mVolta[b] - mVolta[a]) * f);
    if (auto* corpo = mAluno.GetComponent<RigidBodyComponent>()) corpo->SetVelocity(Vector2::Zero);
    if (u < 1.0f) return;

    // Chegou: o snapshot foi usado, e a VM leva um tempo para tirar outro.
    const Vector2 centro = mCentroDoSnapshot.value_or(Centro());
    mAluno.SetPosition(*mSnapshot);
    mRestaurando = -1.0f;
    mSnapshot.reset();
    mCentroDoSnapshot.reset();
    mRastro.clear();
    mVolta.clear();
    mSao = 0.0f;
    mEsperaDaVm = Snapshot::Espera(mNivelDoSnapshot);
    Carimbar("restaurado", centro + Vector2(0.0f, -48.0f), kVerde);
    if (mNivelDoSnapshot >= 3) {
        mReboot = 0.0f;
        mCentroDoReboot = centro;
    }
}

void AprendizadosEmCampo::DesenharOSnapshot() {
    DrawLinhasComponent& l = *mLinhas;
    const bool janela = mCentroDoSnapshot.has_value();
    if (janela) {
        // A janela da VM parada no campo: a moldura, a barra de titulo e o aluno em contorno dentro.
        // Restaurando, a barra de titulo e a de progresso: enche de verde, e o titulo diz quanto.
        const Vector2 c = *mCentroDoSnapshot;
        const Vector2 de = c + Vector2(-25.0f, -36.0f);
        const Vector2 ate = c + Vector2(25.0f, 26.0f);
        const bool restaurando = mRestaurando >= 0.0f;
        const float u = restaurando ? std::min(1.0f, mRestaurando / Snapshot::kRestaurar) : 0.0f;
        const SDL_Color moldura = restaurando ? kVerde : Cor(220);
        if (restaurando) {
            // O caminho de volta, por onde a VM o puxa.
            for (size_t i = 1; i < mVolta.size(); ++i) l.Acrescentar(mVolta[i - 1], mVolta[i], ComAlfa(kVerde, 0.6f));
            l.Preencher(de, Vector2(ate.x, de.y + 10.0f), ComAlfa(kVerde, 0.2f));
            l.Preencher(de, Vector2(de.x + 50.0f * u, de.y + 10.0f), ComAlfa(kVerde, 0.85f));
        } else {
            l.Preencher(de, Vector2(ate.x, de.y + 10.0f), Cor(70));
        }
        l.Preencher(Vector2(de.x, de.y + 10.0f), ate, Cor(22));
        Retangulo(l, de, ate, moldura);
        l.Acrescentar(Vector2(de.x, de.y + 10.0f), Vector2(ate.x, de.y + 10.0f), moldura);
        // O 'x' de fechar, no canto da barra.
        const Vector2 x = Vector2(ate.x - 6.0f, de.y + 5.0f);
        l.Acrescentar(x + Vector2(-2.5f, -2.5f), x + Vector2(2.5f, 2.5f), ComAlfa(kBranco, 0.8f));
        l.Acrescentar(x + Vector2(-2.5f, 2.5f), x + Vector2(2.5f, -2.5f), ComAlfa(kBranco, 0.8f));
        Contorno(l, c + Vector2(0.0f, 2.0f), restaurando ? kVerde : Cor(170));
        mTituloDaJanela->SetText(restaurando ? "restaurando... " + std::to_string(static_cast<int>(u * 100.0f)) + "%"
                                             : "aluno · snapshot " + std::to_string(mSnapshots));
        mTituloDaJanela->SetColor(ParaVector3(restaurando ? kVerde : kBranco));
        mTituloDaJanela->GetOwner()->SetPosition(c + Vector2(0.0f, kAlturaDoTitulo));
    }
    mTituloDaJanela->SetIsVisible(janela);

    // O reboot: a onda pequena em volta de onde ele chegou.
    if (mReboot >= 0.0f) {
        const float u = std::min(1.0f, mReboot / kAberturaDoReboot);
        Circulo(l, mCentroDoReboot, Snapshot::kRaioDoReboot * u, ComAlfa(kVerde, 1.0f - 0.6f * u), 24);
        Circulo(l, mCentroDoReboot, Snapshot::kRaioDoReboot * u * 0.8f, ComAlfa(kBranco, 0.5f * (1.0f - u)), 24);
    }
}

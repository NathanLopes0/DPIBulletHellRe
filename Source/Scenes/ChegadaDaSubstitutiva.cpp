//
// A Prova Substitutiva chegando no lugar da prova reprovada, na tela do semestre.
//

#include "ChegadaDaSubstitutiva.h"

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <memory>

#include <SDL_pixels.h>

#include "Scene.h"
#include "SonsDeMenu.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawCartaoComponent.h"
#include "../Components/DrawComponents/DrawFaiscasComponent.h"
#include "../Components/DrawComponents/DrawLinhasComponent.h"
#include "../Interface/Conforto.h"
#include "../Interface/Destaque.h"
#include "../Interface/SemestreAparece.h"
#include "../Interface/SubstitutivaChega.h"
#include "../Motor/AudioSystem.h"
#include "../Motor/Game.h"

namespace {
    const SDL_Color kOuro{255, 214, 90, 255};
    const SDL_Color kBranco{255, 255, 255, 255};
    const SDL_Color kDaMoldura{255, 112, 100, 255};
    const SDL_Color kDoFundo{112, 46, 50, 255};
    const SDL_Color kDaRacha{255, 226, 214, 255};

    constexpr float kForcaDoVeu = 175.0f;
    constexpr float kForcaDaColuna = 70.0f;
    constexpr float kForcaDoClarao = 90.0f;
    constexpr int kFaiscas = 14;
    constexpr int kConfetes = 34;
    constexpr float kPressaDoConfete = 1.4f;   ///< ele cabe inteiro antes de a tela clarear

    SDL_Color ComAlfa(SDL_Color cor, const float alfa) {
        cor.a = static_cast<Uint8>(alfa);
        return cor;
    }

    void Quadrado(DrawLinhasComponent* onde, const Vector2& meio, const float lado, const SDL_Color cor) {
        onde->Preencher(meio - Vector2(lado, lado) * 0.5f, meio + Vector2(lado, lado) * 0.5f, cor);
    }

    void Soltar(DrawLinhasComponent* onde, const std::vector<SemestreAparece::Pixel>& pixels) {
        for (const SemestreAparece::Pixel& p : pixels) {
            Quadrado(onde, p.onde, static_cast<float>(p.lado), p.cor == 1 ? kBranco : kOuro);
        }
    }

    void Mostrar(Actor* ator, const bool mostrar) {
        if (auto* desenho = ator->GetComponent<DrawComponent>()) desenho->SetIsVisible(mostrar);
    }
}

ChegadaDaSubstitutiva::ChegadaDaSubstitutiva(Scene& cena, const Vector2 lugar, const int largura, const int altura,
                                             Cartao velho, Cartao novo)
    : mCena(cena), mLugar(lugar), mLargura(static_cast<float>(largura)), mAltura(static_cast<float>(altura)),
      mVelho(velho.caixa), mNovo(novo.caixa), mPecasDoVelho(PecasDe(velho)), mPecasDoNovo(PecasDe(novo))
{
    const auto linhas = [&cena](const int ordem) {
        auto* desenho = cena.AddActor(std::make_unique<Actor>(&cena))->AddComponent<DrawLinhasComponent>(ordem);
        desenho->DefinirPixels(Destaque::kPixel, 0.0f);
        return desenho;
    };
    mVeu = linhas(kOrdemDoVeu);
    mCacos = linhas(kOrdemDosCacos);
    mClarao = linhas(kOrdemDoClarao);
    mOndas = cena.AddActor(std::make_unique<Actor>(&cena))
                 ->AddComponent<DrawFaiscasComponent>(largura, altura, kOuro, kFaiscas, kOrdemDosCacos);
    mOndas->GetOwner()->SetPosition(lugar);
    Desenhar();
}

std::vector<ChegadaDaSubstitutiva::Peca> ChegadaDaSubstitutiva::PecasDe(const Cartao& c) {
    std::vector<Peca> pecas;
    for (Actor* a : c.atores) pecas.push_back({a, a->GetPosition()});
    return pecas;
}

bool ChegadaDaSubstitutiva::Terminou() const { return mTempo >= SubstitutivaChega::kFim; }

bool ChegadaDaSubstitutiva::Segura() const { return mTempo < SubstitutivaChega::kPousa; }

void ChegadaDaSubstitutiva::Pular() {
    if (Terminou() || mTempo < SubstitutivaChega::kPodePular) return;
    mTempo = SubstitutivaChega::kFim;
    Terminar();
}

void ChegadaDaSubstitutiva::Atualizar(const float deltaTime) {
    if (Terminou()) return;
    const float antes = mTempo;
    mTempo += deltaTime;
    TocarOsSons(antes, mTempo);
    if (Terminou()) Terminar();
    else Desenhar();
}

void ChegadaDaSubstitutiva::TocarOsSons(const float antes, const float agora) const {
    using namespace SubstitutivaChega;
    auto* audio = mCena.GetGame()->GetAudio();
    if (!audio) return;
    const auto passou = [&](const float quando) { return antes < quando && agora >= quando; };
    for (const float racha : kRachas) {
        if (passou(racha)) audio->PlaySound("dano.wav", false);
    }
    if (passou(kQuebra)) SonsDeMenu::Carimbar(mCena.GetGame());
    if (passou(kPousa)) audio->PlaySound("powerup.wav", false);
}

void ChegadaDaSubstitutiva::Desenhar() {
    using namespace SubstitutivaChega;
    const float t = mTempo;
    const auto larguraDaTela = static_cast<float>(mCena.GetGame()->GetWindowWidth());
    const auto alturaDaTela = static_cast<float>(mCena.GetGame()->GetWindowHeight());
    mVeu->Limpar();
    mCacos->Limpar();
    mClarao->Limpar();

    mVeu->Preencher(Vector2::Zero, Vector2(larguraDaTela, alturaDaTela), {6, 8, 18, static_cast<Uint8>(kForcaDoVeu * Veu(t))});
    // A coluna de luz, mais larga embaixo do cartao e mais forte no meio dela.
    if (const float coluna = Coluna(t); coluna > 0.0f) {
        for (const float largura : {mLargura, mLargura * 0.6f}) {
            const float meia = NaGrade(largura * 0.5f * coluna);
            mVeu->Preencher(Vector2(mLugar.x - meia, 0.0f), Vector2(mLugar.x + meia, mLugar.y + mAltura / 2.0f),
                            ComAlfa(kOuro, kForcaDaColuna * coluna));
        }
    }

    // O velho: treme a cada racha, e some quando vira cacos.
    const bool inteiro = t < kQuebra;
    const Vector2 tranco(Conforto::Tremor(Tranco(t)), 0.0f);
    for (const Peca& p : mPecasDoVelho) {
        p.ator->SetPosition(p.lugar + tranco);
        Mostrar(p.ator, inteiro);
    }
    mVelho->SetFoco(1.0f, 0.0f);
    if (inteiro) {
        for (int k = 0; k < 2; ++k) {
            if (t < kRachas[k]) break;
            const std::vector<Vector2> pontos = Racha(k);
            const auto naTela = [&](const Vector2& p) {
                return mLugar + tranco + Vector2(p.x * mLargura, p.y * mAltura);
            };
            for (std::size_t i = 1; i < pontos.size(); ++i) {
                mCacos->Acrescentar(naTela(pontos[i - 1]), naTela(pontos[i]), kDaRacha);
            }
        }
    }
    for (const Caco& c : Cacos(t, mLargura, mAltura)) {
        Quadrado(mCacos, mLugar + c.onde, c.lado, c.moldura ? kDaMoldura : kDoFundo);
    }

    // O novo: desce, quica e acende.
    const float alto = AlturaDaNova(t);
    for (const Peca& p : mPecasDoNovo) {
        Mostrar(p.ator, alto >= 0.0f);
        p.ator->SetPosition(p.lugar - Vector2(0.0f, std::max(0.0f, alto)));
    }
    const float desdeOPouso = t - kPousa;
    const float clarao = Clarao(t);
    mNovo->SetFoco(1.0f, 1.0f);
    if (clarao > 0.0f) mNovo->SetClarao(true);
    Soltar(mCacos, SemestreAparece::Poeira(mLugar + Vector2(-mLargura / 2.0f, mAltura / 2.0f), desdeOPouso));
    Soltar(mCacos, SemestreAparece::Poeira(mLugar + Vector2(mLargura / 2.0f, mAltura / 2.0f), desdeOPouso));
    Soltar(mClarao, SemestreAparece::Confete(mLugar, mLargura, desdeOPouso * kPressaDoConfete, kConfetes));
    if (clarao > 0.0f) {
        mClarao->Preencher(Vector2::Zero, Vector2(larguraDaTela, alturaDaTela), ComAlfa(kBranco, Conforto::Clarao(kForcaDoClarao * clarao)));
    }
    mOndas->SetIsVisible(desdeOPouso >= 0.0f);
    mOndas->SetOndas(desdeOPouso);
    mOndas->SetTempo(t);
    mOndas->SetForca(desdeOPouso >= 0.0f ? Veu(t) : 0.0f);
}

void ChegadaDaSubstitutiva::Terminar() {
    // O cartao novo ja e o da tela: so o que era da chegada sai de cena.
    for (const Peca& p : mPecasDoNovo) {
        p.ator->SetPosition(p.lugar);
        Mostrar(p.ator, true);
    }
    for (const Peca& p : mPecasDoVelho) p.ator->SetState(ActorState::Destroy);
    for (const DrawComponent* d : std::initializer_list<const DrawComponent*>{mVeu, mCacos, mOndas, mClarao}) {
        d->GetOwner()->SetState(ActorState::Destroy);
    }
}

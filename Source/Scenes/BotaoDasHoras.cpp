//
// O botao que leva de uma tela das horas complementares a outra.
//

#include "BotaoDasHoras.h"

#include <memory>

#include "Scene.h"
#include <cmath>

#include "QuadroGamer.h"
#include "TextoDeCena.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawCartaoComponent.h"
#include "../Components/DrawComponents/DrawLinhasComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Interface/Destaque.h"

namespace {
    constexpr int kOrdem = 100;
    // O azul do botao das horas, na tela da dificuldade; com o cursor, o dourado das listas.
    const DrawCartaoComponent::Cores kParado{{110, 170, 230, 220}, {28, 46, 74, 220}};
    const DrawCartaoComponent::Cores kComCursor{{255, 214, 90, 255}, {58, 52, 34, 225}};
    const DrawCartaoComponent::Cores kDesistindo{{255, 112, 100, 255}, {74, 30, 32, 230}};
    const DrawCartaoComponent::Cores kGamer{{255, 60, 230, 255}, {44, 10, 66, 240}};
    const DrawCartaoComponent::Cores kGamerComCursor{{255, 255, 255, 255}, {96, 18, 112, 250}};
    const Vector3 kVermelho(1.0f, 0.55f, 0.5f);
}

BotaoDasHoras::BotaoDasHoras(Scene& cena, Font* fonte, const std::string& nome, const Vector2 onde, const Vector2 tamanho,
                             const int letra, const Tom tom)
    : mTom(tom), mOnde(onde), mTamanho(tamanho)
{
    const int largura = static_cast<int>(tamanho.x), altura = static_cast<int>(tamanho.y);
    auto caixa = std::make_unique<Actor>(&cena);
    caixa->SetPosition(onde);
    const bool gamer = tom == Tom::Gamer;
    mCaixa = caixa->AddComponent<DrawCartaoComponent>(largura, altura, gamer ? kGamer : kParado,
                                                 gamer ? kGamerComCursor : tom == Tom::Desistir ? kDesistindo : kComCursor, kOrdem);
    mCaixa->SetCantoneiras(false);
    cena.AddActor(std::move(caixa));
    mTexto = CriarTexto(cena, fonte, nome, onde, letra, largura - 16, altura, kOrdem + 20);
    if (!gamer) return;
    mNeon = cena.AddActor(std::make_unique<Actor>(&cena))->AddComponent<DrawLinhasComponent>(kOrdem + 10);
    mTubo = cena.AddActor(std::make_unique<Actor>(&cena))->AddComponent<DrawLinhasComponent>(kOrdem + 25);
    for (int lado = 0; lado < 2; ++lado) {
        mSombras[lado] = CriarTexto(cena, fonte, nome, onde, letra, largura - 16, altura, kOrdem + 19);
        mSombras[lado]->SetColor(lado == 0 ? QuadroGamer::kSombraVermelha : QuadroGamer::kSombraCiano);
    }
}

void BotaoDasHoras::Atualizar(const float deltaTime, const bool noCursor, const float pulso) {
    mFoco = Destaque::Andar(mFoco, noCursor, deltaTime);
    mCaixa->SetFoco(mFoco, pulso);
    mTempo += deltaTime;
    if (mTom == Tom::Gamer) {
        DesenharONeon(noCursor);
        return;
    }
    mTexto->SetColor(!noCursor ? Color::White : mTom == Tom::Desistir ? kVermelho : Color::Gold);
}

void BotaoDasHoras::Piscar(const bool aceso) { mCaixa->SetClarao(aceso); }

void BotaoDasHoras::DesenharONeon(const bool noCursor) {
    mNeon->Limpar();
    mTubo->Limpar();
    // O botao cresce com o cursor nele, e o neon vai junto.
    const Vector2 meia = mTamanho * 0.5f + Vector2(1.0f, 1.0f) * (static_cast<float>(Destaque::kCresce) * mFoco);
    const Vector2 de = mOnde - meia, ate = mOnde + meia;
    QuadroGamer::Brilho(*mNeon, de, ate, mTempo);
    QuadroGamer::Varredura(*mTubo, de, ate, mTempo);
    QuadroGamer::Fatias(*mTubo, de, ate, mTempo);
    if (noCursor) {
        QuadroGamer::Mira(*mNeon, de - Vector2(11.0f, 11.0f), ate + Vector2(11.0f, 11.0f), 15.0f);
        QuadroGamer::Faiscas(*mNeon, de, ate, mTempo * 2.0f, 12);
    }
    // O nome treme no glitch, com as sombras de cada lado.
    const bool glitch = QuadroGamer::Glitch(mTempo);
    const float treme = glitch ? std::round((QuadroGamer::Sorte(std::floor(mTempo / 0.04f)) - 0.5f) * 8.0f) : 0.0f;
    const float longe = glitch ? 5.0f : noCursor ? 2.0f : 1.5f;
    mTexto->GetOwner()->SetPosition(mOnde + Vector2(treme, 0.0f));
    mSombras[0]->GetOwner()->SetPosition(mOnde + Vector2(treme - longe, 0.0f));
    mSombras[1]->GetOwner()->SetPosition(mOnde + Vector2(treme + longe, 0.0f));
}

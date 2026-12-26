//
// O botao que leva de uma tela das horas complementares a outra.
//

#include "BotaoDasHoras.h"

#include <memory>

#include "Scene.h"
#include "TextoDeCena.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawCartaoComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Interface/Destaque.h"

namespace {
    constexpr int kOrdem = 100;
    // O azul do botao das horas, na tela da dificuldade; com o cursor, o dourado das listas.
    const DrawCartaoComponent::Cores kParado{{110, 170, 230, 220}, {28, 46, 74, 220}};
    const DrawCartaoComponent::Cores kComCursor{{255, 214, 90, 255}, {58, 52, 34, 225}};
    const DrawCartaoComponent::Cores kDesistindo{{255, 112, 100, 255}, {74, 30, 32, 230}};
    const Vector3 kVermelho(1.0f, 0.55f, 0.5f);
}

BotaoDasHoras::BotaoDasHoras(Scene& cena, Font* fonte, const std::string& nome, const Vector2 onde, const Vector2 tamanho,
                             const int letra, const Tom tom)
    : mTom(tom)
{
    const int largura = static_cast<int>(tamanho.x), altura = static_cast<int>(tamanho.y);
    auto caixa = std::make_unique<Actor>(&cena);
    caixa->SetPosition(onde);
    mCaixa = caixa->AddComponent<DrawCartaoComponent>(largura, altura, kParado,
                                                 tom == Tom::Desistir ? kDesistindo : kComCursor, kOrdem);
    mCaixa->SetCantoneiras(false);
    cena.AddActor(std::move(caixa));
    mTexto = CriarTexto(cena, fonte, nome, onde, letra, largura - 16, altura, kOrdem + 20);
}

void BotaoDasHoras::Atualizar(const float deltaTime, const bool noCursor, const float pulso) {
    mFoco = Destaque::Andar(mFoco, noCursor, deltaTime);
    mCaixa->SetFoco(mFoco, pulso);
    mTexto->SetColor(!noCursor ? Color::White : mTom == Tom::Desistir ? kVermelho : Color::Gold);
}

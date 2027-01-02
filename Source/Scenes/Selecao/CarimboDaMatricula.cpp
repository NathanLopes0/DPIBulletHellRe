//
// O carimbo de "MATRICULADE".
//

#include "CarimboDaMatricula.h"

#include <cmath>
#include <memory>

#include "../../Actors/Actor.h"
#include "../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../Interface/Carimbo.h"
#include "../../Interface/IdiomaArquivo.h"
#include "../../Motor/CaminhosArquivo.h"
#include "../../Motor/Game.h"
#include "../Scene.h"
#include "../SonsDeMenu.h"

CarimboDaMatricula::CarimboDaMatricula(Scene& cena) : mGame(cena.GetGame()) {
    auto fundo = std::make_unique<Actor>(&cena);
    mFundo = fundo->AddComponent<DrawLinhasComponent>(kOrdem);
    cena.AddActor(std::move(fundo));

    auto ator = std::make_unique<Actor>(&cena);
    ator->SetPosition(Vector2(static_cast<float>(mGame->GetWindowWidth()) / 2.0f,
                              static_cast<float>(mGame->GetWindowHeight()) / 2.0f - 20.0f));
    mDesenho = ator->AddComponent<DrawAnimatedComponent>(IdiomaArquivo::Imagem("Icons/DPIBHCarimbo.png"),
                                                         Caminhos::Asset("Icons/DPIBHCarimbo.json"), kOrdem + 1);
    mDesenho->AddAnimation("NoAr", {0});
    mDesenho->AddAnimation("Batido", {1});
    mDesenho->SetAnimation("NoAr");
    mDesenho->SetEscalaPropria(kEscala);
    mDesenho->SetIsVisible(false);
    mAtor = cena.AddActor(std::move(ator));
}

void CarimboDaMatricula::Atualizar(const float tempo) {
    mFundo->Limpar();
    mDesenho->SetIsVisible(tempo >= Carimbo::kCai);
    if (tempo < 0.0f) {
        mBateu = false;
        return;
    }
    const auto largura = static_cast<float>(mGame->GetWindowWidth());
    const auto altura = static_cast<float>(mGame->GetWindowHeight());
    mFundo->Preencher(Vector2::Zero, Vector2(largura, altura),
                      SDL_Color{6, 8, 18, static_cast<Uint8>(170.0f * Carimbo::Fundo(tempo))});
    mAtor->SetScale(Carimbo::Escala(tempo));
    mDesenho->SetAnimation(tempo < Carimbo::kBate ? "NoAr" : "Batido");
    Respingar(tempo);
    if (!mBateu && tempo >= Carimbo::kBate) {
        mBateu = true;
        SonsDeMenu::Carimbar(mGame);
    }
}

void CarimboDaMatricula::Respingar(const float tempo) {
    const float andou = Carimbo::Respingo(tempo);
    if (andou < 0.0f || andou >= 1.0f) return;
    const Vector2 meio = mAtor->GetPosition();
    // Saem da beira do carimbo, em volta dele todo, uns mais longe que os outros.
    const float meiaLargura = static_cast<float>(kLargura) * kEscala / 2.0f;
    const float meiaAltura = static_cast<float>(kAltura) * kEscala / 2.0f;
    for (int k = 0; k < kRespingos; ++k) {
        const float a = 6.2832f * static_cast<float>(k) / static_cast<float>(kRespingos);
        const float vai = 0.78f + andou * (0.16f + 0.09f * static_cast<float>(k * 7 % 5));
        const Vector2 p = meio + Vector2(std::cos(a) * meiaLargura * vai, std::sin(a) * (meiaAltura * vai + 60.0f * andou));
        const float lado = (k % 3 == 0 ? 8.0f : 4.0f) * (1.0f - 0.5f * andou);
        const auto alfa = static_cast<Uint8>(230.0f * (1.0f - andou));
        mFundo->Preencher(p - Vector2(lado, lado) * 0.5f, p + Vector2(lado, lado) * 0.5f, SDL_Color{236, 72, 76, alfa});
    }
}

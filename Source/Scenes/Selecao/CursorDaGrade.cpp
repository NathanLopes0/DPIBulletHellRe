//
// O cursor da selecao de fases.
//

#include "CursorDaGrade.h"

#include <cmath>
#include <memory>

#include "../../Actors/Actor.h"
#include "../../Actors/Buttons/StageSelectButton.h"
#include "../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../Components/DrawComponents/DrawCursorDeMenuComponent.h"
#include "../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../Interface/Confirmacao.h"
#include "../Scene.h"

CursorDaGrade::CursorDaGrade(Scene& cena) {
    auto brilho = std::make_unique<Actor>(&cena);
    mBrilho = brilho->AddComponent<DrawLinhasComponent>(kOrdemDoBrilho);
    mBrilho->DefinirPixels(kPixel, 0.0f);
    cena.AddActor(std::move(brilho));

    auto ator = std::make_unique<Actor>(&cena);
    mGarras = ator->AddComponent<DrawCursorDeMenuComponent>(DrawCursorDeMenuComponent::Forma::Garras,
                                                            static_cast<int>(2.0f * StageSelectButton::kMetade),
                                                            static_cast<int>(StageSelectButton::kMetade), kCor, kOrdem);
    mAtor = cena.AddActor(std::move(ator));
}

void CursorDaGrade::Atualizar(const float deltaTime, const StageSelectButton& botao, const bool fechada, const float escolha) {
    mTempo += deltaTime;
    const SDL_Color& cor = fechada ? kCorDaFechada : kCor;
    // O pisca dura o de sempre, mesmo quando a espera e mais comprida (o carimbo).
    const bool piscando = escolha >= 0.0f && escolha < Confirmacao::kDuracao;

    mAtor->SetPosition(botao.GetPosition());
    mGarras->SetCor(cor);
    mGarras->SetTempo(mTempo);
    mGarras->SetIsVisible(true);
    mGarras->SetEscolha(piscando ? escolha : -1.0f);
    if (auto* losango = botao.GetComponent<DrawAnimatedComponent>()) losango->SetIsVisible(!Confirmacao::ClaraoEm(escolha));
    Brilhar(botao, cor);
}

void CursorDaGrade::Esconder() {
    mGarras->SetIsVisible(false);
    mBrilho->Limpar();
}

void CursorDaGrade::Brilhar(const StageSelectButton& botao, const SDL_Color& cor) {
    mBrilho->Limpar();
    // Ao chegar ele estoura um pouco, e depois respira.
    const float forca = 0.80f + 0.20f * std::sin(mTempo * 3.2f) + 0.9f * std::exp(-mTempo * 7.0f);
    const Vector2 meio = botao.GetPosition();
    for (int k = 1; k <= kCamadas; ++k) {
        const float fora = kEntreCamadas * static_cast<float>(k);
        const float w = StageSelectButton::kMetade + 2.0f * fora, h = StageSelectButton::kMetade / 2.0f + fora;
        const auto alfa = static_cast<Uint8>(std::fmin(255.0f, kAlfaDaCamada * forca));
        const SDL_Color camada{cor.r, cor.g, cor.b, alfa};
        const Vector2 esquerda = meio - Vector2(w, 0.0f), direita = meio + Vector2(w, 0.0f);
        mBrilho->Triangulo(esquerda, meio - Vector2(0.0f, h), direita, camada);
        mBrilho->Triangulo(esquerda, meio + Vector2(0.0f, h), direita, camada);
    }
}

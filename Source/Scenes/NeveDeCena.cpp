//
// A neve de dezembro nas telas de menu.
//

#include "NeveDeCena.h"

#include <algorithm>
#include <cmath>
#include <memory>

#include <SDL.h>

#include "Scene.h"
#include "../Motor/Game.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawLinhasComponent.h"

namespace {
    /// Na simulacao, a mesma neve toda vez, para as fotos se repetirem; no jogo, uma nova a cada visita.
    std::uint32_t Semente(const Game& game) {
        return game.ConfiguracaoDaSimulacao().Ativa() ? 2512u : SDL_GetTicks() ^ 0x2512u;
    }
}

NeveDeCena::NeveDeCena(Scene& cena, const int ordem)
    : mNeve(static_cast<float>(cena.GetGame()->GetWindowWidth()), static_cast<float>(cena.GetGame()->GetWindowHeight()),
            Natal::FlocosPara(static_cast<float>(cena.GetGame()->GetWindowWidth()),
                              static_cast<float>(cena.GetGame()->GetWindowHeight())),
            Semente(*cena.GetGame())) {
    auto ator = std::make_unique<Actor>(&cena);
    mDesenho = ator->AddComponent<DrawLinhasComponent>(ordem);
    cena.AddActor(std::move(ator));
    Desenhar();
}

void NeveDeCena::Atualizar(const float deltaTime) {
    mNeve.Atualizar(deltaTime);
    Desenhar();
}

void NeveDeCena::Desenhar() {
    if (!mDesenho) return;
    mDesenho->Limpar();
    for (const Natal::Neve::Floco& f : mNeve.Flocos()) {
        // Quadrados inteiros, como o resto da pixel art.
        const float lado = std::round(f.lado);
        const float x = std::round(f.X());
        const float y = std::round(f.y);
        mDesenho->Preencher(Vector2(x, y), Vector2(x + lado, y + lado),
                            SDL_Color{255, 255, 255, static_cast<Uint8>(std::clamp(f.luz, 0.0f, 255.0f))});
    }
}

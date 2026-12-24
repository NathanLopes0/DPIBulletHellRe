//
// O texto e a caixa de tela que as cenas compartilham.
//

#include "TextoDeCena.h"

#include <memory>

#include "Scene.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawCaixaComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Interface/Hud.h"

DrawTextComponent* CriarTexto(Scene& cena, Font* fonte, const std::string& texto, const Vector2& onde,
                              const int tamanho, const int largura, const int altura, const int ordem) {
    auto ator = std::make_unique<Actor>(&cena);
    ator->SetPosition(onde);
    auto* dc = ator->AddComponent<DrawTextComponent>(texto.empty() ? " " : texto, fonte,
                                                     largura, altura, tamanho, ordem);
    dc->SetLarguraDeQuebra(static_cast<unsigned>(largura));
    dc->SetAjustarAoTexto(true);
    cena.AddActor(std::move(ator));
    return dc;
}

Vector3 CorDoTextoDoAluno(const std::size_t quem) {
    const Hud::Rgb c = Hud::CorDoAluno(quem);
    return Vector3(static_cast<float>(c.r) / 255.0f, static_cast<float>(c.g) / 255.0f, static_cast<float>(c.b) / 255.0f);
}

void EscreverTexto(Actor* ator, const std::string& texto, const Vector3& cor) {
    if (!ator) return;
    if (auto* dc = ator->GetComponent<DrawTextComponent>()) {
        dc->SetText(texto.empty() ? std::string(" ") : texto);
        dc->SetColor(cor);
    }
}

DrawCaixaComponent* CriarCaixa(Scene& cena, const Vector2& onde, const float largura, const float altura,
                               const SDL_Color& moldura, const SDL_Color& fundo, const int espessura, const int ordem) {
    auto ator = std::make_unique<Actor>(&cena);
    ator->SetPosition(onde);
    auto* caixa = ator->AddComponent<DrawCaixaComponent>(static_cast<int>(largura), static_cast<int>(altura), moldura,
                                                         fundo, espessura, ordem);
    cena.AddActor(std::move(ator));
    return caixa;
}

void MostrarAtores(const std::vector<Actor*>& atores, const bool mostrar) {
    for (const Actor* a : atores) {
        if (auto* dc = a ? a->GetComponent<DrawComponent>() : nullptr) dc->SetIsVisible(mostrar);
    }
}

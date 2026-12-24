//
// O alto das duas telas em que se gastam as horas complementares.
//

#include "AbasDasHoras.h"

#include <memory>

#include "Scene.h"
#include "TextoDeCena.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawCartaoComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Motor/Game.h"

namespace {
    constexpr float kTituloEm = 48.0f;
    constexpr float kFraseEm = 92.0f;
    constexpr int kLarguraDaAba = 212;
    constexpr int kAlturaDaAba = 44;
    /// Do meio da aba a borda da tela (px).
    constexpr float kMargemDaAba = 156.0f;
    const DrawCartaoComponent::Cores kApagada{{235, 235, 235, 70}, {34, 38, 48, 190}};
    const DrawCartaoComponent::Cores kAcesa{{255, 214, 90, 255}, {58, 52, 34, 225}};
    const Vector3 kTextoApagado(0.62f, 0.64f, 0.7f);
}

void CriarAbasDasHoras(Scene& cena, Font* fonte, const bool nosCosmeticos, const std::string& frase, const int ordem) {
    const auto largura = static_cast<float>(cena.GetGame()->GetWindowWidth());
    CriarTexto(cena, fonte, "HORAS COMPLEMENTARES", Vector2(largura / 2.0f, kTituloEm), 42, 600, 52, ordem);
    if (!frase.empty()) {
        CriarTexto(cena, fonte, frase, Vector2(largura / 2.0f, kFraseEm), 20, 1100, 28, ordem)->SetColor(Color::LightBlue);
    }

    const auto aba = [&](const char* nome, const float x, const bool aberta) {
        auto caixa = std::make_unique<Actor>(&cena);
        caixa->SetPosition(Vector2(x, kTituloEm));
        const auto& cores = aberta ? kAcesa : kApagada;
        caixa->AddComponent<DrawCartaoComponent>(kLarguraDaAba, kAlturaDaAba, cores, cores, ordem - 1);
        cena.AddActor(std::move(caixa));
        CriarTexto(cena, fonte, nome, Vector2(x, kTituloEm), 21, kLarguraDaAba - 20, kAlturaDaAba, ordem)
            ->SetColor(aberta ? Color::Gold : kTextoApagado);
    };
    aba("MELHORIAS", kMargemDaAba, !nosCosmeticos);
    aba("COSMÉTICOS", largura - kMargemDaAba, nosCosmeticos);
}

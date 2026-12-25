//
// O texto e a caixa de tela que as cenas compartilham.
//

#include "TextoDeCena.h"

#include <memory>
#include <utility>

#include "Scene.h"
#include "../Actors/Actor.h"
#include "../Components/DrawComponents/DrawCaixaComponent.h"
#include "../Components/DrawComponents/DrawTextComponent.h"
#include "../Components/DrawComponents/DrawRodapeComponent.h"
#include "../Interface/Hud.h"
#include "../Interface/Rodape.h"
#include "../Motor/Game.h"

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

namespace {
    /// O rodape centrado em 'onde', com ou sem a faixa.
    DrawRodapeComponent* RodapeEm(Scene& cena, Font* fonte, std::vector<Painel::Acao> acoes, const Vector2& onde,
                                  const int largura, const bool naFaixa, const int letra, const int ordem) {
        auto ator = std::make_unique<Actor>(&cena);
        ator->SetPosition(onde);
        auto* rodape = ator->AddComponent<DrawRodapeComponent>(fonte, cena.GetGame()->JeitoDoRodape(), largura, naFaixa, letra, ordem);
        rodape->SetAcoes(std::move(acoes));
        cena.AddActor(std::move(ator));
        return rodape;
    }
}

DrawRodapeComponent* CriarRodapeDaPlaca(Scene& cena, Font* fonte, std::vector<Painel::Acao> acoes, const Vector2& pe,
                                        const int largura, const int moldura, const int ordem) {
    const Vector2 meio = pe - Vector2(0.0f, static_cast<float>(moldura + Rodape::kAltura / 2));
    return RodapeEm(cena, fonte, std::move(acoes), meio, largura - 2 * moldura, true, Rodape::kLetra, ordem);
}

DrawRodapeComponent* CriarRodape(Scene& cena, Font* fonte, std::vector<Painel::Acao> acoes, const int ordem) {
    const Game* jogo = cena.GetGame();
    const Vector2 pe(static_cast<float>(jogo->GetWindowWidth()) / 2.0f, static_cast<float>(jogo->GetWindowHeight()));
    return CriarRodapeDaPlaca(cena, fonte, std::move(acoes), pe, jogo->GetWindowWidth(), 0, ordem);
}

DrawRodapeComponent* CriarRodapeDoAluno(Scene& cena, Font* fonte, const std::size_t quem, std::vector<Painel::Acao> acoes,
                                        const int ordem) {
    const Game* jogo = cena.GetGame();
    const int metade = jogo->GetWindowWidth() / 2;
    const Vector2 pe(static_cast<float>(metade) * (static_cast<float>(quem) + 0.5f), static_cast<float>(jogo->GetWindowHeight()));
    auto* rodape = CriarRodapeDaPlaca(cena, fonte, std::move(acoes), pe, metade, 0, ordem);
    const Hud::Rgb c = Hud::CorDoAluno(quem);
    rodape->SetDono("J" + std::to_string(quem + 1), SDL_Color{c.r, c.g, c.b, 255});
    return rodape;
}

DrawRodapeComponent* CriarDica(Scene& cena, Font* fonte, std::vector<Painel::Acao> acoes, const Vector2& onde, const int letra,
                               const int largura, const int ordem) {
    return RodapeEm(cena, fonte, std::move(acoes), onde, largura, false, letra, ordem);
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

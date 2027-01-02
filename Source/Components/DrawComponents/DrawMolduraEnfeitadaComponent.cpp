//
// A moldura dos cosmeticos.
//

#include "DrawMolduraEnfeitadaComponent.h"

#include <algorithm>
#include <cmath>

#include "Recortando.h"
#include "../../Actors/Actor.h"
#include "../../Interface/Destaque.h"
#include "../../Interface/EnfeitesDaTela.h"
#include "../../Motor/Daltonizar.h"
#include "../../Motor/Game.h"
#include "../../Scenes/Scene.h"

using namespace EnfeitesDaTela;

namespace {
    /// Mais apagada que os tiros e que o aluno: ela fica no canto do olho de quem desvia.
    constexpr Uint8 kLuz = 200;
}

DrawMolduraEnfeitadaComponent::DrawMolduraEnfeitadaComponent(Actor* owner, const int drawOrder)
    : DrawComponent(owner, drawOrder) {}

void DrawMolduraEnfeitadaComponent::Update(const float deltaTime) { mTempo += deltaTime; }

void DrawMolduraEnfeitadaComponent::Draw(SDL_Renderer* renderer) {
    if (!IsVisible()) return;
    constexpr int alturaDoRodape = kAlturaDoRodape * kEscala;
    if (mVitrine) {
        const auto& [c, colunas] = *mVitrine;
        const Recortando recorte(renderer, c);
        const int linhas = (c.h + kEscala - 1) / kEscala, largura = colunas * kEscala;
        const int de = AlturaDaVitrine(mTempo, linhas);
        DesenharLado(renderer, 0, {kLado - colunas, de, colunas, linhas}, static_cast<float>(c.x), static_cast<float>(c.y));
        DesenharLado(renderer, 1, {0, de, colunas, linhas}, static_cast<float>(c.x + c.w - largura), static_cast<float>(c.y));
        DesenharRodape(renderer, {c.x + largura, c.y + (kAlturaDoLado - de) * kEscala - alturaDoRodape, c.w - 2 * largura, alturaDoRodape});
        return;
    }
    // O tamanho do jogo, e nao o logico do SDL, que e zero quando a tela inteira vai para uma textura (a tela inclinada).
    const Game* jogo = mOwner->GetScene()->GetGame();
    const int w = jogo->GetWindowWidth(), h = jogo->GetWindowHeight();
    if (w <= 0 || h <= 0) return;
    constexpr int trilho = kTrilho * kEscala;
    DesenharLado(renderer, 0, {kFora, 0, kTrilho, kAlturaDoLado}, 0.0f, 0.0f);
    DesenharLado(renderer, 1, {0, 0, kTrilho, kAlturaDoLado}, static_cast<float>(w - trilho), 0.0f);
    DesenharRodape(renderer, {trilho, h - alturaDoRodape, w - 2 * trilho, alturaDoRodape});
    DesenharForaDoJogo(renderer, w, h);
}

void DrawMolduraEnfeitadaComponent::DesenharLado(SDL_Renderer* r, const std::size_t qual, const SDL_Rect& pedaco, const float x,
                                                 const float y, const float luz) const {
    const Lado& lado = mLados[qual];
    if (!lado.textura) return;
    const int quadro = lado.quadros > 1 ? Destaque::QuadroEm(mTempo, lado.porSegundo, lado.quadros) : 0;
    const SDL_Rect src{quadro * kLarguraDaMoldura + (qual == 0 ? 0 : kLado) + pedaco.x, pedaco.y, pedaco.w, pedaco.h};
    const SDL_FRect destino{x, y, static_cast<float>(pedaco.w * kEscala), static_cast<float>(pedaco.h * kEscala)};
    // A textura e do cache, e outro desenho pode te-la deixado de outra cor.
    const auto brilho = static_cast<Uint8>(static_cast<float>(kLuz) * std::clamp(luz, 0.0f, 1.0f));
    Daltonizar::Tinto(lado.textura, brilho, brilho, brilho);
    SDL_RenderCopyF(r, lado.textura, &src, &destino);
}

void DrawMolduraEnfeitadaComponent::DesenharRodape(SDL_Renderer* r, const SDL_Rect& faixa) const {
    const int meio = faixa.x + faixa.w / 2;
    // Os dois lados iguais saem de uma vez: em tela cheia, o corte no meio deixaria um risco.
    const bool inteiro = mLados[0].rodape == mLados[1].rodape;
    for (std::size_t qual = 0; qual < (inteiro ? 1 : mLados.size()); ++qual) {
        SDL_Texture* textura = mLados[qual].rodape;
        int w = 0;
        if (!textura || SDL_QueryTexture(textura, nullptr, nullptr, &w, nullptr) != 0 || w <= 0) continue;
        Daltonizar::Tinto(textura, kLuz, kLuz, kLuz);
        const Recortando recorte(r, inteiro     ? faixa
                                    : qual == 0 ? SDL_Rect{faixa.x, faixa.y, meio - faixa.x, faixa.h}
                                                : SDL_Rect{meio, faixa.y, faixa.x + faixa.w - meio, faixa.h});
        for (int x = faixa.x; x < faixa.x + faixa.w; x += w * kEscala) {
            const SDL_Rect destino{x, faixa.y, w * kEscala, faixa.h};
            SDL_RenderCopy(r, textura, nullptr, &destino);
        }
    }
}

void DrawMolduraEnfeitadaComponent::DesenharForaDoJogo(SDL_Renderer* r, const int w, const int h) const {
    if (mLuzDeFora <= 0.0f) return;
    int larguraReal = 0, alturaReal = 0;
    if (SDL_GetRenderTarget(r) || SDL_GetRendererOutputSize(r, &larguraReal, &alturaReal) != 0) return;
    const float sobra = SobraDoLado(larguraReal, alturaReal, w, h);
    const int colunas = std::min(kFora, static_cast<int>(std::ceil(sobra / static_cast<float>(kEscala))));
    if (colunas <= 0) return;
    // Sem a janela do jogo, as coordenadas comecam no canto do monitor. O tamanho logico a poe de volta.
    // Com a tela tremendo (Scene::TremorDaTela), a janela estava deslocada, e volta deslocada.
    SDL_Rect antes, depois;
    SDL_RenderGetViewport(r, &antes);
    SDL_RenderSetViewport(r, nullptr);
    DesenharLado(r, 0, {kFora - colunas, 0, colunas, kAlturaDoLado}, sobra - static_cast<float>(colunas * kEscala), 0.0f, mLuzDeFora);
    DesenharLado(r, 1, {kTrilho, 0, colunas, kAlturaDoLado}, sobra + static_cast<float>(w), 0.0f, mLuzDeFora);
    SDL_RenderSetLogicalSize(r, w, h);
    SDL_RenderGetViewport(r, &depois);
    if (antes.x != depois.x || antes.y != depois.y) SDL_RenderSetViewport(r, &antes);
}

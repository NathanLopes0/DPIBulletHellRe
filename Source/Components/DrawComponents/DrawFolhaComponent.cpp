//
// Um pedaco da cena levado a tela como uma folha so.
//

#include "DrawFolhaComponent.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "../../Actors/Actor.h"
#include "../../Interface/Transicao.h"
#include "../../Motor/EscalaDaTela.h"
#include "../../Motor/Game.h"
#include "../../Scenes/Scene.h"

namespace {
    /// O lado dos blocos em que a folha se desfaz (px).
    constexpr int kLadoDoBloco = 20;

    int Px(const float x) { return static_cast<int>(std::lround(x)); }
}

DrawFolhaComponent::Textura::~Textura() {
    if (mTextura) SDL_DestroyTexture(mTextura);
}

SDL_Texture* DrawFolhaComponent::Textura::Para(SDL_Renderer* renderer, const int largura, const int altura,
                                               const float escala) {
    const int w = Px(static_cast<float>(largura) * escala);
    const int h = Px(static_cast<float>(altura) * escala);
    if (mTextura && w == mLargura && h == mAltura) return mTextura;
    if (mTextura) SDL_DestroyTexture(mTextura);
    mTextura = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, w, h);
    mLargura = w;
    mAltura = h;
    if (!mTextura) return nullptr;
    SDL_SetTextureScaleMode(mTextura, SDL_ScaleModeLinear);
    return mTextura;
}

DrawFolhaComponent::DrawFolhaComponent(Actor* owner, const SDL_FRect& area, std::shared_ptr<Textura> textura,
                                       const int drawOrder)
    : DrawComponent(owner, drawOrder), mArea(area), mTextura(std::move(textura))
{
}

void DrawFolhaComponent::Draw(SDL_Renderer* renderer) {

    mAberta = nullptr;
    if (!mPose || !mTextura || !SDL_RenderTargetSupported(renderer)) return;

    // A folha tem a resolucao da tela: os textos saem nela do tamanho em que ja estavam desenhados.
    mEscala = EscalaDaTela(renderer);
    const Game* jogo = mOwner->GetScene()->GetGame();
    SDL_Texture* textura = mTextura->Para(renderer, jogo->GetWindowWidth(), jogo->GetWindowHeight(), mEscala);
    if (!textura) return;

    mAntes = SDL_GetRenderTarget(renderer);
    if (SDL_SetRenderTarget(renderer, textura) != 0) return;
    SDL_RenderSetScale(renderer, mEscala, mEscala);
    // So o pedaco desta folha e limpo: o resto da textura nao vai para a tela.
    SDL_BlendMode mistura = SDL_BLENDMODE_NONE;
    SDL_GetRenderDrawBlendMode(renderer, &mistura);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
    SDL_RenderFillRectF(renderer, &mArea);
    SDL_SetRenderDrawBlendMode(renderer, mistura);
    mAberta = textura;
}

void DrawFolhaComponent::Fechar(SDL_Renderer* renderer) {

    if (!mAberta) return;
    SDL_Texture* textura = mAberta;
    mAberta = nullptr;
    SDL_SetRenderTarget(renderer, mAntes);

    const Pose& pose = *mPose;
    if (pose.opacidade <= 0.0f || pose.desfeita >= 1.0f || pose.escalaX <= 0.0f || pose.escalaY <= 0.0f) return;

    // O que foi desenhado sobre o transparente ja saiu multiplicado pela opacidade dele: a mistura com
    // a tela nao multiplica de novo. Quem nao sabe esta mistura usa a comum.
    const auto alfa = static_cast<Uint8>(std::clamp(255.0f * pose.opacidade, 0.0f, 255.0f));
    const SDL_BlendMode jaMultiplicado = SDL_ComposeCustomBlendMode(
        SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD,
        SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD);
    if (SDL_SetTextureBlendMode(textura, jaMultiplicado) == 0) {
        SDL_SetTextureColorMod(textura, alfa, alfa, alfa);
    } else {
        SDL_SetTextureBlendMode(textura, SDL_BLENDMODE_BLEND);
        SDL_SetTextureColorMod(textura, 255, 255, 255);
    }
    SDL_SetTextureAlphaMod(textura, alfa);

    const auto naTextura = [this](const float x, const float y, const float w, const float h) {
        return SDL_Rect{Px((mArea.x + x) * mEscala), Px((mArea.y + y) * mEscala), Px(w * mEscala), Px(h * mEscala)};
    };
    const float w = mArea.w * pose.escalaX;
    const float h = mArea.h * pose.escalaY;
    const float esquerda = pose.centro.x - w / 2.0f;
    const float topo = pose.centro.y - h / 2.0f;
    if (pose.desfeita <= 0.0f) {
        const SDL_Rect de = naTextura(0.0f, 0.0f, mArea.w, mArea.h);
        const SDL_FRect para{esquerda, topo, w, h};
        SDL_RenderCopyExF(renderer, textura, &de, &para, static_cast<double>(pose.angulo), nullptr, SDL_FLIP_NONE);
        return;
    }
    // Desfazendo: so os blocos que ainda nao sumiram, na ordem da troca de telas.
    const int colunas = (Px(mArea.w) + kLadoDoBloco - 1) / kLadoDoBloco;
    const int linhas = (Px(mArea.h) + kLadoDoBloco - 1) / kLadoDoBloco;
    constexpr auto kLado = static_cast<float>(kLadoDoBloco);
    for (int l = 0; l < linhas; ++l) {
        for (int c = 0; c < colunas; ++c) {
            if (Transicao::Coberto(c, l, colunas, linhas, pose.desfeita)) continue;
            const float x = static_cast<float>(c) * kLado;
            const float y = static_cast<float>(l) * kLado;
            const float lw = std::min(kLado, mArea.w - x);
            const float lh = std::min(kLado, mArea.h - y);
            const SDL_Rect de = naTextura(x, y, lw, lh);
            const SDL_FRect para{esquerda + x * pose.escalaX, topo + y * pose.escalaY, lw * pose.escalaX,
                                 lh * pose.escalaY};
            SDL_RenderCopyF(renderer, textura, &de, &para);
        }
    }
}

DrawFimDaFolhaComponent::DrawFimDaFolhaComponent(Actor* owner, DrawFolhaComponent* folha, const int drawOrder)
    : DrawComponent(owner, drawOrder), mFolha(folha)
{
}

void DrawFimDaFolhaComponent::Draw(SDL_Renderer* renderer) {
    if (mFolha) mFolha->Fechar(renderer);
}

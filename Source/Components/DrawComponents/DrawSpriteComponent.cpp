//
// Created by nslop on 16/04/2024.
//

#include "DrawSpriteComponent.h"

#include <cmath>

#include "../../Motor/Daltonizar.h"
#include "../../Scenes/Scene.h"
#include "../../Actors/Actor.h"
#include "../../Motor/Game.h"
#include "../../Motor/CaminhosArquivo.h"
#include "../../Regras/NatalArquivo.h"

// Construtor quando você quer especificar o tamanho da imagem.
DrawSpriteComponent::DrawSpriteComponent(class Actor *owner, const std::string &texturePath, const int width, const int height, const int drawOrder)
        : DrawComponent(owner, drawOrder),
        mWidth(width),
        mHeight(height)
{
    mSpriteSheetSurface = GetScene()->GetGame()->LoadTexture(texturePath);
    PrepararGorro(texturePath);
}

// Construtor quando você quer usar o tamanho original da imagem.
DrawSpriteComponent::DrawSpriteComponent(Actor *owner, const std::string &texturePath, int drawOrder)
    : DrawComponent(owner, drawOrder),
    mWidth(0),
    mHeight(0)
{
    mSpriteSheetSurface = GetScene()->GetGame()->LoadTexture(texturePath);
    if (mSpriteSheetSurface) {
        SDL_QueryTexture(mSpriteSheetSurface, nullptr, nullptr, &mWidth, &mHeight);
    }
    PrepararGorro(texturePath);
}

void DrawSpriteComponent::Draw(SDL_Renderer *renderer)
{
    if (!mIsVisible || !mSpriteSheetSurface) return;

    const float scale = mOwner->GetScale() * mEscalaPropria;

    int scaledWidth = static_cast<int>(mWidth * scale);
    int scaledHeight = static_cast<int>(mHeight * scale);

    SDL_Rect srcrect = {0,0,mWidth, mHeight};
    int posx = static_cast<int>(GetOwner()->GetPosition().x - scaledWidth / 2.0f);
    int posy = static_cast<int>(GetOwner()->GetPosition().y - scaledHeight / 2.0f);

    SDL_Rect dstrect = {posx, posy, scaledWidth, scaledHeight};

    auto flipflag = SDL_RendererFlip::SDL_FLIP_NONE;

    if(GetOwner()->GetRotation() == Math::Pi)
        flipflag = SDL_RendererFlip::SDL_FLIP_HORIZONTAL;

    ApplyColorMod();

    SDL_RenderCopyEx(renderer, mSpriteSheetSurface, &srcrect, &dstrect,
                     0.0, nullptr, flipflag);

    const SDL_FRect destino = {static_cast<float>(posx), static_cast<float>(posy),
                               static_cast<float>(scaledWidth), static_cast<float>(scaledHeight)};
    DesenharGorro(renderer, srcrect, destino, 0.0, flipflag == SDL_FLIP_HORIZONTAL);
}

void DrawSpriteComponent::DefinirGorro(const Natal::Gorro& gorro, const Natal::Chapeu& chapeu) {
    mGorroDefinido = gorro;
    VestirGorro(chapeu.arte, chapeu);
}

void DrawSpriteComponent::DefinirGorro(const Natal::Gorro& gorro, const std::string& arte) {
    mGorroDefinido = gorro;
    VestirGorro(arte, Natal::kGorro);
}

void DrawSpriteComponent::VestirGorro(const std::string& arte, const Natal::Chapeu& medidas) {
    mMedidasDoGorro = medidas;
    if (arte == mArteDoGorro) return;
    mArteDoGorro = arte;
    mTexturaDoGorro = nullptr;
}

void DrawSpriteComponent::PrepararGorro(const std::string& caminho) {
    mFolhaDoGorro.clear();
    mQuadroDoGorro = SDL_Rect{-1, -1, 0, 0};
    mGorroDoQuadro.reset();
    const Natal::Chapeu* chapeu = GetScene()->GetGame()->ChapeuDaFesta();
    if (!chapeu || !Natal::FolhaDeProfessor(caminho)) return;
    mFolhaDoGorro = caminho;
    VestirGorro(chapeu->arte, *chapeu);
}

void DrawSpriteComponent::DesenharGorro(SDL_Renderer* renderer, const SDL_Rect& quadro, const SDL_FRect& destino,
                                        const double angulo, const bool espelhado) {
    if (mFolhaDoGorro.empty() && !mGorroDefinido) return;

    std::optional<Natal::Gorro> gorro = mGorroDefinido;
    if (!gorro) {
        // O quadro mudou: pergunta onde fica a cabeca nele (lido uma vez por quadro, NatalArquivo).
        if (quadro.x != mQuadroDoGorro.x || quadro.y != mQuadroDoGorro.y || quadro.w != mQuadroDoGorro.w ||
            quadro.h != mQuadroDoGorro.h) {
            mQuadroDoGorro = quadro;
            mGorroDoQuadro = NatalArquivo::DoProfessor(mFolhaDoGorro, quadro.x, quadro.y, quadro.w, quadro.h);
        }
        gorro = mGorroDoQuadro;
    }
    if (!gorro) return;

    if (!mTexturaDoGorro) mTexturaDoGorro = GetScene()->GetGame()->LoadTexture(Caminhos::Asset(mArteDoGorro));
    if (!mTexturaDoGorro) return;
    int largura = 0, altura = 0;
    SDL_QueryTexture(mTexturaDoGorro, nullptr, nullptr, &largura, &altura);

    Natal::Desenho desenho;
    // A conta do gorro e em pixels inteiros; a fracao do desenho volta depois, e os dois andam juntos.
    desenho.x = std::floor(destino.x);
    desenho.y = std::floor(destino.y);
    desenho.w = destino.w;
    desenho.h = destino.h;
    desenho.larguraDoQuadro = static_cast<float>(quadro.w);
    desenho.angulo = angulo;
    desenho.espelhado = espelhado;
    const Natal::NaTelaDoGorro r = Natal::NaTela(*gorro, desenho, largura, altura, mMedidasDoGorro);

    // O gorro segue a cor e a transparencia do desenho: o professor congelado, sumindo ou piscando.
    Uint8 alfa = 255;
    if (mSpriteSheetSurface) SDL_GetTextureAlphaMod(mSpriteSheetSurface, &alfa);
    Daltonizar::Tinto(mTexturaDoGorro, mColorR, mColorG, mColorB);
    SDL_SetTextureAlphaMod(mTexturaDoGorro, static_cast<Uint8>(static_cast<float>(alfa) * mLuzDoGorro));

    const SDL_FRect onde{static_cast<float>(r.x) + destino.x - desenho.x, static_cast<float>(r.y) + destino.y - desenho.y,
                         static_cast<float>(r.w), static_cast<float>(r.h)};
    const SDL_FPoint pivo{static_cast<float>(r.pivoX), static_cast<float>(r.pivoY)};
    SDL_RenderCopyExF(renderer, mTexturaDoGorro, nullptr, &onde, r.angulo, &pivo, SDL_FLIP_NONE);
}

void DrawSpriteComponent::SetColor(Uint8 red, Uint8 green, Uint8 blue) {
    mColorR = red;
    mColorG = green;
    mColorB = blue;
}

void DrawSpriteComponent::ApplyColorMod() const {
    if (mSpriteSheetSurface) {
        Daltonizar::Tinto(mSpriteSheetSurface, mColorR, mColorG, mColorB);
    }
}


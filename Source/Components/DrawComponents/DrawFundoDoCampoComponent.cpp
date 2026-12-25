//
// O fundo do campo da batalha.
//

#include "DrawFundoDoCampoComponent.h"
#include "FundoDaMateria.h"

#include <cmath>
#include <cstdint>
#include <vector>
#include <SDL.h>

#include "../../Interface/FundoDoCampo.h"
#include "../../Motor/EscalaDaTela.h"

namespace {
    SDL_Texture* Textura(SDL_Renderer* renderer, const std::vector<std::uint32_t>& pixels, const int largura,
                         const int altura, const bool transparente) {
        if (pixels.empty()) return nullptr;
        SDL_Texture* t = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, largura, altura);
        if (!t) {
            SDL_Log("FUNDO: nao consegui criar a textura do fundo (%dx%d): %s", largura, altura, SDL_GetError());
            return nullptr;
        }
        SDL_UpdateTexture(t, nullptr, pixels.data(), largura * static_cast<int>(sizeof(std::uint32_t)));
        if (transparente) SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
        return t;
    }
}

DrawFundoDoCampoComponent::DrawFundoDoCampoComponent(Actor* owner, const SDL_FRect campo, const int drawOrder)
    : DrawComponent(owner, drawOrder),
      mCampo(campo)
{
}

DrawFundoDoCampoComponent::~DrawFundoDoCampoComponent() {
    Soltar();
}

void DrawFundoDoCampoComponent::Soltar() {
    if (mTextura) SDL_DestroyTexture(mTextura);
    if (mSemGrade) SDL_DestroyTexture(mSemGrade);
    if (mGrade) SDL_DestroyTexture(mGrade);
    mTextura = mSemGrade = mGrade = nullptr;
}

void DrawFundoDoCampoComponent::Draw(SDL_Renderer* renderer) {
    if (!IsVisible()) return;

    const float escala = EscalaDaTela(renderer);
    if (FundoDaMateria::Desenhar(renderer, mCampo, escala)) return;
    const int largura = static_cast<int>(std::lround(mCampo.w * escala));
    const int altura = static_cast<int>(std::lround(mCampo.h * escala));
    if (std::fabs(escala - mEscala) > 0.001f) {
        Soltar();
        mEscala = escala;
    }

    // Parado, o fundo de sempre: uma textura so.
    if (mDeslocamento.x == 0.0f && mDeslocamento.y == 0.0f) {
        if (!mTextura) mTextura = Textura(renderer, FundoDoCampo::Pintar(largura, altura, escala), largura, altura, false);
        if (mTextura) SDL_RenderCopyF(renderer, mTextura, nullptr, &mCampo);
        return;
    }

    // Andando: o degrade fica, e a grade - maior que o campo um periodo - mostra o pedaco em que a
    // camera esta.
    const int periodo = static_cast<int>(std::lround(FundoDoCampo::kPeriodo * escala));
    if (!mSemGrade) mSemGrade = Textura(renderer, FundoDoCampo::PintarSemGrade(largura, altura, escala), largura, altura, false);
    if (!mGrade) mGrade = Textura(renderer, FundoDoCampo::PintarAGrade(largura + periodo, altura + periodo, escala),
                                  largura + periodo, altura + periodo, true);
    if (mSemGrade) SDL_RenderCopyF(renderer, mSemGrade, nullptr, &mCampo);
    if (!mGrade) return;
    const SDL_Rect de{static_cast<int>(std::lround(FundoDoCampo::RestoDoPeriodo(mDeslocamento.x) * escala)) % std::max(1, periodo),
                      static_cast<int>(std::lround(FundoDoCampo::RestoDoPeriodo(mDeslocamento.y) * escala)) % std::max(1, periodo),
                      largura, altura};
    SDL_RenderCopyF(renderer, mGrade, &de, &mCampo);
}

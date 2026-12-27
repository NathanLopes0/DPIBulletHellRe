//
// O fundo do campo da batalha.
//

#include "DrawFundoDoCampoComponent.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>
#include <SDL.h>

#include "CenasDoFundo.h"
#include "PincelDoFundo.h"
#include "../../Interface/FundoDoCampo.h"
#include "../../Motor/Daltonizar.h"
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

DrawFundoDoCampoComponent::DrawFundoDoCampoComponent(Actor* owner, const SDL_FRect campo, const CenasDoFundo::Cena* cena,
                                                     const int drawOrder)
    : DrawComponent(owner, drawOrder),
      mCampo(campo),
      mTom(cena ? cena->tom : FundoDoCampo::kTomDeSempre),
      mCena(cena)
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
    for (SDL_Texture*& t : mSemFoco) {
        if (t) SDL_DestroyTexture(t);
        t = nullptr;
    }
    mPintadaEm = kNunca;
}

void DrawFundoDoCampoComponent::Mostrar(const float desenho, const float perigo, const float tempo) {
    mDesenho = desenho;
    mPerigo = perigo;
    mTempo = tempo;
}

void DrawFundoDoCampoComponent::Draw(SDL_Renderer* renderer) {
    if (!IsVisible()) return;
    // Inteira, a cena cobre o caderno: ele nem precisa ser pintado.
    const bool cobre = mCena && mDesenho >= 1.0f && PrepararSemFoco(renderer);
    if (!cobre) DesenharCaderno(renderer);
    if (mCena && mDesenho > 0.0f) DesenharCena(renderer);
    if (mPerigo > 0.0f) DesenharPerigo(renderer);
}

bool DrawFundoDoCampoComponent::PrepararSemFoco(SDL_Renderer* renderer) {
    if (!SDL_RenderTargetSupported(renderer)) return false;
    for (std::size_t i = 0; i < mSemFoco.size(); ++i) {
        if (mSemFoco[i]) continue;
        mSemFoco[i] = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET,
                                        static_cast<int>(PincelDoFundo::kLargura) / kReducoes[i],
                                        static_cast<int>(PincelDoFundo::kAltura) / kReducoes[i]);
        if (!mSemFoco[i]) {
            SDL_Log("FUNDO: sem o desenho da materia: %s", SDL_GetError());
            mCena = nullptr;
            return false;
        }
        SDL_SetTextureScaleMode(mSemFoco[i], SDL_ScaleModeLinear);
        SDL_SetTextureBlendMode(mSemFoco[i], SDL_BLENDMODE_NONE);
    }
    return true;
}

void DrawFundoDoCampoComponent::PintarACena(SDL_Renderer* renderer) {
    SDL_Texture* antes = SDL_GetRenderTarget(renderer);
    float escalaX = 1.0f, escalaY = 1.0f;
    SDL_RenderGetScale(renderer, &escalaX, &escalaY);
    SDL_BlendMode mistura = SDL_BLENDMODE_NONE;
    SDL_GetRenderDrawBlendMode(renderer, &mistura);

    // O degrade (o mesmo do caderno, para o tom nao mudar quando a cena some) e a cena, pequenos;
    // depois, de textura em textura, ate perder o foco.
    if (SDL_SetRenderTarget(renderer, mSemFoco[0]) != 0) {
        mCena = nullptr;   // Fica o caderno.
        return;
    }
    constexpr float kReduzido = 1.0f / static_cast<float>(kReducoes[0]);
    SDL_RenderSetScale(renderer, kReduzido, kReduzido);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    const auto cor = [](const FundoDoCampo::Rgb c) { return SDL_Color{c.r, c.g, c.b, 255}; };
    const SDL_Color topo = cor(mCena->tom.topo), base = cor(mCena->tom.base);
    constexpr float w = PincelDoFundo::kLargura, h = PincelDoFundo::kAltura;
    const SDL_Vertex v[4] = {{{0, 0}, topo, {0, 0}}, {{w, 0}, topo, {0, 0}}, {{0, h}, base, {0, 0}}, {{w, h}, base, {0, 0}}};
    constexpr int indices[6] = {0, 1, 2, 1, 2, 3};
    SDL_RenderGeometry(renderer, nullptr, v, 4, indices, 6);
    mCena->desenhar(PincelDoFundo(renderer, mCena->a, mCena->b, mTempo));
    SDL_RenderSetScale(renderer, 1.0f, 1.0f);
    for (std::size_t i = 1; i < mSemFoco.size(); ++i) {
        SDL_SetRenderTarget(renderer, mSemFoco[i]);
        SDL_RenderCopy(renderer, mSemFoco[i - 1], nullptr, nullptr);
    }

    SDL_SetRenderTarget(renderer, antes);
    if (antes) SDL_RenderSetScale(renderer, escalaX, escalaY);
    SDL_SetRenderDrawBlendMode(renderer, mistura);
    mPintadaEm = mTempo;
}

void DrawFundoDoCampoComponent::DesenharCena(SDL_Renderer* renderer) {
    if (!PrepararSemFoco(renderer)) return;
    // Sem foco e devagar, a cena nao precisa de todo quadro; entre uma pintura e outra vale a ultima.
    if (mTempo - mPintadaEm >= kEntrePinturas) PintarACena(renderer);
    if (mPintadaEm < 0.0f) return;
    SDL_Texture* pronto = mSemFoco.back();
    // Inteira, vai sem mistura: num PC sem aceleracao de video, misturar o campo todo custava meio quadro.
    const auto alfa = static_cast<Uint8>(std::lround(std::clamp(mDesenho, 0.0f, 1.0f) * 255.0f));
    SDL_SetTextureBlendMode(pronto, alfa < 255 ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE);
    SDL_SetTextureAlphaMod(pronto, alfa);
    SDL_RenderCopyF(renderer, pronto, nullptr, &mCampo);
    SDL_SetTextureBlendMode(pronto, SDL_BLENDMODE_NONE);
}

void DrawFundoDoCampoComponent::DesenharPerigo(SDL_Renderer* renderer) const {
    SDL_BlendMode mistura = SDL_BLENDMODE_NONE;
    SDL_GetRenderDrawBlendMode(renderer, &mistura);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_Color topo = Daltonizar::NaTela({FundoDoCampo::kPerigo.r, FundoDoCampo::kPerigo.g, FundoDoCampo::kPerigo.b, 0});
    SDL_Color base = topo;
    topo.a = static_cast<Uint8>(std::lround(std::clamp(mPerigo * FundoDoCampo::kForcaDoPerigo, 0.0f, 1.0f) * 255.0f));
    base.a = 0;
    const float x0 = mCampo.x, y0 = mCampo.y, x1 = mCampo.x + mCampo.w, y1 = mCampo.y + mCampo.h;
    const SDL_Vertex v[4] = {{{x0, y0}, topo, {0, 0}}, {{x1, y0}, topo, {0, 0}}, {{x0, y1}, base, {0, 0}}, {{x1, y1}, base, {0, 0}}};
    constexpr int indices[6] = {0, 1, 2, 1, 2, 3};
    SDL_RenderGeometry(renderer, nullptr, v, 4, indices, 6);
    SDL_SetRenderDrawBlendMode(renderer, mistura);
}

void DrawFundoDoCampoComponent::DesenharCaderno(SDL_Renderer* renderer) {
    const float escala = EscalaDaTela(renderer);
    const int largura = static_cast<int>(std::lround(mCampo.w * escala));
    const int altura = static_cast<int>(std::lround(mCampo.h * escala));
    if (std::fabs(escala - mEscala) > 0.001f) {
        Soltar();
        mEscala = escala;
    }

    // Parado, o fundo de sempre: uma textura so.
    if (mDeslocamento.x == 0.0f && mDeslocamento.y == 0.0f) {
        if (!mTextura) mTextura = Textura(renderer, FundoDoCampo::Pintar(largura, altura, escala, mTom), largura, altura, false);
        if (mTextura) SDL_RenderCopyF(renderer, mTextura, nullptr, &mCampo);
        return;
    }

    // Andando: o degrade fica, e a grade - maior que o campo um periodo - mostra o pedaco em que a
    // camera esta.
    const int periodo = static_cast<int>(std::lround(FundoDoCampo::kPeriodo * escala));
    if (!mSemGrade) mSemGrade = Textura(renderer, FundoDoCampo::PintarSemGrade(largura, altura, escala, mTom), largura, altura, false);
    if (!mGrade) mGrade = Textura(renderer, FundoDoCampo::PintarAGrade(largura + periodo, altura + periodo, escala),
                                  largura + periodo, altura + periodo, true);
    if (mSemGrade) SDL_RenderCopyF(renderer, mSemGrade, nullptr, &mCampo);
    if (!mGrade) return;
    const SDL_Rect de{static_cast<int>(std::lround(FundoDoCampo::RestoDoPeriodo(mDeslocamento.x) * escala)) % std::max(1, periodo),
                      static_cast<int>(std::lround(FundoDoCampo::RestoDoPeriodo(mDeslocamento.y) * escala)) % std::max(1, periodo),
                      largura, altura};
    SDL_RenderCopyF(renderer, mGrade, &de, &mCampo);
}

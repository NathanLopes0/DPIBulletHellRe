//
// A copia de quem joga, com defeito (DrawCopiaComponent.h).
//

#include "DrawCopiaComponent.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "SimboloDaClasse.h"
#include "../../Actors/Actor.h"
#include "../../Interface/Defeito.h"
#include "../../Motor/Daltonizar.h"
#include "../../Motor/Game.h"
#include "../../Regras/Destrutivel.h"

namespace {
    constexpr SDL_Color kCianoDela{90, 235, 255, 255};
    constexpr SDL_Color kMagentaDela{255, 60, 230, 255};
    constexpr SDL_Color kMiolo{16, 16, 28, 255};
    /// Do meio do desenho ao simbolo da classe, em cima da cabeca.
    constexpr float kAcimaDaCabeca = 46.0f;

    SDL_Color ComLuz(SDL_Color cor, const float luz) {
        cor.a = static_cast<Uint8>(static_cast<float>(cor.a) * std::clamp(luz, 0.0f, 1.0f));
        return cor;
    }
}

void DrawCopiaComponent::DefinirDefeito(const float opacidade, const float forca, const std::uint32_t semente, const SDL_Color contorno) {
    mOpacidadeDela = std::clamp(opacidade, 0.0f, 1.0f);
    mForca = std::clamp(forca, 0.0f, 1.0f);
    mSemente = semente;
    mContornoDela = contorno;
}

void DrawCopiaComponent::DefinirClasse(const std::optional<Aprendizados::Tipo> tipo, const float luz, const float raio) {
    mClasse = tipo;
    mLuzDaClasse = luz;
    mRaioDaClasse = raio;
}

void DrawCopiaComponent::Draw(SDL_Renderer* renderer) {
    SDL_Rect quadro, inteiro;
    if (!mIsVisible || !mSpriteSheetSurface || !QuadroAtual(quadro, inteiro)) return;
    const Vector2 meio = mOwner->GetPosition();
    const float w = static_cast<float>(inteiro.w), h = static_cast<float>(inteiro.h);
    const SDL_FRect destino{meio.x - w / 2.0f, meio.y - h / 2.0f, w, h};
    const std::vector<Defeito::Faixa> faixas = Defeito::Faixas(mForca, mSemente);
    SDL_Texture* silhueta = Silhueta();

    // Uma faixa de cada vez, em linhas inteiras da folha: sem fresta entre uma e a outra.
    const auto pintar = [&](SDL_Texture* textura, const SDL_Color cor, const float dx, const float dy, const auto& qual) {
        Daltonizar::Tinto(textura, cor.r, cor.g, cor.b);
        SDL_SetTextureAlphaMod(textura, cor.a);
        for (const Defeito::Faixa& f : faixas) {
            const int de = static_cast<int>(std::lround(f.de * static_cast<float>(quadro.h)));
            const int ate = static_cast<int>(std::lround(f.ate * static_cast<float>(quadro.h)));
            if (ate <= de || !qual(f)) continue;
            const SDL_Rect q{quadro.x, quadro.y + de, quadro.w, ate - de};
            const float px = h / static_cast<float>(quadro.h);
            const SDL_FRect d{destino.x + dx + f.fora * w, destino.y + dy + px * static_cast<float>(de), w, px * static_cast<float>(ate - de)};
            SDL_RenderCopyF(renderer, textura, &q, &d);
        }
    };
    const auto todas = [](const Defeito::Faixa&) { return true; };

    if (silhueta) {
        // As cores que se separaram, o contorno, e o miolo escuro, para nada aparecer por dentro do desenho.
        const float separa = Defeito::Separacao(mForca, mSemente) * w;
        pintar(silhueta, ComLuz(kCianoDela, 0.75f * mOpacidadeDela), -separa, 0.0f, todas);
        pintar(silhueta, ComLuz(kMagentaDela, 0.75f * mOpacidadeDela), separa, 0.0f, todas);
        constexpr auto e = static_cast<float>(Destrutivel::kEspessura);
        for (const auto& [dx, dy] : {std::pair{-e, 0.0f}, std::pair{e, 0.0f}, std::pair{0.0f, -e}, std::pair{0.0f, e}}) pintar(silhueta, mContornoDela, dx, dy, todas);
        pintar(silhueta, kMiolo, 0.0f, 0.0f, todas);
    }
    pintar(mSpriteSheetSurface, SDL_Color{mColorR, mColorG, mColorB, static_cast<Uint8>(255.0f * mOpacidadeDela)}, 0.0f, 0.0f,
           [](const Defeito::Faixa& f) { return f.cor == Defeito::Faixa::Cor::Desenho; });
    if (silhueta) {
        for (const auto cor : {Defeito::Faixa::Cor::Ciano, Defeito::Faixa::Cor::Magenta}) {
            pintar(silhueta, ComLuz(cor == Defeito::Faixa::Cor::Ciano ? kCianoDela : kMagentaDela, 0.85f * mOpacidadeDela), 0.0f, 0.0f,
                   [cor](const Defeito::Faixa& f) { return f.cor == cor; });
        }
    }
    // O chapeu vai com a faixa do alto.
    SDL_FRect comOChapeu = destino;
    if (!faixas.empty()) comOChapeu.x += faixas.front().fora * w;
    DesenharGorro(renderer, quadro, comOChapeu, 0.0, false);
    // A folha e de todos os que a usam: ela volta opaca.
    SDL_SetTextureAlphaMod(mSpriteSheetSurface, 255);

    // Os pedacos sem textura: o xadrez de magenta e preto.
    SDL_BlendMode antes = SDL_BLENDMODE_NONE;
    SDL_GetRenderDrawBlendMode(renderer, &antes);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (const Defeito::SemTextura& b : Defeito::Buracos(mForca, mSemente)) {
        const float lado = b.lado * h / 2.0f;
        for (int k = 0; k < 4; ++k) {
            const bool preto = k == 1 || k == 2;
            const SDL_FRect r{destino.x + b.x * w + (static_cast<float>(k % 2) - 1.0f) * lado, destino.y + b.y * h + (static_cast<float>(k / 2) - 1.0f) * lado, lado, lado};
            Daltonizar::CorDeDesenho(renderer, preto ? 8 : kMagentaDela.r, preto ? 6 : kMagentaDela.g, preto ? 18 : kMagentaDela.b,
                                     static_cast<Uint8>(235.0f * mOpacidadeDela));
            SDL_RenderFillRectF(renderer, &r);
        }
    }
    if (mClasse && mLuzDaClasse > 0.0f) {
        SimboloDaClasse::Desenhar(renderer, *mClasse, meio - Vector2(0.0f, kAcimaDaCabeca), mRaioDaClasse, SimboloDaClasse::Cor(*mClasse), mLuzDaClasse);
    }
    SDL_SetRenderDrawBlendMode(renderer, antes);
}

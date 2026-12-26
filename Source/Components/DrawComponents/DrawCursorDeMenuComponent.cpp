//
// O cursor de pixels em volta da opcao em foco.
//

#include "DrawCursorDeMenuComponent.h"

#include <cmath>

#include "Pixels.h"
#include "../../Actors/Actor.h"
#include "../../Interface/Confirmacao.h"
#include "../../Interface/Destaque.h"

namespace {
    constexpr const char* kSeta[] = {
        "#..",
        "##.",
        "###",
        "##.",
        "#..",
    };
    constexpr int kLarguraDaSeta = 3 * Pixels::kLado;
    constexpr int kAlturaDaSeta = 5 * Pixels::kLado;
    /// Da beirada da linha ate a seta (px).
    constexpr int kRecuoDaSeta = 16;

    /// Os degraus de cada braco da garra: dois pixels para o lado, um para cima, como o losango.
    constexpr int kDegrausDaGarra = 7;
    /// O traco dela e mais fino que o dos menus: em volta do losango, o de kLado pesava.
    constexpr int kLadoDaGarra = 3;
    constexpr int kFolgaDaGarra = 8;

    // ---- O estouro ----
    constexpr int kPixelsDoEstouro = 22;
    constexpr float kAlcanceDoEstouro = 60.0f;
}

DrawCursorDeMenuComponent::DrawCursorDeMenuComponent(Actor* owner, const Forma forma, const int largura,
                                                     const int altura, const SDL_Color cor, const int drawOrder)
    : DrawComponent(owner, drawOrder), mForma(forma), mLargura(largura), mAltura(altura), mCor(cor)
{
}

void DrawCursorDeMenuComponent::Draw(SDL_Renderer* renderer) {
    if (!IsVisible()) return;
    const Pincel::Misturando misturando(renderer);
    const int x = static_cast<int>(mOwner->GetPosition().x);
    const int y = static_cast<int>(mOwner->GetPosition().y);
    if (mForma == Forma::Setas) DesenharSetas(renderer, x, y);
    if (mForma == Forma::Garras) DesenharGarras(renderer, x, y);
    if (mEscolha >= 0.0f) DesenharEstouro(renderer, x, y);
}

void DrawCursorDeMenuComponent::DesenharSetas(SDL_Renderer* r, const int x, const int y) const {
    const int recuo = kRecuoDaSeta + Destaque::FolgaDoCursor(mTempo) * Pixels::kLado;
    const int topo = y - kAlturaDaSeta / 2;
    const int esquerda = x - mLargura / 2 + recuo;
    const int direita = x + mLargura / 2 - recuo - kLarguraDaSeta;
    Pixels::Desenho(r, esquerda, topo, Pixels::kLado, kSeta, [this](char) { return mCor; });
    // A da direita aponta para dentro: as mesmas linhas, espelhadas.
    Pincel::Cor(r, mCor);
    for (int l = 0; l < 5; ++l) {
        const int quantos = l < 3 ? l + 1 : 5 - l;
        Pixels::Retangulo(r, direita + (3 - quantos) * Pixels::kLado, topo + l * Pixels::kLado,
                          quantos * Pixels::kLado, Pixels::kLado);
    }
}

void DrawCursorDeMenuComponent::DesenharGarras(SDL_Renderer* r, const int x, const int y) const {
    constexpr int kLado = kLadoDaGarra;
    const int longe = mLargura / 2 + kFolgaDaGarra + Destaque::FolgaDoCursor(mTempo) * Pixels::kLado;
    // Primeiro o contorno marinho, um pixel maior para cada lado; depois a cor.
    for (const int borda : {kLado, 0}) {
        Pincel::Cor(r, borda > 0 ? Pixels::kMarinho : mCor);
        for (int k = 0; k < kDegrausDaGarra; ++k) {
            const int dentro = longe - 2 * kLado * k;
            for (const int dy : {-k * kLado, k * kLado}) {
                Pixels::Retangulo(r, x - dentro - borda, y + dy - kLado / 2 - borda, 2 * kLado + 2 * borda, kLado + 2 * borda);
                Pixels::Retangulo(r, x + dentro - 2 * kLado - borda, y + dy - kLado / 2 - borda, 2 * kLado + 2 * borda,
                                  kLado + 2 * borda);
                if (k == 0) break;
            }
        }
    }
}

Vector2 DrawCursorDeMenuComponent::OndeSai(const int k) const {
    const float w = static_cast<float>(mLargura) / 2.0f, h = static_cast<float>(mAltura) / 2.0f;
    const float volta = (static_cast<float>(k) + 0.5f) / static_cast<float>(kPixelsDoEstouro);
    if (mForma == Forma::Garras) {
        // Os quatro lados do losango, um quarto da volta cada.
        const float quarto = 4.0f * volta;
        const float u = quarto - std::floor(quarto);
        const Vector2 pontas[] = {Vector2(w, 0.0f), Vector2(0.0f, h), Vector2(-w, 0.0f), Vector2(0.0f, -h)};
        const int lado = static_cast<int>(quarto) % 4;
        return Vector2::Lerp(pontas[lado], pontas[(lado + 1) % 4], u);
    }
    // O contorno da caixa, com os pixels a mesma distancia uns dos outros.
    float ao = volta * 4.0f * (w + h);
    if (ao < 2.0f * w) return Vector2(ao - w, -h);
    if ((ao -= 2.0f * w) < 2.0f * h) return Vector2(w, ao - h);
    if ((ao -= 2.0f * h) < 2.0f * w) return Vector2(w - ao, h);
    return Vector2(-w, h - (ao - 2.0f * w));
}

void DrawCursorDeMenuComponent::DesenharEstouro(SDL_Renderer* r, const int x, const int y) const {
    const float u = Destaque::EmPassos(mEscolha / Confirmacao::kDuracao, 6);
    const float longe = kAlcanceDoEstouro * u;
    for (int k = 0; k < kPixelsDoEstouro; ++k) {
        const Vector2 sai = OndeSai(k);
        const float a = std::atan2(sai.y / static_cast<float>(mAltura), sai.x / static_cast<float>(mLargura));
        const float c = std::cos(a), s = std::sin(a);
        const float vai = longe * (k % 2 == 0 ? 1.0f : 0.6f);
        const int lado = u < 0.6f && k % 3 == 0 ? 2 * Pixels::kLado : Pixels::kLado;
        Pincel::Cor(r, k % 3 == 1 ? SDL_Color{255, 255, 255, 255} : mCor);
        Pixels::Retangulo(r, x + Pixels::NaGrade(sai.x + c * vai) - lado / 2, y + Pixels::NaGrade(sai.y + s * vai) - lado / 2,
                          lado, lado);
    }
}

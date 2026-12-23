//
// A trilha da faixa do Modo Semestre.
//

#include "DrawTrilhaDoSemestreComponent.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include <SDL_render.h>

#include "Pixels.h"
#include "../../Actors/Actor.h"
#include "../../Interface/Destaque.h"

namespace {
    // ---- As miniaturas ----
    constexpr float kEntreProvas = 84.0f;   ///< de um meio ao outro, e da ultima ao capelo
    constexpr float kBase = 23.0f;          ///< o pe delas, a partir do meio da faixa
    constexpr int kLarguraDaPrimeira = 28;
    constexpr int kAlturaDaPrimeira = 32;
    constexpr int kDegraus = 1;
    /// Um degrau para cima a cada prova, menos na segunda; um para o lado a cada duas.
    constexpr int AlturaDaProva(const int k) { return kAlturaDaPrimeira + (k > 1 ? k - 1 : 0) * Pixels::kLado; }
    constexpr int LarguraDaProva(const int k) { return kLarguraDaPrimeira + k / 2 * Pixels::kLado; }

    // ---- O capelo: a tabua, a copa e a borla ----
    constexpr const char* kCapelo[] = {
        "......#......",
        "...#######...",
        ".###########.",
        "#############",
        ".#####bbbbbb.",
        "...#######.b.",
        "...ccccccc.b.",
        "...ccccccc.b.",
        "....ccccc.bb.",
    };
    constexpr int kLarguraDoCapelo = 13 * Pixels::kLado;
    constexpr int kAlturaDoCapelo = 9 * Pixels::kLado;

    // O azul do aluno (Hud::CorDoAluno) no Normal; no Dificil, do laranja ao vermelho do nivel.
    const SDL_Color kNormal{110, 190, 255, 255};
    const SDL_Color kPrimeiroDificil{255, 184, 92, 255};
    const SDL_Color kUltimoDificil{255, 92, 78, 255};
    const SDL_Color kApagada{30, 36, 48, 235};
    const SDL_Color kDourado{255, 214, 90, 255};
    const SDL_Color kBranco{255, 255, 255, 255};

    // ---- O reflexo ----
    constexpr float kMeiaLarguraDoReflexo = 46.0f;
    constexpr float kInclinacao = 0.55f;
    constexpr float kForcaDoReflexo = 0.20f;

    SDL_Color CorDaProva(const Dificuldade::Nivel nivel, const int k, const int quantas) {
        if (nivel == Dificuldade::Nivel::Normal) return kNormal;
        const float t = quantas > 2 ? static_cast<float>(k - 1) / static_cast<float>(quantas - 2) : 1.0f;
        return Pincel::Misturar(kPrimeiroDificil, kUltimoDificil, t);
    }

    int Px(const float x) { return static_cast<int>(std::lround(x)); }
}

DrawTrilhaDoSemestreComponent::DrawTrilhaDoSemestreComponent(Actor* owner, std::vector<Dificuldade::Nivel> niveis,
                                                             const int largura, const int altura, const int drawOrder)
    : DrawComponent(owner, drawOrder),
      mNiveis(std::move(niveis)), mLargura(largura), mAltura(altura)
{
}

Vector2 DrawTrilhaDoSemestreComponent::LugarDaProva(const int k, const int quantas) {
    const float x = (static_cast<float>(k) - static_cast<float>(quantas) / 2.0f) * kEntreProvas;
    return Vector2(x, kBase - static_cast<float>(AlturaDaProva(k)) / 2.0f);
}

SDL_Color DrawTrilhaDoSemestreComponent::CorDe(const int k) const {
    const int quantas = static_cast<int>(mNiveis.size());
    return k < quantas ? CorDaProva(mNiveis[static_cast<size_t>(k)], k, quantas) : kDourado;
}

void DrawTrilhaDoSemestreComponent::Draw(SDL_Renderer* renderer) {

    if (!IsVisible()) return;

    const Pincel::Misturando misturando(renderer);
    const Vector2 meio = mOwner->GetPosition();
    const int x = Px(meio.x) - mLargura / 2;
    const int y = Px(meio.y) - mAltura / 2;
    // Enquanto as provas ainda chegam, nao ha faixa para refletir.
    if (mChegadas.empty() || (mChegadas.back().pousou && mChegadas.back().estalo <= 0.0f)) DesenharReflexo(renderer, x, y);
    DesenharProvas(renderer, meio);
}

void DrawTrilhaDoSemestreComponent::DesenharReflexo(SDL_Renderer* r, const int x, const int y) const {
    const float onde = Destaque::Reflexo(mTempo);
    if (onde < 0.0f) return;

    // Uma tira inclinada de luz, de fora a fora, cortada na borda da faixa.
    const float folga = kMeiaLarguraDoReflexo + kInclinacao * static_cast<float>(mAltura);
    const float centro = -folga + onde * (static_cast<float>(mLargura) + 2.0f * folga);
    const float forca = kForcaDoReflexo * (0.55f + 0.45f * mFoco);
    constexpr int kLado = Pixels::kLado;
    for (int i = kLado; i + kLado < mAltura; i += kLado) {
        const int recuo = i < 2 * kLado || i + 2 * kLado >= mAltura ? 2 * kLado : kLado;
        const int altura = std::min(kLado, mAltura - kLado - i);
        const float aqui = centro + kInclinacao * (static_cast<float>(mAltura) / 2.0f - static_cast<float>(i));
        // Duas tiras, a de dentro mais forte: o bastante para parecer um reflexo, e barato.
        for (const float meiaLargura : {kMeiaLarguraDoReflexo, kMeiaLarguraDoReflexo * 0.45f}) {
            const int de = std::max(recuo, Pixels::NaGrade(aqui - meiaLargura));
            const int ate = std::min(mLargura - recuo, Pixels::NaGrade(aqui + meiaLargura));
            if (de >= ate) continue;
            Pincel::Cor(r, kBranco, forca * 0.5f);
            Pixels::Retangulo(r, x + de, y + i, ate - de, altura);
        }
    }
}

SemestreAparece::Chegada DrawTrilhaDoSemestreComponent::ChegadaDe(const int k) const {
    const auto i = static_cast<size_t>(k);
    if (i < mChegadas.size()) return mChegadas[i];
    SemestreAparece::Chegada noLugar;
    noLugar.entrou = noLugar.pousou = true;
    return noLugar;
}

void DrawTrilhaDoSemestreComponent::DesenharProvas(SDL_Renderer* r, const Vector2& meio) const {
    const int quantas = static_cast<int>(mNiveis.size());
    if (quantas == 0) return;
    const float forca = 0.62f + 0.38f * mFoco;

    // O caminho entre elas, que acende com a prova em que chega.
    const int yDoCaminho = Px(meio.y + kBase) - kAlturaDaPrimeira / 2;
    const bool chegando = !mChegadas.empty();
    for (int k = 0; k < quantas; ++k) {
        if (!ChegadaDe(k + 1).pousou) continue;
        const int de = Px(meio.x + LugarDaProva(k, quantas).x);
        const bool ateOCapelo = k + 1 == quantas;
        const float aceso = chegando ? 1.0f
                          : ateOCapelo ? Destaque::PassoDaTrilha(mTempo, k, quantas).aceso
                                       : Destaque::PassoDaTrilha(mTempo, k + 1, quantas).aceso;
        const SDL_Color cor = Pincel::Misturar(kApagada, ateOCapelo ? kDourado : CorDaProva(mNiveis[static_cast<size_t>(k) + 1], k + 1, quantas), aceso);
        // Tracejado: um pixel sim, um nao.
        Pincel::Cor(r, cor, forca);
        for (int passo = 0; passo < Px(kEntreProvas); passo += 2 * Pixels::kLado) {
            Pixels::Retangulo(r, de + passo, yDoCaminho, Pixels::kLado, Pixels::kLado);
        }
    }

    for (int k = 0; k < quantas; ++k) {
        const SemestreAparece::Chegada chegada = ChegadaDe(k);
        if (!chegada.entrou) continue;
        const Destaque::Passo passo = chegando ? Destaque::Passo{1.0f, chegada.estalo}
                                               : Destaque::PassoDaTrilha(mTempo, k, quantas);
        const SDL_Color cor = CorDaProva(mNiveis[static_cast<size_t>(k)], k, quantas);
        const Vector2 lugar = meio + LugarDaProva(k, quantas) - Vector2(0.0f, chegada.altura);
        const int pop = passo.estalo > 0.5f ? Pixels::kLado : 0;
        const int w = LarguraDaProva(k) + 2 * pop;
        const int h = AlturaDaProva(k) + 2 * pop;
        const int x = Px(lugar.x) - w / 2;
        const int y = Px(lugar.y) - h / 2;

        // O anel de quem acabou de acender abre e some.
        if (passo.estalo > 0.0f) {
            const int folga = Pixels::kLado + Pixels::NaGrade(12.0f * (1.0f - passo.estalo));
            Pixels::Moldura(r, x - folga, y - folga, w + 2 * folga, h + 2 * folga, kDegraus + 1, cor,
                            passo.estalo * forca);
        }
        const SDL_Color aceso = Pincel::Escurecer(cor, 0.45f);
        const SDL_Color fundo = Pincel::Misturar(kApagada, aceso, passo.aceso);
        Pixels::Caixa(r, x, y, w, h, kDegraus, fundo);
        Pixels::Moldura(r, x, y, w, h, kDegraus, cor, forca * (0.35f + 0.65f * passo.aceso));
    }

    if (const SemestreAparece::Chegada chegada = ChegadaDe(quantas); chegada.entrou) {
        DesenharCapelo(r, meio + Vector2(LugarDaProva(quantas - 1, quantas).x + kEntreProvas, -chegada.altura),
                       chegando ? 1.0f : Destaque::PassoDaTrilha(mTempo, quantas - 1, quantas).aceso);
    }
}

void DrawTrilhaDoSemestreComponent::DesenharCapelo(SDL_Renderer* r, const Vector2& onde, const float aceso) const {
    const float forca = 0.62f + 0.38f * mFoco;
    const SDL_Color cor = Pincel::Misturar({92, 92, 96, 255}, kDourado, aceso);
    const SDL_Color sombra = Pincel::Escurecer(cor, 0.35f);
    const SDL_Color claro = Pincel::Clarear(cor, 0.55f);
    Pixels::Desenho(r, Px(onde.x) - kLarguraDoCapelo / 2, Px(onde.y) - kAlturaDoCapelo / 2, Pixels::kLado, kCapelo,
                    [&](const char letra) { return letra == 'c' ? sombra : letra == 'b' ? claro : cor; }, forca);
}

//
// A grade do semestre no canto da luta (DrawGradeDoSemestreComponent.h).
//

#include "DrawGradeDoSemestreComponent.h"

#include <algorithm>
#include <utility>

#include "../../Actors/Actor.h"
#include "../../Curso/Aprendizados.h"
#include "../../Interface/Hud.h"
#include "../../Regras/Dificuldade.h"
#include "Pincel.h"

using namespace Pincel;
using QuadroDoSemestre::Estado;

namespace {
    // O painel: o escuro da barra da nota, translucido, com a borda azulada dela.
    constexpr SDL_Color kSombra{0, 0, 0, 80};
    constexpr SDL_Color kBorda{110, 125, 160, 150};
    constexpr SDL_Color kPainelCima{24, 28, 40, 205};
    constexpr SDL_Color kPainelBaixo{14, 17, 26, 220};

    // As celulas: as cores dos cartoes da tela do semestre (TelaDoSemestre).
    struct Tinta {
        SDL_Color borda;
        SDL_Color fundo;
        int espessura;
    };
    Tinta TintaDa(const Estado estado) {
        switch (estado) {
            case Estado::DaVez:     return {{255, 214, 90, 255}, {58, 52, 34, 225}, 2};
            case Estado::Aprovada:  return {{130, 215, 150, 200}, {28, 44, 36, 210}, 1};
            case Estado::Reprovada: return {{235, 100, 90, 220}, {52, 30, 30, 210}, 1};
            case Estado::Futura:
            case Estado::Fora:      break;
        }
        return {{235, 235, 235, 45}, {34, 38, 48, 120}, 1};
    }

    SDL_Color CorDoAluno(const Uint8 alfa) {
        const Hud::Rgb c = Hud::CorDoAluno(0);
        return SDL_Color{c.r, c.g, c.b, alfa};
    }

    SDL_Color CorDoDificil(const Uint8 alfa) {
        const float* c = Dificuldade::kCorDoDificil;
        return SDL_Color{static_cast<Uint8>(c[0] * 255.0f), static_cast<Uint8>(c[1] * 255.0f),
                         static_cast<Uint8>(c[2] * 255.0f), alfa};
    }
}

DrawGradeDoSemestreComponent::DrawGradeDoSemestreComponent(Actor* owner, const int drawOrder)
    : DrawComponent(owner, drawOrder) {
}

void DrawGradeDoSemestreComponent::Definir(std::vector<QuadroDoSemestre::Celula> celulas, std::vector<int> niveis) {
    mCelulas = std::move(celulas);
    mNiveis = std::move(niveis);
}

float DrawGradeDoSemestreComponent::LarguraDaCelula(const int n) {
    if (n <= 0) return 0.0f;
    return (kLargura - 2.0f * kMargem - static_cast<float>(n - 1) * kEntreCelulas) / static_cast<float>(n);
}

Vector2 DrawGradeDoSemestreComponent::MeioDaCelula(const int k, const int n) {
    const float w = LarguraDaCelula(n);
    return Vector2(kMargem + static_cast<float>(k) * (w + kEntreCelulas) + w / 2.0f,
                   kTopoDasCelulas + kAlturaDaCelula / 2.0f);
}

float DrawGradeDoSemestreComponent::LarguraDaAnotacao(const int n) {
    return n <= 0 ? 0.0f : (kLargura - 2.0f * kMargem) / static_cast<float>(n);
}

Vector2 DrawGradeDoSemestreComponent::ComecoDaAnotacao(const int k, const int n) {
    return Vector2(kMargem + 4.0f + static_cast<float>(k) * LarguraDaAnotacao(n), kMeioDosAprendizados);
}

float DrawGradeDoSemestreComponent::LarguraDosPontos() {
    return static_cast<float>(Aprendizados::kNivelMaximo) * kPonto +
           static_cast<float>(Aprendizados::kNivelMaximo - 1) * kEntrePontos;
}

void DrawGradeDoSemestreComponent::Draw(SDL_Renderer* renderer) {
    if (!mIsVisible) return;
    const Misturando misturando(renderer);

    const Vector2 meio = mOwner->GetPosition();
    const Vector2 canto = meio - Vector2(kLargura / 2.0f, kAltura / 2.0f);
    const int x = static_cast<int>(canto.x), y = static_cast<int>(canto.y);
    const int w = static_cast<int>(kLargura), h = static_cast<int>(kAltura);

    // 1. O painel, com a sombra do placar da fase.
    CaixaLisa(renderer, x + 3, y + 4, w, h, 6, kSombra);
    CaixaLisa(renderer, x, y, w, h, 6, kBorda);
    Caixa(renderer, x + 1, y + 1, w - 2, h - 2, 5, [](const float t) { return Misturar(kPainelCima, kPainelBaixo, t); });

    // 2. As provas.
    const int n = static_cast<int>(mCelulas.size());
    const int cw = static_cast<int>(LarguraDaCelula(n)), ch = static_cast<int>(kAlturaDaCelula);
    for (int k = 0; k < n; ++k) {
        const QuadroDoSemestre::Celula& celula = mCelulas[static_cast<size_t>(k)];
        const Vector2 m = canto + MeioDaCelula(k, n);
        const int cx = static_cast<int>(m.x) - cw / 2, cy = static_cast<int>(m.y) - ch / 2;
        const Tinta t = TintaDa(celula.estado);
        CaixaLisa(renderer, cx, cy, cw, ch, 4, t.borda);
        CaixaLisa(renderer, cx + t.espessura, cy + t.espessura, cw - 2 * t.espessura, ch - 2 * t.espessura, 3, t.fundo);
        // O Dificil: a orelha no canto de cima a direita, na cor do selo da barra. A forma diz tambem,
        // e nao so a cor (V8): so as do Dificil tem orelha.
        if (celula.dificil) {
            const bool apagada = celula.estado == Estado::Futura || celula.estado == Estado::Fora;
            Cor(renderer, CorDoDificil(apagada ? 150 : 235));
            const int direita = cx + cw - 2, topo = cy + 2;
            for (int i = 0; i < 7; ++i) SDL_RenderDrawLine(renderer, direita - 6 + i, topo + i, direita, topo + i);
        }
    }

    // 3. O nivel de cada aprendizado: pontos cheios ate o nivel, vazios ate o maximo.
    const int quantos = static_cast<int>(mNiveis.size());
    const int lado = static_cast<int>(kPonto);
    for (int k = 0; k < quantos; ++k) {
        const Vector2 o = canto + ComecoDaAnotacao(k, quantos);
        for (int p = 0; p < Aprendizados::kNivelMaximo; ++p) {
            const int px = static_cast<int>(o.x + static_cast<float>(p) * (kPonto + kEntrePontos));
            const int py = static_cast<int>(o.y) - lado / 2;
            if (p < mNiveis[static_cast<size_t>(k)]) {
                CaixaLisa(renderer, px, py, lado, lado, 1, CorDoAluno(255));
            } else {
                Cor(renderer, CorDoAluno(110));
                const SDL_Rect r{px, py, lado, lado};
                SDL_RenderDrawRect(renderer, &r);
            }
        }
    }
}

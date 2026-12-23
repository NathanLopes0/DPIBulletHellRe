//
// A grade do semestre no canto da luta (DrawGradeDoSemestreComponent.h).
//

#include "DrawGradeDoSemestreComponent.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "../../Actors/Actor.h"
#include "../../Curso/Aprendizados/Ritmo.h"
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

    SDL_Color CorDoAluno(const std::size_t quem, const Uint8 alfa) {
        const Hud::Rgb c = Hud::CorDoAluno(quem);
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

void DrawGradeDoSemestreComponent::Definir(std::vector<QuadroDoSemestre::Celula> celulas,
                                           const std::vector<int>& porAluno) {
    mCelulas = std::move(celulas);
    mCadernos.clear();
    for (const int quantos : porAluno) mCadernos.push_back({std::max(0, quantos), {}});
}

void DrawGradeDoSemestreComponent::Recarregar(const std::size_t quem, std::vector<Aprendizados::Recarga> recargas) {
    if (quem < mCadernos.size()) mCadernos[quem].recargas = std::move(recargas);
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
    return n <= 0 ? 0.0f : (kLargura - 2.0f * kMargem) / static_cast<float>(std::min(n, kPorLinha));
}

Vector2 DrawGradeDoSemestreComponent::ComecoDaAnotacao(const int k, const int n, const int antes) {
    return Vector2(kMargem + 4.0f + static_cast<float>(k % kPorLinha) * LarguraDaAnotacao(n),
                   kMeioDosAprendizados + static_cast<float>(antes + k / kPorLinha) * kEntreLinhas);
}

int DrawGradeDoSemestreComponent::Linhas(const int n) { return std::max(1, (n + kPorLinha - 1) / kPorLinha); }

float DrawGradeDoSemestreComponent::Altura(const int linhas) {
    return kAltura + static_cast<float>(std::max(1, linhas) - 1) * kEntreLinhas;
}

void DrawGradeDoSemestreComponent::Draw(SDL_Renderer* renderer) {
    if (!mIsVisible) return;
    const Misturando misturando(renderer);

    const Vector2 meio = mOwner->GetPosition();
    int linhas = 0;
    for (const Caderno& c : mCadernos) linhas += Linhas(c.quantos);
    const float altura = Altura(linhas);
    const Vector2 canto = meio - Vector2(kLargura / 2.0f, altura / 2.0f);
    const int x = static_cast<int>(canto.x), y = static_cast<int>(canto.y);
    const int w = static_cast<int>(kLargura), h = static_cast<int>(altura);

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

    // 3. Os aprendizados: os de cada aluno, com um risco entre os da dupla.
    int antes = 0;
    for (std::size_t quem = 0; quem < mCadernos.size(); ++quem) {
        if (quem > 0) {
            const int ry = y + static_cast<int>(ComecoDaAnotacao(0, 1, antes).y - kEntreLinhas / 2.0f);
            Cor(renderer, kBorda);
            SDL_RenderDrawLine(renderer, x + static_cast<int>(kMargem), ry, x + w - static_cast<int>(kMargem), ry);
        }
        DesenharAsRecargas(renderer, canto, quem, antes);
        antes += Linhas(mCadernos[quem].quantos);
    }
}

/// A recarga de cada aprendizado do aluno 'quem' (V6): esperando, a barra enche na cor dele ate o poder
/// agir de novo; agindo, ela fica acesa - cheia da cor dele - e o branco por cima esvazia com a vez.
void DrawGradeDoSemestreComponent::DesenharAsRecargas(SDL_Renderer* renderer, const Vector2 canto,
                                                      const std::size_t quem, const int antes) const {
    const Caderno& caderno = mCadernos[quem];
    const int bw = static_cast<int>(kLarguraDaRecarga), bh = static_cast<int>(kAlturaDaRecarga);
    for (int k = 0; k < caderno.quantos; ++k) {
        const Vector2 o = canto + ComecoDaAnotacao(k, caderno.quantos, antes);
        const int bx = static_cast<int>(o.x), by = static_cast<int>(o.y) - bh / 2;
        const auto qual = static_cast<size_t>(k);
        const Aprendizados::Recarga r = qual < caderno.recargas.size() ? caderno.recargas[qual] : Aprendizados::Recarga{};
        const int cheia = static_cast<int>(std::lround(std::clamp(r.cheia, 0.0f, 1.0f) * static_cast<float>(bw - 2)));
        if (r.agindo) {
            CaixaLisa(renderer, bx, by, bw, bh, 1, CorDoAluno(quem, 255));
            if (cheia > 0) CaixaLisa(renderer, bx + 1, by + 1, cheia, bh - 2, 0, SDL_Color{255, 255, 255, 235});
            continue;
        }
        Cor(renderer, CorDoAluno(quem, 110));
        const SDL_Rect contorno{bx, by, bw, bh};
        SDL_RenderDrawRect(renderer, &contorno);
        if (cheia > 0) CaixaLisa(renderer, bx + 1, by + 1, cheia, bh - 2, 0, CorDoAluno(quem, 210));
    }
}

//
// A fita (INF 331, o Vladimir) como agravante: de tempos em tempos, uma fita escrita atravessa o campo,
// embaixo do quadro e da grade, a cabeca a le casa por casa, e cada 1 lido solta um tiro lento.
//

#include "AgravanteEmCampo.h"

#include <algorithm>
#include <vector>

#include "../Battle.h"
#include "../PoderesDoAluno/Campo.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"

namespace Agravantes {
namespace {

    namespace F = Fita;

    constexpr SDL_Color kFita{150, 175, 255, 255};
    constexpr SDL_Color kUm{250, 215, 120, 255};
    /// A fita: quanto (px) abaixo do alto do campo - mais em cima, o quadro e a grade do semestre a tapam -,
    /// e a altura dela. O tiro sai da borda de baixo.
    constexpr float kDoAlto = 100.0f;
    constexpr float kAltura = 34.0f;
    /// O simbolo escrito: metade da largura e da altura (px).
    constexpr float kSimboloL = 5.0f;
    constexpr float kSimboloA = 9.0f;
    /// O canto cortado do zero (px).
    constexpr float kCanto = 3.0f;
    constexpr float kSome = 0.5f;

    void Zero(DrawLinhasComponent& l, const Vector2 meio, const SDL_Color cor) {
        for (const float lado : {-1.0f, 1.0f}) {
            const Vector2 deitado = meio + Vector2(0.0f, lado * kSimboloA);
            const Vector2 empe = meio + Vector2(lado * kSimboloL, 0.0f);
            const Vector2 x(kSimboloL - kCanto, 0.0f);
            const Vector2 y(0.0f, kSimboloA - kCanto);
            l.Acrescentar(deitado - x, deitado + x, cor);
            l.Acrescentar(empe - y, empe + y, cor);
            // Os cantos: do traco deitado ao em pe do mesmo lado e do outro.
            l.Acrescentar(deitado + x, meio + Vector2(kSimboloL, lado * (kSimboloA - kCanto)), cor);
            l.Acrescentar(deitado - x, meio + Vector2(-kSimboloL, lado * (kSimboloA - kCanto)), cor);
        }
    }

    class FitaEmCampo final : public Agravante {
    public:
        explicit FitaEmCampo(const int nivel) : mNivel(Nivel(nivel)) {}

        void Atualizar(PoderesDoAluno::Campo& campo, const float /*deltaTime*/) override {
            const float agora = campo.Relogio();
            if (agora >= F::Periodo(mNivel) * static_cast<float>(mVez + 1)) {
                mEscrita = F::Escrita(mNivel, ++mVez);
                mComeco = agora;
                mLidas = 0;
            }
            if (mEscrita.empty()) return;
            const int lidas = F::Lidas(agora - mComeco);
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const float largura = f.w / static_cast<float>(F::kCasas);
            for (; mLidas < lidas; ++mLidas) {
                const int casa = F::Casa(mVez, mLidas);
                if (!mEscrita[static_cast<std::size_t>(casa)]) continue;
                const Vector2 onde(f.x + largura * (static_cast<float>(casa) + 0.5f), f.y + kDoAlto + kAltura);
                Lancar(campo.batalha, onde, Vector2(0.0f, F::Rapidez(mNivel)), mContagem, Id::Fita);
            }
            if (agora - mComeco > F::kVida) mEscrita.clear();
        }

        void Desenhar(PoderesDoAluno::Campo& campo) override {
            if (mEscrita.empty()) return;
            const float t = campo.Relogio() - mComeco;
            // Aparece no aviso, e some depois de lida.
            const float alfa = std::clamp(std::min(t / F::kAntes, (F::kVida - t) / kSome), 0.0f, 1.0f);
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const float largura = f.w / static_cast<float>(F::kCasas);
            const float cima = f.y + kDoAlto;
            DrawLinhasComponent& l = campo.Linhas();
            for (int c = 0; c < F::kCasas; ++c) {
                const Vector2 de(f.x + largura * static_cast<float>(c), cima);
                const Vector2 ate = de + Vector2(largura, kAltura);
                const Vector2 meio = (de + ate) * 0.5f;
                const bool um = mEscrita[static_cast<std::size_t>(c)];
                PoderesDoAluno::Retangulo(l, de, ate, PoderesDoAluno::ComAlfa(kFita, 0.7f * alfa));
                if (um) {
                    l.Preencher(de, ate, PoderesDoAluno::ComAlfa(kUm, 0.14f * alfa));
                    const SDL_Color cor = PoderesDoAluno::ComAlfa(kUm, alfa);
                    l.Acrescentar(meio + Vector2(0.0f, -kSimboloA), meio + Vector2(0.0f, kSimboloA), cor);
                    l.Acrescentar(meio + Vector2(0.0f, -kSimboloA), meio + Vector2(-kSimboloL, -kSimboloA + 5.0f), cor);
                    l.Acrescentar(meio + Vector2(-kSimboloL, kSimboloA), meio + Vector2(kSimboloL, kSimboloA), cor);
                } else {
                    Zero(l, meio, PoderesDoAluno::ComAlfa(kFita, 0.6f * alfa));
                }
            }
            // A cabeca: embaixo da casa que esta lendo, e na primeira enquanto a leitura nao comeca.
            const int lendo = F::Casa(mVez, std::max(0, mLidas - 1));
            const Vector2 ponta(f.x + largura * (static_cast<float>(lendo) + 0.5f), cima + kAltura + 2.0f);
            const SDL_Color cor = PoderesDoAluno::ComAlfa(PoderesDoAluno::kBranco, alfa);
            l.Acrescentar(ponta, ponta + Vector2(-9.0f, 12.0f), cor);
            l.Acrescentar(ponta, ponta + Vector2(9.0f, 12.0f), cor);
            l.Acrescentar(ponta + Vector2(-9.0f, 12.0f), ponta + Vector2(9.0f, 12.0f), cor);
        }

    private:
        int mNivel;
        int mVez = 0;
        int mContagem = 0;
        /// A fita em campo: vazia, sem fita. 'mLidas' sao as casas que a cabeca ja leu.
        std::vector<bool> mEscrita;
        float mComeco = 0.0f;
        int mLidas = 0;
    };
}

    std::unique_ptr<Agravante> CriarFita(const int nivel) { return std::make_unique<FitaEmCampo>(nivel); }
}

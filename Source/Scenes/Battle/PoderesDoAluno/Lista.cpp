//
// A lista encadeada (INF 213, o Salles) valendo na luta: quatro nos em arco em cima do aluno barram
// tiros. O tiro que encosta num no some, e o no tambem - free() -, e um no novo chega a cada 4 s:
// malloc().
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF213.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Lista;

    /// O no: a caixa do dado e, colada nela, a do ponteiro para o proximo (px).
    constexpr float kLarguraDoNo = 22.0f;
    constexpr float kAlturaDoNo = 12.0f;
    constexpr float kPonteiro = 8.0f;
    /// Quao rapido os nos escorregam para o arco dos que restam (1/s).
    constexpr float kEscorrega = 10.0f;
    /// O no novo acende, e o liberado deixa um X, por este tempo (s).
    constexpr float kAceso = 0.4f;

    /// A seta de 'de' a 'ate', com a ponta em 'ate'.
    void Seta(DrawLinhasComponent& l, const Vector2 de, const Vector2 ate, const SDL_Color cor) {
        l.Acrescentar(de, ate, cor);
        Vector2 d = ate - de;
        if (d.LengthSq() < 1.0f) return;
        d.Normalize();
        const Vector2 lado(-d.y, d.x);
        l.Acrescentar(ate, ate - d * 4.0f + lado * 3.0f, cor);
        l.Acrescentar(ate, ate - d * 4.0f - lado * 3.0f, cor);
    }

    class Lista final : public Poder {
    public:
        explicit Lista(Campo& campo) : mCarimbo(campo) {
            // Os nos barram tiros, e ficam onde estao: os desenhos dos outros poderes vao por cima deles.
            campo.andares.Livrar(kRaio + kAlturaDoNo);
            for (int k = 0; k < kNos; ++k) mNos.push_back(Lugar(k, kNos));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            if (mNovo >= 0.0f && (mNovo += deltaTime) > kAceso) mNovo = -1.0f;
            for (Livre& livre : mLivres) livre.idade += deltaTime;
            mLivres.erase(std::remove_if(mLivres.begin(), mLivres.end(), [](const Livre& v) { return v.idade > kAceso; }),
                          mLivres.end());
            // malloc(): faltando no, chega um novo a cada kMalloc, no fim da lista.
            if (static_cast<int>(mNos.size()) < kNos) {
                mEspera += deltaTime;
                if (mEspera >= kMalloc) {
                    mEspera = 0.0f;
                    mNos.push_back(mNos.empty() ? Lugar(0, 1) : mNos.back());
                    mNovo = 0.0f;
                    const int n = static_cast<int>(mNos.size());
                    mCarimbo.Bater("malloc()", campo.LugarDoCarimbo(), campo.Cor());
                }
            } else {
                mEspera = 0.0f;
            }
            // Os nos escorregam para o arco dos que restam.
            const int n = static_cast<int>(mNos.size());
            const float passo = std::min(1.0f, kEscorrega * deltaTime);
            for (int k = 0; k < n; ++k) {
                Vector2& no = mNos[static_cast<size_t>(k)];
                no = no + (Lugar(k, n) - no) * passo;
            }
        }

        /// O tiro que encosta num no some antes de acertar, e o no vai junto: free().
        void AntesDasColisoes(Campo& campo) override {
            if (mNos.empty()) return;
            const Vector2 c = campo.Centro();
            for (BossProjectile* p : campo.TirosSoltos()) {
                const auto* colisor = p->GetComponent<CircleColliderComponent>();
                if (!colisor) continue;
                const Vector2 onde = colisor->GetCenter();
                for (size_t k = 0; k < mNos.size(); ++k) {
                    const Vector2 no = c + mNos[k];
                    if (!Encosta(no, onde, colisor->GetRadius())) continue;
                    p->Kill();
                    campo.batalha.Faiscar(onde, Hud::Faisca::Dissolvido);
                    mLivres.push_back({no, 0.0f});
                    mCarimbo.Bater("free()", no + Vector2(0.0f, -22.0f), kBranco);
                    Agiu();
                    mNos.erase(mNos.begin() + static_cast<std::ptrdiff_t>(k));
                    if (mNovo >= 0.0f && k == mNos.size()) mNovo = -1.0f;
                    campo.Tocar("destrancou.wav", 40);
                    break;
                }
                if (mNos.empty()) return;
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = campo.Centro();
            const SDL_Color cor = campo.Cor(230);
            // head: do aluno ao primeiro no; depois, de cada ponteiro ao no seguinte.
            Vector2 de = c + Vector2(0.0f, -16.0f);
            for (size_t k = 0; k < mNos.size(); ++k) {
                const Vector2 m = c + mNos[k];
                const Vector2 a(m.x - kLarguraDoNo / 2.0f, m.y - kAlturaDoNo / 2.0f);
                const Vector2 z(m.x + kLarguraDoNo / 2.0f, m.y + kAlturaDoNo / 2.0f);
                const bool novo = mNovo >= 0.0f && k + 1 == mNos.size();
                const SDL_Color cn = novo ? kBranco : cor;
                Seta(l, de, k == 0 ? Vector2(m.x, z.y) : Vector2(a.x, m.y), ComAlfa(cn, 0.7f));
                Retangulo(l, a, z, cn);
                l.Acrescentar(Vector2(z.x - kPonteiro, a.y), Vector2(z.x - kPonteiro, z.y), cn);
                de = Vector2(z.x - kPonteiro / 2.0f, m.y);
            }
            // O ultimo aponta para NULL: o ponteiro riscado.
            if (!mNos.empty()) {
                const Vector2 m = c + mNos.back();
                const float x = m.x + kLarguraDoNo / 2.0f;
                l.Acrescentar(Vector2(x - kPonteiro, m.y + kAlturaDoNo / 2.0f), Vector2(x, m.y - kAlturaDoNo / 2.0f), cor);
            }
            // O lugar do proximo malloc(): tracejado, enchendo ate ele chegar.
            const int n = static_cast<int>(mNos.size());
            if (n < kNos) {
                const Vector2 m = c + Lugar(n, n + 1);
                const SDL_Color fraca = ComAlfa(cor, 0.25f + 0.35f * (mEspera / kMalloc));
                const Vector2 a(m.x - kLarguraDoNo / 2.0f, m.y - kAlturaDoNo / 2.0f);
                for (float x = a.x; x < a.x + kLarguraDoNo; x += 6.0f) {
                    const float x2 = std::min(a.x + kLarguraDoNo, x + 3.0f);
                    l.Acrescentar(Vector2(x, a.y), Vector2(x2, a.y), fraca);
                    l.Acrescentar(Vector2(x, a.y + kAlturaDoNo), Vector2(x2, a.y + kAlturaDoNo), fraca);
                }
            }
            // O no liberado: um X que some.
            for (const Livre& livre : mLivres) {
                const SDL_Color cx = ComAlfa(kBranco, 1.0f - livre.idade / kAceso);
                l.Acrescentar(livre.onde + Vector2(-6.0f, -6.0f), livre.onde + Vector2(6.0f, 6.0f), cx);
                l.Acrescentar(livre.onde + Vector2(-6.0f, 6.0f), livre.onde + Vector2(6.0f, -6.0f), cx);
            }
        }

        /// Os nos que tem, e o proximo chegando.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            const auto n = static_cast<float>(mNos.size());
            const float chegando = static_cast<int>(mNos.size()) < kNos ? mEspera / kMalloc : 0.0f;
            return {false, std::min(1.0f, (n + chegando) / static_cast<float>(kNos))};
        }

        /// Encher (a redundancia, S12): o proximo no chega mais cedo.
        void Encher(Campo& /*campo*/, const float fracao) override {
            if (static_cast<int>(mNos.size()) < kNos) mEspera = std::min(kMalloc, mEspera + fracao * kMalloc);
        }

    private:
        Carimbo mCarimbo;
        /// Onde esta cada no, do centro do aluno, da cabeca da lista ao fim.
        std::vector<Vector2> mNos;
        float mEspera = 0.0f;
        /// O ultimo no, aceso ha tanto (s) desde o malloc(); negativo apagado.
        float mNovo = -1.0f;
        struct Livre {
            Vector2 onde;
            float idade = 0.0f;
        };
        std::vector<Livre> mLivres;
    };
}

    std::unique_ptr<Poder> CriarLista(Campo& campo) { return std::make_unique<Lista>(campo); }
}

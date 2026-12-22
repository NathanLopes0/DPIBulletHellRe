//
// A heap (INF 213, o Salles) valendo na luta: os tiros mais perto do aluno viram uma heap de minimo,
// e o mais perto sai primeiro - extractMin(), tres vezes, a cada 9 s.
//

#include "Campo.h"

#include <algorithm>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF213.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Heap;

    /// O no da heap em volta de cada tiro (px).
    constexpr float kRaioDoNo = 14.0f;
    constexpr float kGrossura = 2.5f;
    /// A raiz extraida: o clarao (px) e quanto dura (s).
    constexpr float kClarao = 40.0f;
    constexpr float kVidaDaExtraida = 0.45f;

    /// O centro de cada tiro.
    std::vector<Vector2> Centros(const std::vector<BossProjectile*>& tiros) {
        std::vector<Vector2> centros;
        centros.reserve(tiros.size());
        for (const BossProjectile* p : tiros) {
            const auto* colisor = p->GetComponent<CircleColliderComponent>();
            centros.push_back(colisor ? colisor->GetCenter() : p->GetPosition());
        }
        return centros;
    }

    class Heap final : public Poder {
    public:
        explicit Heap(Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& /*campo*/, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            for (Extraida& e : mSairam) e.idade += deltaTime;
            mSairam.erase(std::remove_if(mSairam.begin(), mSairam.end(),
                                         [](const Extraida& e) { return e.idade > kVidaDaExtraida; }),
                          mSairam.end());
        }

        /// Pronta, a heap se forma quando ha tiro no alcance; na vez, sai a raiz - o mais perto - a cada
        /// kEntreExtracoes, antes das colisoes do quadro.
        void AntesDasColisoes(Campo& campo) override {
            const float t = Agora();
            if (mInicio < 0.0f) {
                if (t < mPronta) return;
                if (Montar(campo.Centro(), Centros(campo.TirosSoltos())).empty()) return;
                mInicio = t;
                mExtraidos = 0;
                Agiu();
            }
            while (mExtraidos < kExtrai && t >= mInicio + kEntreExtracoes * static_cast<float>(mExtraidos)) {
                ++mExtraidos;
                const std::vector<BossProjectile*> soltos = campo.TirosSoltos();
                const std::vector<Vector2> centros = Centros(soltos);
                const std::vector<std::size_t> heap = Montar(campo.Centro(), centros);
                if (heap.empty()) continue;
                // extractMin(): a raiz sai.
                const Vector2 onde = centros[heap.front()];
                soltos[heap.front()]->Kill();
                campo.batalha.Faiscar(onde, Hud::Faisca::Dissolvido);
                mSairam.push_back({onde, 0.0f});
                mCarimbo.Bater("extractMin()", onde + Vector2(0.0f, -24.0f), kBranco);
                campo.Tocar("toque.wav", 40);
            }
            if (mExtraidos >= kExtrai && t >= mInicio + kVez) {
                mFim = t;
                mPronta = t + kRecarga;
                mInicio = -1.0f;
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            for (const Extraida& e : mSairam) Clarao(l, e.onde, kClarao, e.idade / kVidaDaExtraida, kBranco);
            if (mInicio < 0.0f) return;
            const std::vector<Vector2> centros = Centros(campo.TirosSoltos());
            const std::vector<std::size_t> heap = Montar(campo.Centro(), centros);
            // A arvore: cada no ligado ao pai, a raiz - a proxima a sair - em branco.
            for (std::size_t k = 0; k < heap.size(); ++k) {
                const Vector2 m = centros[heap[k]];
                const SDL_Color cor = k == 0 ? kBranco : Campo::Cor(220);
                Circulo(l, m, kRaioDoNo, cor, 14);
                if (k == 0) l.Clarear(m, 2.0f * kRaioDoNo, ComAlfa(kBranco, 0.5f));
                const int pai = Pai(static_cast<int>(k));
                if (pai < 0) continue;
                const Vector2 p = centros[heap[static_cast<std::size_t>(pai)]];
                Vector2 d = m - p;
                if (d.LengthSq() <= 4.0f * kRaioDoNo * kRaioDoNo) continue;
                d.Normalize();
                Grossa(l, p + d * kRaioDoNo, m - d * kRaioDoNo, kGrossura, ComAlfa(Campo::Cor(), 0.75f));
            }
        }

        /// Antes da primeira, enchendo; pronta, cheia esperando tiro; na vez, esvaziando; depois,
        /// enchendo de novo.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            const float t = Agora();
            if (mInicio >= 0.0f) return {true, std::clamp(1.0f - (t - mInicio) / kVez, 0.0f, 1.0f)};
            return Aprendizados::Enchendo(mFim, mPronta, t);
        }

        /// Encher (a redundancia, S12): o relogio dela anda a fracao da espera inteira, sem passar de
        /// pronta - duas metades enchem tudo.
        void Encher(Campo& /*campo*/, const float fracao) override {
            const float t = Agora();
            if (mInicio < 0.0f && t < mPronta) Relogio().t = std::min(mPronta, t + fracao * (mPronta - mFim));
        }

    private:
        Carimbo mCarimbo;
        /// Quando fica pronta (s de luta), e quando acabou a ultima vez.
        float mPronta = kPrimeira;
        float mFim = 0.0f;
        /// O comeco da vez (s de luta); negativo fora dela. E quantas raizes ja sairam.
        float mInicio = -1.0f;
        int mExtraidos = 0;
        struct Extraida {
            Vector2 onde;
            float idade = 0.0f;
        };
        std::vector<Extraida> mSairam;
    };
}

    std::unique_ptr<Poder> CriarHeap(Campo& campo) { return std::make_unique<Heap>(campo); }
}

//
// O coletor de lixo (INF 340, o Luizinho) valendo na luta: a cada 10 s o coletor passa - marca o terco
// mais velho dos tiros do professor (o mark) e uma linha atravessa o campo da esquerda para a direita,
// apagando cada marcado que alcanca (o sweep). Na interrupcao (S12), a vez mais longa e a varredura mais
// lenta: o que foi marcado e levado do mesmo jeito.
//

#include "Campo.h"

#include <unordered_map>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF340.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::ColetorDeLixo;

    /// O ponto do mark em cada marcado (px).
    constexpr float kMarca = 4.0f;

    Vector2 CentroDe(const BossProjectile& p) {
        const auto* colisor = p.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : p.GetPosition();
    }

    class ColetorDeLixo final : public Poder {
    public:
        explicit ColetorDeLixo(Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            const int vezes = kRitmo.Vezes(Agora());
            if (vezes > mVezes) {
                mVezes = vezes;
                Marcar(campo);
                mCarimbo.Bater("GC", campo.Centro() + Vector2(0.0f, -50.0f), Campo::Cor());
            }
            if (!mMarcados.empty()) Varrer(campo, Linha(campo));
        }

        void Desenhar(Campo& campo) override {
            if (!kRitmo.Agindo(Agora())) return;
            DrawLinhasComponent& l = campo.Linhas();
            // O sweep: a linha que atravessa o campo.
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const float x = Linha(campo);
            l.Acrescentar(Vector2(x, f.y), Vector2(x, f.y + f.h), Campo::Cor(200));
            l.Acrescentar(Vector2(x - 3.0f, f.y), Vector2(x - 3.0f, f.y + f.h), Campo::Cor(70));
            // O mark: um ponto em cada marcado que ainda esta no campo.
            for (const BossProjectile* p : campo.TirosSoltos()) {
                const auto it = mMarcados.find(p);
                if (it == mMarcados.end() || p->TempoDeVida() < it->second) continue;
                Circulo(l, CentroDe(*p), kMarca, kBranco, 8);
            }
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        /// Onde esta a linha do sweep: atravessa o campo na vez; fora dela, ja passou de tudo.
        float Linha(const Campo& campo) const {
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const Aprendizados::Recarga r = kRitmo.EmT(Agora());
            if (!r.agindo) return f.x + f.w + 1.0e6f;
            return f.x + f.w * (1.0f - r.cheia);
        }

        /// O mark: o terco mais velho dos tiros soltos, pela idade de cada um.
        void Marcar(const Campo& campo) {
            const std::vector<BossProjectile*> soltos = campo.TirosSoltos();
            std::vector<float> idades;
            idades.reserve(soltos.size());
            for (const BossProjectile* p : soltos) idades.push_back(p->TempoDeVida());
            mMarcados.clear();
            for (const std::size_t k : Marcados(idades)) mMarcados[soltos[k]] = soltos[k]->TempoDeVida();
        }

        /// O sweep: o marcado que a linha ja alcancou some. O que saiu do campo, ou que o pool reciclou
        /// (a idade voltou), nao e mais o marcado.
        void Varrer(Campo& campo, const float linha) {
            std::unordered_map<const BossProjectile*, float> ainda;
            for (BossProjectile* p : campo.TirosSoltos()) {
                const auto it = mMarcados.find(p);
                if (it == mMarcados.end() || p->TempoDeVida() < it->second) continue;
                const Vector2 c = CentroDe(*p);
                if (c.x <= linha) {
                    p->Kill();
                    campo.batalha.Faiscar(c, Hud::Faisca::Dissolvido);
                    continue;
                }
                ainda[p] = p->TempoDeVida();
            }
            mMarcados.swap(ainda);
        }

        Carimbo mCarimbo;
        int mVezes = 0;
        /// Os marcados, e a idade de cada um no quadro passado.
        std::unordered_map<const BossProjectile*, float> mMarcados;
    };
}

    std::unique_ptr<Poder> CriarColetorDeLixo(Campo& campo) { return std::make_unique<ColetorDeLixo>(campo); }
}

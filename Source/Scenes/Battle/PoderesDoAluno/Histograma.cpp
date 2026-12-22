//
// O histograma (INF 425, o Daniel) valendo na luta: a cada 12 s, o campo vira oito colunas, os tiros do
// professor de cada uma sao contados, e a mais cheia e cortada - os tiros dela somem. No empate, a mais
// perto do aluno.
//

#include "Campo.h"

#include <algorithm>
#include <optional>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF425.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Histograma;

    /// As barras no pe do campo: a altura da mais alta (px) e a folga entre elas.
    constexpr float kAlturaMaxima = 60.0f;
    constexpr float kFolga = 6.0f;

    Vector2 CentroDe(const BossProjectile& p) {
        const auto* colisor = p.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : p.GetPosition();
    }

    class Histograma final : public Poder {
    public:
        explicit Histograma(Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            const int vezes = kRitmo.Vezes(Agora());
            if (vezes <= mVezes) return;
            mVezes = vezes;
            Cortar(campo);
        }

        void Desenhar(Campo& campo) override {
            if (!kRitmo.Agindo(Agora()) || mContas.empty()) return;
            DrawLinhasComponent& l = campo.Linhas();
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const float largura = f.w / static_cast<float>(kColunas);
            const int maior = *std::max_element(mContas.begin(), mContas.end());
            // Em cima da moldura: no fim do campo, ela cobria o pe das barras.
            const float pe = campo.DentroDaMoldura().baixo - 3.0f;
            for (int c = 0; c < kColunas; ++c) {
                const int n = mContas[static_cast<std::size_t>(c)];
                const float x0 = f.x + largura * static_cast<float>(c) + kFolga;
                const float x1 = f.x + largura * static_cast<float>(c + 1) - kFolga;
                const float h = maior > 0 ? kAlturaMaxima * static_cast<float>(n) / static_cast<float>(maior) : 0.0f;
                const bool cortada = mCortada && *mCortada == c;
                if (h > 0.0f) l.Preencher(Vector2(x0, pe - h), Vector2(x1, pe), Campo::Cor(cortada ? 150 : 50));
                Retangulo(l, Vector2(x0, pe - std::max(h, 1.0f)), Vector2(x1, pe), Campo::Cor(cortada ? 255 : 120));
            }
            // A coluna cortada, riscada de cima a baixo.
            if (mCortada) {
                const float meio = f.x + largura * (static_cast<float>(*mCortada) + 0.5f);
                l.Acrescentar(Vector2(meio, f.y), Vector2(meio, f.y + f.h), Campo::Cor(200));
                l.Acrescentar(Vector2(meio - largura / 2.0f, f.y), Vector2(meio - largura / 2.0f, f.y + f.h), Campo::Cor(70));
                l.Acrescentar(Vector2(meio + largura / 2.0f, f.y), Vector2(meio + largura / 2.0f, f.y + f.h), Campo::Cor(70));
            }
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        void Cortar(Campo& campo) {
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const float esquerda = f.x;
            const float direita = f.x + f.w;
            const std::vector<BossProjectile*> tiros = campo.TirosSoltos();
            std::vector<float> xs;
            for (const BossProjectile* p : tiros) xs.push_back(CentroDe(*p).x);
            mContas = Contar(xs, esquerda, direita);
            mCortada = MaisCheia(mContas, Coluna(campo.Centro().x, esquerda, direita));
            if (!mCortada) return;
            for (BossProjectile* p : tiros) {
                const Vector2 onde = CentroDe(*p);
                if (Coluna(onde.x, esquerda, direita) != *mCortada) continue;
                campo.batalha.Faiscar(onde, Hud::Faisca::Derrubada);
                p->Kill();
            }
            const float largura = f.w / static_cast<float>(kColunas);
            mCarimbo.Bater("max", Vector2(f.x + largura * (static_cast<float>(*mCortada) + 0.5f), f.y + f.h - 84.0f),
                           Campo::Cor());
            campo.Tocar("toque.wav", 40);
        }

        Carimbo mCarimbo;
        std::vector<int> mContas;
        std::optional<int> mCortada;
        int mVezes = 0;
    };
}

    std::unique_ptr<Poder> CriarHistograma(Campo& campo) { return std::make_unique<Histograma>(campo); }
}

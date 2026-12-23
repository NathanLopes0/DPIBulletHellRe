//
// O histograma (INF 425, o Daniel) valendo na luta: o campo vira oito colunas, e a que tem mais tiros do
// professor fica marcada. O aluno que fica 0,8 s nela a corta: os tiros dela somem. Depois de um corte, o
// histograma leva 8 s para marcar outra.
//

#include "Campo.h"

#include <algorithm>
#include <optional>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF425.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Histograma;

    /// As barras no pe do campo: a altura da mais alta (px) e a folga entre elas.
    constexpr float kAlturaMaxima = 60.0f;
    constexpr float kFolga = 6.0f;
    /// O tracejado dos lados da coluna marcada (px).
    constexpr float kTraco = 14.0f;

    Vector2 CentroDe(const BossProjectile& p) {
        const auto* colisor = p.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : p.GetPosition();
    }

    class Histograma final : public Poder {
    public:
        explicit Histograma(Campo& campo) : mCarimbo(campo), mRotulo(campo.Texto(16, 60)) {
            mRotulo->SetText("max");
            mRotulo->SetColor(ParaVector3(campo.Cor()));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            mDesdeOCorte += deltaTime;
            const float t = Agora();
            if (!Marcando()) return;
            mContas = Contas(campo);
            if (!Andar(mMarca, mContas, DoAluno(campo), deltaTime)) return;
            mUltimo = t;
            Cortar(campo, *mMarca.coluna);
            mMarca = {};
        }

        /// No IRQ (S12) a mais cheia e cortada onde estiver, e a espera nao muda.
        void AgirAgora(Campo& campo) override {
            mContas = Contas(campo);
            if (const std::optional<int> cheia = MaisCheia(mContas, DoAluno(campo))) Cortar(campo, *cheia);
        }

        void Desenhar(Campo& campo) override {
            const bool cortando = mDesdeOCorte < kBarras;
            const bool marcada = !cortando && Marcando() && mMarca.coluna.has_value();
            mRotulo->SetIsVisible(marcada);
            if (cortando) {
                DesenharAsBarras(campo, mContasDoCorte, mCortada, 1.0f);
                // A coluna cortada, riscada de cima a baixo.
                const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
                const auto [x0, x1] = Lados(f, mCortada);
                DrawLinhasComponent& l = campo.Linhas();
                const float meio = (x0 + x1) / 2.0f;
                l.Acrescentar(Vector2(meio, f.y), Vector2(meio, f.y + f.h), campo.Cor(200));
                l.Acrescentar(Vector2(x0, f.y), Vector2(x0, f.y + f.h), campo.Cor(70));
                l.Acrescentar(Vector2(x1, f.y), Vector2(x1, f.y + f.h), campo.Cor(70));
                return;
            }
            if (!marcada) return;
            DesenharAsBarras(campo, mContas, *mMarca.coluna, 0.6f);
            // Os lados da marcada, tracejados; com o aluno dentro, ela enche de baixo para cima ate o corte.
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const auto [x0, x1] = Lados(f, *mMarca.coluna);
            DrawLinhasComponent& l = campo.Linhas();
            const float u = std::clamp(mMarca.dentro / kDentro, 0.0f, 1.0f);
            const float alfa = u > 0.0f ? 0.9f : 0.5f;
            const float chao = f.y + f.h;
            for (const float x : {x0, x1}) {
                Tracejado(l, Vector2(x, chao), Vector2(x, f.y), kTraco, 0.0f, 2.0f, ComAlfa(campo.Cor(), alfa));
            }
            if (u > 0.0f) {
                const float topo = chao - f.h * u;
                l.Preencher(Vector2(x0, topo), Vector2(x1, chao), ComAlfa(campo.Cor(), 0.14f));
                l.Acrescentar(Vector2(x0, topo), Vector2(x1, topo), ComAlfa(campo.Cor(), 0.9f));
            }
            mRotulo->GetOwner()->SetPosition(Vector2((x0 + x1) / 2.0f, chao - 106.0f));
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return EmT(Agora(), mUltimo);
        }

    private:
        [[nodiscard]] bool Marcando() const {
            return Agora() >= (mUltimo < 0.0f ? kPrimeiro : mUltimo + kEspera);
        }

        static std::pair<float, float> Lados(const SDL_FRect& f, const int coluna) {
            const float largura = f.w / static_cast<float>(kColunas);
            return {f.x + largura * static_cast<float>(coluna), f.x + largura * static_cast<float>(coluna + 1)};
        }

        static int DoAluno(const Campo& campo) {
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            return Coluna(campo.Centro().x, f.x, f.x + f.w);
        }

        static std::vector<int> Contas(const Campo& campo) {
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            std::vector<float> xs;
            for (const BossProjectile* p : campo.TirosSoltos()) xs.push_back(CentroDe(*p).x);
            return Contar(xs, f.x, f.x + f.w);
        }

        void Cortar(Campo& campo, const int coluna) {
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            for (BossProjectile* p : campo.TirosSoltos()) {
                const Vector2 onde = CentroDe(*p);
                if (Coluna(onde.x, f.x, f.x + f.w) != coluna) continue;
                campo.batalha.Faiscar(onde, Hud::Faisca::Derrubada);
                p->Kill();
            }
            mContasDoCorte = mContas;
            mCortada = coluna;
            mDesdeOCorte = 0.0f;
            Agiu();
            const auto [x0, x1] = Lados(f, coluna);
            mCarimbo.Bater("max", Vector2((x0 + x1) / 2.0f, f.y + f.h - 84.0f), campo.Cor());
            campo.Tocar("toque.wav", 40);
        }

        static void DesenharAsBarras(Campo& campo, const std::vector<int>& contas, const int acesa, const float alfa) {
            DrawLinhasComponent& l = campo.Linhas();
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const int maior = *std::max_element(contas.begin(), contas.end());
            // Em cima da moldura: no fim do campo, ela cobria o pe das barras.
            const float pe = campo.DentroDaMoldura().baixo - 3.0f;
            for (int c = 0; c < kColunas; ++c) {
                const int n = contas[static_cast<std::size_t>(c)];
                const auto [x0, x1] = Lados(f, c);
                const float h = maior > 0 ? kAlturaMaxima * static_cast<float>(n) / static_cast<float>(maior) : 0.0f;
                const Vector2 de(x0 + kFolga, pe - std::max(h, 1.0f));
                const Vector2 ate(x1 - kFolga, pe);
                if (h > 0.0f) l.Preencher(de, ate, ComAlfa(campo.Cor(c == acesa ? 150 : 50), alfa));
                Retangulo(l, de, ate, ComAlfa(campo.Cor(c == acesa ? 255 : 120), alfa));
            }
        }

        Carimbo mCarimbo;
        DrawTextComponent* mRotulo = nullptr;
        /// As contas de agora e a marca.
        std::vector<int> mContas;
        Marca mMarca;
        /// O ultimo corte por conta propria (s do relogio do poder; negativo: nenhum).
        float mUltimo = -1.0f;
        /// O ultimo corte na tela, do aluno ou do IRQ: as contas dele, a coluna e ha quanto tempo (s).
        std::vector<int> mContasDoCorte;
        int mCortada = 0;
        float mDesdeOCorte = kBarras;
    };
}

    std::unique_ptr<Poder> CriarHistograma(Campo& campo) { return std::make_unique<Histograma>(campo); }
}

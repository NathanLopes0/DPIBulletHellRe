//
// A busca binaria (INF 332) valendo na luta: com o foco segurado, o professor procura o aluno no campo, metade
// por vez, e cada metade em que ele nao esta e descartada, com os tiros dela.
//

#include "FocoEmCampo.h"

#include <algorithm>

#include "TirosDoProfessor.h"
#include "../Battle.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF332.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::BuscaBinaria;

    /// A metade descartada fica riscada por tanto (s); os riscos, de quanto em quanto (px).
    constexpr float kVidaDoRisco = 0.4f;
    constexpr float kEntreRiscos = 90.0f;
    /// As divisas do trecho que resta: o traco delas, e quanto do fundo do campo os nomes ficam (px).
    constexpr float kTraco = 14.0f;
    constexpr float kDoFundo = 20.0f;

    class BuscaBinaria final : public PoderDoFoco {
    public:
        explicit BuscaBinaria(Campo& campo) : PoderDoFoco(campo), mLo(campo.Texto(17, 40)), mHi(campo.Texto(17, 40)) {
            mLo->SetText("lo");
            mHi->SetText("hi");
            for (DrawTextComponent* nome : {mLo, mHi}) nome->SetColor(ParaVector3(campo.Cor()));
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const Hud::Caixa f = campo.DentroDaMoldura();
            const auto dentro = [&f](const float x) { return std::clamp(x, f.esquerda, f.direita); };
            if (mRisco < kVidaDoRisco) {
                const float lo = dentro(mFora.lo), hi = dentro(mFora.hi);
                const float alfa = 1.0f - mRisco / kVidaDoRisco;
                l.Preencher(Vector2(lo, f.topo), Vector2(hi, f.baixo), ComAlfa(campo.Cor(46), alfa));
                for (float y = f.topo + kEntreRiscos; y < f.baixo; y += kEntreRiscos) {
                    Grossa(l, Vector2(lo, y), Vector2(hi, y - 0.6f * kEntreRiscos), 3.0f, ComAlfa(campo.Cor(150), alfa));
                }
            }
            // O trecho em que ele ainda procura, enquanto o aluno segura.
            const bool procura = Segurando() && mBusca.Passos() > 0;
            mLo->SetIsVisible(procura);
            mHi->SetIsVisible(procura);
            if (!procura) return;
            const Trecho& resta = mBusca.Resta();
            for (const float x : {dentro(resta.lo), dentro(resta.hi)}) {
                Tracejado(l, Vector2(x, f.topo), Vector2(x, f.baixo), kTraco, 0.0f, 2.0f, campo.Cor(110));
            }
            mLo->GetOwner()->SetPosition(Vector2(dentro(resta.lo) + 16.0f, f.baixo - kDoFundo));
            mHi->GetOwner()->SetPosition(Vector2(dentro(resta.hi) - 16.0f, f.baixo - kDoFundo));
        }

        /// Puxada por uma conexao, o passo e ja, e do campo inteiro.
        void AgirAgora(Campo& campo) override {
            mBusca.Recomecar();
            Procurar(campo);
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override { return {false, mConta.Fracao()}; }

    private:
        void NoFoco(Campo& campo, const float segundos) override {
            mConta.Andar(segundos);
            if (!mConta.Cheia()) return;
            mConta.Esvaziar();
            Procurar(campo);
        }

        void Andar(Campo& /*campo*/, const float deltaTime) override { mRisco += deltaTime; }

        void Procurar(Campo& campo) {
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            mFora = mBusca.Passo(campo.Centro().x, f.x, f.x + f.w);
            mRisco = 0.0f;
            int sumiram = 0;
            for (BossProjectile* p : campo.TirosSoltos()) {
                const Vector2 onde = CentroDoTiro(*p);
                if (!mFora.Tem(onde.x)) continue;
                p->Kill();
                campo.batalha.Faiscar(onde, Hud::Faisca::Dissolvido);
                ++sumiram;
            }
            Carimbar(campo, mBusca.Passos() >= kPassos ? "O(log n)" : "mid");
            campo.Tocar("toque.wav", 40);
            sumiram > 0 ? Agiu() : AgiuEmVao();
        }

        DrawTextComponent* mLo = nullptr;
        DrawTextComponent* mHi = nullptr;
        Aprendizados::Foco::Conta mConta{kPasso};
        Busca mBusca;
        /// A ultima metade descartada, e ha quanto tempo (s).
        Trecho mFora;
        float mRisco = kVidaDoRisco;
    };
}

    std::unique_ptr<Poder> CriarBuscaBinaria(Campo& campo) { return std::make_unique<BuscaBinaria>(campo); }
}

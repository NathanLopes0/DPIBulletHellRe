//
// O DMA (INF 250, o Ricardo) valendo na luta: a estrela vai do professor ao bolso pelo barramento, sozinha -
// a CPU, que e o aluno, nao para o que esta fazendo para ir busca-la.
//

#include "Campo.h"

#include <algorithm>
#include <cstddef>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/ExtraPointItem.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF250.h"

namespace PoderesDoAluno {
namespace {

    /// O barramento: o tracejado da estrela ao aluno, a rapidez com que ele anda (px/s) e quanto o rotulo
    /// fica ao lado da estrela (px).
    constexpr float kTraco = 9.0f;
    constexpr float kAnda = 160.0f;
    constexpr float kRotulo = 34.0f;

    /// O barramento limpo no gasto se ve por tanto (s).
    constexpr float kMostra = 0.4f;

    Vector2 CentroDe(const Actor& quem) {
        const auto* colisor = quem.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : quem.GetPosition();
    }

    class Dma final : public Poder {
    public:
        Dma(Campo& campo, const bool transborda) : mRotulo(campo.Texto(16, 60)), mTransborda(transborda) {
            mRotulo->SetText("DMA");
            mRotulo->SetColor(ParaVector3(campo.Cor()));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mLimpo = std::max(0.0f, mLimpo - deltaTime);
            mVindo.clear();
            for (ExtraPointItem* estrela : AsDele(campo)) {
                auto* corpo = estrela->GetComponent<RigidBodyComponent>();
                if (!corpo) continue;
                corpo->SetVelocity(Aprendizados::Dma::Transferir(estrela->GetPosition(), corpo->GetVelocity(),
                                                                 campo.Centro(), deltaTime));
                mVindo.push_back(estrela->GetPosition());
            }
        }

        void AoPegarPontoExtra(Campo& /*campo*/, bool /*coube*/) override {
            if (!mVindo.empty()) Agiu();
        }

        void AoGastarPontoExtra(Campo& campo) override {
            const Boss* professor = campo.ProfessorMaisPerto(campo.Centro());
            if (!professor) return;
            mDe = campo.Centro();
            mAte = CentroDe(*professor);
            mLimpo = kMostra;
            for (BossProjectile* p : campo.TirosSoltos()) {
                const Vector2 onde = CentroDe(*p);
                if (!Aprendizados::Dma::NoBarramento(onde, mDe, mAte)) continue;
                p->Kill();
                campo.batalha.Faiscar(onde, Hud::Faisca::Dissolvido);
            }
            Agiu();
        }

        void Desenhar(Campo& campo) override {
            if (mLimpo > 0.0f) {
                const float some = mLimpo / kMostra;
                Grossa(campo.Linhas(), mDe, mAte, 2.0f * Aprendizados::Dma::kMeiaFaixa, campo.Cor(static_cast<Uint8>(110.0f * some)));
                Grossa(campo.Linhas(), mDe, mAte, 6.0f, ComAlfa(kAmareloDaEstrela, some));
            }
            mRotulo->SetIsVisible(!mVindo.empty());
            if (mVindo.empty()) return;
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = campo.Centro();
            for (const Vector2& onde : mVindo) {
                Tracejado(l, onde, c, kTraco, campo.Relogio() * kAnda, 3.0f, campo.Cor(150));
                Circulo(l, onde, 20.0f, campo.Cor(200), 16);
            }
            mRotulo->GetOwner()->SetPosition(mVindo.front() + Vector2(mVindo.front().x < c.x ? -kRotulo : kRotulo, 0.0f));
        }

        /// Acesa transferindo; senao, quanto falta da proxima estrela.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& campo) const override {
            if (!mVindo.empty() || mLimpo > 0.0f) return {true, 1.0f};
            return {false, campo.DaProximaEstrela()};
        }

    private:
        /// As estrelas que ele traz: as que cabem no bolso, as mais perto primeiro - com o overflow, todas, que
        /// a que nao cabe transborda. Na dupla, so as que estao mais perto dele que do parceiro que tambem as pega.
        std::vector<ExtraPointItem*> AsDele(const Campo& campo) const {
            const Vector2 c = campo.Centro();
            const Player* outro = campo.batalha.OutroJogador(&campo.aluno);
            const bool divide = outro && outro->CabemNoBolso() > 0;
            std::vector<ExtraPointItem*> dele;
            for (ExtraPointItem* estrela : campo.batalha.EstrelasEmCampo()) {
                if (!estrela || estrela->GetState() != ActorState::Active) continue;
                const Vector2 onde = estrela->GetPosition();
                if (divide && (CentroDoAluno(*outro) - onde).LengthSq() < (c - onde).LengthSq()) continue;
                dele.push_back(estrela);
            }
            std::stable_sort(dele.begin(), dele.end(), [&](const ExtraPointItem* a, const ExtraPointItem* b) {
                return (a->GetPosition() - c).LengthSq() < (b->GetPosition() - c).LengthSq();
            });
            const int cabem = std::max(0, campo.aluno.CabemNoBolso() - campo.aluno.PontosExtras());
            if (!mTransborda && dele.size() > static_cast<std::size_t>(cabem)) dele.resize(static_cast<std::size_t>(cabem));
            return dele;
        }

        DrawTextComponent* mRotulo = nullptr;
        bool mTransborda = false;
        /// Onde estao as que vem, neste quadro.
        std::vector<Vector2> mVindo;
        /// O barramento que o gasto limpou: de onde a onde, e quanto falta para sumir (s).
        Vector2 mDe, mAte;
        float mLimpo = 0.0f;
    };
}

    std::unique_ptr<Poder> CriarDma(Campo& campo, const bool transborda) {
        return std::make_unique<Dma>(campo, transborda);
    }
}

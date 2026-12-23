//
// O despacho dinamico (INF 340, o Luizinho) valendo na luta: com um tiro do professor a ate 90 px, o
// despacho escolhe o metodo pelo tipo de agora - por 1,5 s o aluno e um AlunoComPressa, e o andar() dele
// e 1,35 vez mais rapido; depois, 3 s de Aluno ate poder de novo, no relogio do poder (o cache, S12, a
// encurta). So no embalo (Impulso::Embalo): o toque curto nao gasta a vez. O impulso nao soma com outro: com
// um valendo, o despacho espera.
//

#include "Campo.h"

#include <vector>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF340.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Despacho;

    /// O tipo fica ao lado do aluno, a esquerda (ou a direita, se ali nao cabe): o centro do texto a tanto
    /// (px) do centro dele. Em cima ficam os carimbos dos outros poderes.
    constexpr float kAoLado = 130.0f;
    /// A caixa da classe, como num diagrama: a meia largura e a meia altura (px).
    const Vector2 kCaixa(84.0f, 13.0f);
    /// O carimbo do override, acima do aluno (px).
    constexpr float kAcima = 68.0f;

    class Despacho final : public Poder {
    public:
        explicit Despacho(Campo& campo) : mCarimbo(campo), mTipo(campo.Texto(15, 220)) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            const float t = Agora();
            // Outro poder trocou o impulso no meio da pressa (o overclock nao espera): a pressa acabou, e
            // a espera comeca agora - o rotulo nao fica dizendo AlunoComPressa sem a pressa.
            if (mUltima >= 0.0f && t - mUltima < kPressa && campo.aluno.FatorDoImpulso() != kFator) {
                mUltima = t - kPressa;
            }
            if (!Pode(t, mUltima) || !campo.aluno.Embalado() || campo.aluno.Impulsionado()) return;
            std::vector<Vector2> tiros;
            for (const BossProjectile* p : campo.Perigos()) {
                const auto* colisor = p->GetComponent<CircleColliderComponent>();
                tiros.push_back(colisor ? colisor->GetCenter() : p->GetPosition());
            }
            if (!Perto(campo.Centro(), tiros)) return;
            // O despacho: o tipo de agora e AlunoComPressa, e o andar() e o dele.
            campo.Impulsionar(kPressa, kFator);
            mUltima = t;
            Agiu();
            mCarimbo.Bater("override", campo.Centro() + Vector2(0.0f, -kAcima), kBranco);
        }

        void Desenhar(Campo& campo) override {
            // O tipo do aluno, como numa declaracao: com pressa, aceso; esperando, Aluno apagado; pronto,
            // nada.
            const Aprendizados::Recarga r = EmT(Agora(), mUltima);
            const bool esperando = !r.agindo && mUltima >= 0.0f && !Pode(Agora(), mUltima);
            const bool visivel = r.agindo || esperando;
            mTipo->SetIsVisible(visivel);
            if (!visivel) return;
            const char* texto = r.agindo ? "aluno : AlunoComPressa" : "aluno : Aluno";
            if (texto != mEscrito) {
                mEscrito = texto;
                mTipo->SetText(texto);
                mTipo->SetColor(ParaVector3(r.agindo ? campo.Cor() : campo.Cor(110)));
            }
            const bool cabe = campo.Centro().x - kAoLado - kCaixa.x >= campo.DentroDaMoldura().esquerda;
            const Vector2 onde = campo.Centro() + Vector2(cabe ? -kAoLado : kAoLado, -4.0f);
            mTipo->GetOwner()->SetPosition(onde);
            if (!r.agindo) return;
            DrawLinhasComponent& l = campo.Linhas();
            l.Preencher(onde - kCaixa, onde + kCaixa, campo.Cor(55));
            Retangulo(l, onde - kCaixa, onde + kCaixa, campo.Cor(210));
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return EmT(Agora(), mUltima);
        }

    private:
        Carimbo mCarimbo;
        DrawTextComponent* mTipo = nullptr;
        const char* mEscrito = nullptr;
        /// Quando o despacho trocou o tipo pela ultima vez (relogio do poder); negativo nunca.
        float mUltima = -1.0f;
    };
}

    std::unique_ptr<Poder> CriarDespacho(Campo& campo) { return std::make_unique<Despacho>(campo); }
}

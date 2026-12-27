//
// O sleep() (INF 451, o Goulart) valendo na luta: com o foco segurado, o aluno dorme, e o tempo fica guardado.
// Ao soltar, ele acorda, e por esse mesmo tempo corre e atira em dobro.
//

#include "FocoEmCampo.h"

#include <algorithm>
#include <string>
#include <vector>

#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF451.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Sleep;

    /// A Duvida a mais sai um pouco atras e para o lado da do botao (px): ao lado, seria a do SIMD.
    const Vector2 kAtras(11.0f, 16.0f);
    /// A barra do tempo guardado, e a do que falta de correr, no andar dela em cima do aluno (px).
    constexpr float kBarra = 48.0f;
    constexpr float kGrossura = 4.0f;
    /// O lugar dos z, a direita da barra: a largura, a altura e quanto eles balancam (px).
    constexpr float kZzz = 32.0f;
    constexpr float kAltura = 24.0f;
    constexpr float kBalanca = 2.0f;
    /// Os riscos de quem corre, atras dele (px).
    constexpr int kRiscos = 3;
    constexpr float kRisco = 20.0f;
    constexpr float kAtrasDoAluno = 16.0f;

    class Sleep final : public PoderDoFoco {
    public:
        explicit Sleep(Campo& campo)
            : PoderDoFoco(campo), mZzz(campo.Texto(16, 60)),
              mLugar(campo.Reservar(Campo::Lado::EmCima, kBarra + kZzz, kAltura, Campo::Vez::Sempre)) {
            campo.EmVolta(kAtrasDoAluno + kRisco);
            mZzz->SetColor(ParaVector3(campo.Cor()));
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = campo.Centro();
            const std::optional<Vector2> lugar = campo.Onde(mLugar);
            const bool dorme = lugar && Segurando() && mSono.Guardados() >= kMinimo;
            mZzz->SetIsVisible(dorme);
            if (dorme) {
                // Um z por segundo guardado.
                const std::string z(static_cast<std::size_t>(std::min(3.0f, 1.0f + mSono.Guardados())), 'z');
                if (z != mEscrito) mZzz->SetText(mEscrito = z);
                mZzz->GetOwner()->SetPosition(*lugar + Vector2(0.5f * kBarra, -0.5f * kAltura - kBalanca * Math::Sin(3.0f * campo.Relogio())));
            }
            const float cheia = mCorrendo > 0.0f ? mCorrendo / mDesde : std::min(1.0f, mSono.Guardados() / kMaximo);
            if (lugar && cheia > 0.0f) {
                const Vector2 de = *lugar - Vector2(0.5f * (kBarra + kZzz), 0.5f * (kAltura + kGrossura));
                Retangulo(l, de - Vector2(1.0f, 1.0f), de + Vector2(kBarra + 1.0f, kGrossura + 1.0f), campo.Cor(110));
                l.Preencher(de, de + Vector2(kBarra * cheia, kGrossura), mCorrendo > 0.0f ? kBranco : campo.Cor(220));
            }
            if (mCorrendo <= 0.0f) return;
            const auto* corpo = campo.aluno.GetComponent<RigidBodyComponent>();
            Vector2 rumo = corpo ? corpo->GetVelocity() : Vector2::Zero;
            if (rumo.LengthSq() < 1.0f) return;
            rumo.Normalize();
            const Vector2 lado(-rumo.y, rumo.x);
            for (int k = 0; k < kRiscos; ++k) {
                const Vector2 de = c - rumo * kAtrasDoAluno + lado * (13.0f * static_cast<float>(k - kRiscos / 2));
                Grossa(l, de, de - rumo * kRisco, 2.5f, campo.Cor(170));
            }
        }

        /// O tempo guardado; correndo, aceso, e gastando.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (mCorrendo > 0.0f && !Segurando()) return {true, mCorrendo / mDesde};
            return {false, std::min(1.0f, mSono.Guardados() / kMaximo)};
        }

        /// Encher (as conexoes): mais tempo guardado, que ele corre na proxima vez que soltar o foco.
        void Encher(Campo& /*campo*/, const float fracao) override { mSono.Somar(fracao * kMaximo); }
        [[nodiscard]] bool CabeMais(const Campo& /*campo*/) const override { return mSono.Guardados() < kTeto; }

    private:
        void NoFoco(Campo& /*campo*/, const float segundos) override { mSono.Dormir(segundos); }

        void AoSoltar(Campo& campo) override {
            const float corre = mSono.Acordar();
            if (corre <= 0.0f) return;
            // Um cochilo nao encurta a corrida que ainda vale (nem o Impulsionar, o impulso).
            if (corre > mCorrendo) mCorrendo = mDesde = corre;
            campo.aluno.Impulsionar(corre, kCorre);
            Carimbar(campo, "wake()");
            campo.Tocar("powerup.wav", 50);
            Agiu();
        }

        void Andar(Campo& campo, const float deltaTime) override {
            mCorrendo = std::max(0.0f, mCorrendo - deltaTime);
            const std::vector<PlayerProjectile*> novas = mDuvidas.Novas(campo);
            if (mCorrendo <= 0.0f) return;
            // Uma de cada lado, uma por vez.
            for (const PlayerProjectile* duvida : novas) {
                mLado = -mLado;
                Repetir(campo, *duvida, Vector2(mLado * kAtras.x, kAtras.y));
            }
        }

        DrawTextComponent* mZzz = nullptr;
        Campo::Reserva mLugar;
        std::string mEscrito;
        Sono mSono;
        DuvidasDoBotao mDuvidas;
        /// Quanto falta de correr, de quanto ele comecou (s).
        float mCorrendo = 0.0f;
        float mDesde = 1.0f;
        float mLado = 1.0f;
    };
}

    std::unique_ptr<Poder> CriarSleep(Campo& campo) { return std::make_unique<Sleep>(campo); }
}

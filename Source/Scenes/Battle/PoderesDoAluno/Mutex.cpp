//
// O mutex (INF 310, o Vitor) valendo na luta: depois de um segundo com o foco segurado, o aluno se tranca, e o
// proximo tiro que o acertar nao conta. Usado, o cadeado leva um tempo ate poder trancar de novo.
//

#include "FocoEmCampo.h"

#include <algorithm>

#include "../../../Actors/Player/Player.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF310.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Mutex;

    /// O cadeado, no andar dele em cima do aluno: o corpo e a alca (px).
    constexpr float kLargura = 18.0f;
    constexpr float kAltura = 13.0f;
    constexpr float kAlca = 9.0f;
    /// A regiao critica: o anel em volta do aluno (px).
    constexpr float kRaio = 40.0f;
    constexpr float kClarao = 66.0f;
    /// A barra enche ate aqui na recarga; o resto e o segundo de trancar.
    constexpr float kRecarregado = 0.8f;

    class Mutex final : public PoderDoFoco {
    public:
        explicit Mutex(Campo& campo)
            : PoderDoFoco(campo),
              mLugar(campo.Reservar(Campo::Lado::EmCima, kLargura + 4.0f, kAltura + kAlca + 5.0f, Campo::Vez::Sempre)) {
            campo.EmVolta(kRaio + 3.0f);
        }

        /// Trancado, o acerto espera do lado de fora: nao conta, e o cadeado se abre.
        bool DesfazerOAcerto(Campo& campo) override {
            if (!mTrancado) return false;
            mTrancado = false;
            mFalta = kRecarga;
            mClarao = 0.0f;
            campo.aluno.DefinirInvencivel(false);
            campo.aluno.Proteger(kGraca);
            Carimbar(campo, "unlock()");
            campo.Tocar("destrancou.wav");
            Agiu();
            return true;
        }

        /// Uma recarga curta, e ele tranca de novo.
        [[nodiscard]] bool VoltaLogo() const override { return true; }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = campo.Centro();
            const SDL_Color cor = mTrancado ? kBranco : campo.Cor(mFalta > 0.0f ? 90 : 190);
            // Aberto, a alca fica levantada; trancando, ela desce.
            const float desce = mTrancado ? 1.0f : mConta.Fracao();
            if (const std::optional<Vector2> lugar = campo.Onde(mLugar)) {
                const Vector2 de = *lugar - Vector2(0.5f * kLargura, kAltura), ate = *lugar + Vector2(0.5f * kLargura, 0.0f);
                // O corpo enche com a recarga.
                const float cheio = 1.0f - mFalta / kRecarga;
                l.Preencher(Vector2(de.x, ate.y - kAltura * cheio), ate, ComAlfa(campo.Cor(), mTrancado ? 0.85f : 0.45f));
                Retangulo(l, de, ate, cor);
                const float alto = de.y - kAlca - 4.0f * (1.0f - desce);
                const float x0 = lugar->x - 5.5f, x1 = lugar->x + 5.5f;
                Grossa(l, Vector2(x0, de.y), Vector2(x0, alto), 2.5f, cor);
                Grossa(l, Vector2(x0, alto), Vector2(x1, alto), 2.5f, cor);
                Grossa(l, Vector2(x1, alto), Vector2(x1, alto + kAlca * (0.5f + 0.5f * desce)), 2.5f, cor);
            }
            if (mTrancado) {
                Circulo(l, c, kRaio, campo.Cor(220), 28);
                Circulo(l, c, kRaio + 3.0f, campo.Cor(110), 28);
            } else if (Segurando() && mFalta <= 0.0f) {
                // Fechando em volta dele.
                Circulo(l, c, kRaio + 26.0f * (1.0f - desce), campo.Cor(static_cast<Uint8>(40.0f + 120.0f * desce)), 28);
            }
            if (mClarao < kGraca) Clarao(l, c, kClarao, mClarao / kGraca, campo.Cor());
        }

        /// Trancado, aceso; recarregando ou trancando, enchendo.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (mTrancado) return {true, 1.0f};
            if (mFalta > 0.0f) return {false, kRecarregado * (1.0f - mFalta / kRecarga)};
            return {false, kRecarregado + (1.0f - kRecarregado) * mConta.Fracao()};
        }

        /// Encher (as conexoes): a recarga adianta.
        void Encher(Campo& /*campo*/, const float fracao) override { mFalta = std::max(0.0f, mFalta - fracao * kRecarga); }
        /// So a recarga enche por fora: trancar, so com o foco.
        [[nodiscard]] bool CabeMais(const Campo& /*campo*/) const override { return mFalta > 0.0f; }

    private:
        void NoFoco(Campo& campo, const float segundos) override {
            if (mTrancado || mFalta > 0.0f) return;
            mConta.Andar(segundos);
            if (!mConta.Cheia()) return;
            mConta.Esvaziar();
            mTrancado = true;
            Carimbar(campo, "lock()");
            campo.Tocar("cadeado.wav", 60);
        }

        void AoSoltar(Campo& /*campo*/) override {
            mConta.Esvaziar();
            mTrancado = false;
        }

        void Andar(Campo& /*campo*/, const float deltaTime) override {
            mFalta = std::max(0.0f, mFalta - deltaTime);
            mClarao += deltaTime;
        }

        Campo::Reserva mLugar;
        Aprendizados::Foco::Conta mConta{kTranca};
        bool mTrancado = false;
        /// Quanto falta para poder trancar de novo (s).
        float mFalta = 0.0f;
        float mClarao = kGraca;
    };
}

    std::unique_ptr<Poder> CriarMutex(Campo& campo) { return std::make_unique<Mutex>(campo); }
}

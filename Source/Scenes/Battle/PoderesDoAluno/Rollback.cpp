//
// O ROLLBACK (INF 220, o Thiago) valendo na luta: BEGIN, uma transacao em volta do aluno; no fim, se a
// nota caiu, ela volta ao que era.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>

#include "../Battle.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF220.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Rollback;

    /// O ROLLBACK: o anel verde que fecha no aluno (s), num clarao (px).
    constexpr float kVidaDaVolta = 0.5f;
    constexpr float kClarao = 80.0f;
    /// Os cantos do bloco aberto: o braco e a grossura (px).
    constexpr float kBraco = 13.0f;
    constexpr float kGrossura = 3.0f;

    class Rollback final : public Poder {
    public:
        explicit Rollback(Campo& campo) : mCarimbo(campo) { campo.EmVolta(kMeiaMoldura); }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            if (mVolta >= 0.0f) {
                mVolta += deltaTime;
                if (mVolta > kVidaDaVolta) mVolta = -1.0f;
            }
            const float t = Agora();
            const int vezes = kRitmo.Vezes(t);
            if (vezes > mVezes) {
                mVezes = vezes;
                if (!mAberta) Abrir(campo);
            }
            if (mAberta && !kRitmo.Agindo(t)) {
                campo.batalha.DeixarPendencia(nullptr, this);
                Fechar(campo);
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = campo.Centro();
            if (mAberta) {
                // O bloco aberto: a moldura tracejada, andando, que encolhe ate o fim da transacao.
                const float meia = kMeiaMoldura * (0.6f + 0.4f * Resta(Agora()));
                const SDL_Color cor = campo.Cor(230);
                const float fase = std::fmod(Agora() * 40.0f, 2.0f * kTraco);
                for (float d = -meia - fase; d < meia; d += 2.0f * kTraco) {
                    const float a = std::max(-meia, d);
                    const float z = std::min(meia, d + kTraco);
                    if (z <= a) continue;
                    l.Acrescentar(c + Vector2(a, -meia), c + Vector2(z, -meia), cor);
                    l.Acrescentar(c + Vector2(a, meia), c + Vector2(z, meia), cor);
                    l.Acrescentar(c + Vector2(-meia, a), c + Vector2(-meia, z), cor);
                    l.Acrescentar(c + Vector2(meia, a), c + Vector2(meia, z), cor);
                }
                for (const float x : {-1.0f, 1.0f}) {
                    for (const float y : {-1.0f, 1.0f}) {
                        const Vector2 canto = c + Vector2(x * meia, y * meia);
                        Grossa(l, canto, canto - Vector2(x * kBraco, 0.0f), kGrossura, campo.Cor());
                        Grossa(l, canto, canto - Vector2(0.0f, y * kBraco), kGrossura, campo.Cor());
                    }
                }
            }
            if (mVolta >= 0.0f) {
                const float u = mVolta / kVidaDaVolta;
                Circulo(l, c, kMeiaMoldura * (1.6f - u), ComAlfa(kVerde, 1.0f - u), 24);
                Clarao(l, c, kClarao, u, kVerde);
            }
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        Carimbo mCarimbo;
        int mVezes = 0;
        bool mAberta = false;
        Nota::Conta::Marca mMarca;
        float mVolta = -1.0f;

        /// BEGIN: a nota de agora e o ponto de volta. Se a fase que decide acabar antes do fim, a
        /// transacao fecha la (Battle::FecharPendencias): a nota que decide ja e a certa.
        void Abrir(Campo& campo) {
            mMarca = campo.batalha.MarcarNota();
            mAberta = true;
            campo.batalha.DeixarPendencia([this, &campo] { Fechar(campo); }, this);
            mCarimbo.Bater("BEGIN", campo.LugarDoCarimbo(kMeiaMoldura + 16.0f), campo.Cor());
        }

        /// O fim: ROLLBACK se a nota caiu, COMMIT se nao.
        void Fechar(Campo& campo) {
            if (!mAberta) return;
            mAberta = false;
            const bool voltou = campo.batalha.DesfazerNota(mMarca);
            mCarimbo.Bater(voltou ? "ROLLBACK" : "COMMIT", campo.LugarDoCarimbo(kMeiaMoldura + 16.0f),
                           voltou ? kVerde : campo.Cor());
            if (!voltou) return;
            Agiu();
            mVolta = 0.0f;
            campo.Tocar("destrancou.wav");
        }
    };
}

    std::unique_ptr<Poder> CriarRollback(Campo& campo) { return std::make_unique<Rollback>(campo); }
}

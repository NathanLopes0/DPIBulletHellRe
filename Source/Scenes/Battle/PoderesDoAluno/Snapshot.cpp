//
// O snapshot (INF 451, o Goulart) valendo na luta: a VM guarda um ponto; o acerto restaura.
//

#include "Campo.h"

#include <algorithm>
#include <deque>
#include <string>
#include <vector>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF451.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Snapshot;

    /// A onda do reboot abre neste tempo (s).
    constexpr float kAberturaDoReboot = 0.25f;
    /// O titulo da janela da VM, acima do centro dela (px).
    constexpr float kAlturaDoTitulo = -47.0f;

    class Snapshot final : public Poder {
    public:
        explicit Snapshot(Campo& campo) : mCarimbo(campo), mTitulo(campo.Texto(12, 140)) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            mEsperaDaVm = std::max(0.0f, mEsperaDaVm - deltaTime);
            campo.restaurando = mRestaurando >= 0.0f;
            campo.tituloDaVm.reset();
            if (mCentroDoSnapshot) campo.tituloDaVm = *mCentroDoSnapshot + Vector2(0.0f, kAlturaDoTitulo);
            if (mRestaurando >= 0.0f) {
                Restaurar(campo, deltaTime);
                return;
            }

            // O reboot abre do snapshot e apaga, com o efeito dele, os tiros que alcanca (V3).
            if (mReboot >= 0.0f) {
                mReboot += deltaTime;
                const float raio = kRaioDoReboot * std::min(1.0f, mReboot / kAberturaDoReboot);
                if (ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis()) {
                    for (const auto& p : gerente->GetBossProjectiles()) {
                        if (!p || p->Enfeite() || p->GetState() != ActorState::Active) continue;
                        if ((p->GetPosition() - mCentroDoReboot).Length() > raio) continue;
                        const Vector2 onde = p->GetPosition();
                        p->Kill();
                        campo.batalha.Faiscar(onde, Hud::Faisca::Dissolvido);
                    }
                }
                if (mReboot >= kAberturaDoReboot + 0.15f) mReboot = -1.0f;
            }

            // Sao: sem levar tiro ha um tempo (AoSerAcertado zera).
            mSao += deltaTime;
            if (mEsperaDaVm <= 0.0f && mSao >= kIntervalo) {
                mSnapshot = campo.aluno.GetPosition();
                mCentroDoSnapshot = campo.Centro();
                ++mSnapshots;
                mSao = 0.0f;
                mRastro.clear();
                mRastro.push_back(*mSnapshot);
                mPassoDoRastro = 0.0f;
            }

            // O caminho desde o snapshot: e por ele que a restauracao puxa o aluno de volta.
            if (!mSnapshot) return;
            mPassoDoRastro += deltaTime;
            if (mPassoDoRastro >= kPassoDoRastro) {
                mPassoDoRastro = 0.0f;
                mRastro.push_back(campo.aluno.GetPosition());
                // Cheio: sai o mais velho depois do proprio snapshot, que fica.
                if (static_cast<int>(mRastro.size()) > kPontosDoRastro) mRastro.erase(mRastro.begin() + 1);
            }
        }

        bool DesfazerOAcerto(Campo& campo) override {
            // Ja voltando: a VM esta restaurando, e o que encostar no caminho nao conta.
            if (mRestaurando >= 0.0f) return true;
            if (!mSnapshot) return false;

            mVolta.clear();
            mVolta.push_back(campo.aluno.GetPosition());
            for (auto it = mRastro.rbegin(); it != mRastro.rend(); ++it) mVolta.push_back(*it);
            mVolta.push_back(*mSnapshot);
            mRestaurando = 0.0f;
            campo.restaurando = true;
            Agiu();
            campo.Avisar(Campo::Feito::Restaurou, campo.Centro());
            // O acerto nao houve: sem o pisca de quem apanhou (Colisoes ja o ligou), so a protecao da
            // volta e um pouco depois dela.
            campo.aluno.DefinirInvencivel(false);
            campo.aluno.Proteger(kRestaurar + kGraca);
            campo.Tocar("destrancou.wav");
            return true;
        }

        void AoSerAcertado(Campo& /*campo*/) override { mSao = 0.0f; }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const bool janela = mCentroDoSnapshot.has_value();
            if (janela) {
                // A janela da VM parada no campo: a moldura, a barra de titulo e o aluno em contorno
                // dentro. Restaurando, a barra de titulo e a de progresso: enche de verde, e o titulo
                // diz quanto.
                const Vector2 c = *mCentroDoSnapshot;
                const Vector2 de = c + Vector2(-25.0f, -36.0f);
                const Vector2 ate = c + Vector2(25.0f, 26.0f);
                const bool restaurando = mRestaurando >= 0.0f;
                const float u = restaurando ? std::min(1.0f, mRestaurando / kRestaurar) : 0.0f;
                const SDL_Color moldura = restaurando ? kVerde : campo.Cor(220);
                if (restaurando) {
                    // O caminho de volta, por onde a VM o puxa.
                    for (size_t i = 1; i < mVolta.size(); ++i) l.Acrescentar(mVolta[i - 1], mVolta[i], ComAlfa(kVerde, 0.6f));
                    l.Preencher(de, Vector2(ate.x, de.y + 10.0f), ComAlfa(kVerde, 0.2f));
                    l.Preencher(de, Vector2(de.x + 50.0f * u, de.y + 10.0f), ComAlfa(kVerde, 0.85f));
                } else {
                    l.Preencher(de, Vector2(ate.x, de.y + 10.0f), campo.Cor(70));
                }
                l.Preencher(Vector2(de.x, de.y + 10.0f), ate, campo.Cor(22));
                Retangulo(l, de, ate, moldura);
                l.Acrescentar(Vector2(de.x, de.y + 10.0f), Vector2(ate.x, de.y + 10.0f), moldura);
                // O 'x' de fechar, no canto da barra.
                const Vector2 x = Vector2(ate.x - 6.0f, de.y + 5.0f);
                l.Acrescentar(x + Vector2(-2.5f, -2.5f), x + Vector2(2.5f, 2.5f), ComAlfa(kBranco, 0.8f));
                l.Acrescentar(x + Vector2(-2.5f, 2.5f), x + Vector2(2.5f, -2.5f), ComAlfa(kBranco, 0.8f));
                Contorno(l, c + Vector2(0.0f, 2.0f), restaurando ? kVerde : campo.Cor(170));
                mTitulo->SetText(restaurando ? "restaurando... " + std::to_string(static_cast<int>(u * 100.0f)) + "%"
                                             : "aluno · snapshot " + std::to_string(mSnapshots));
                mTitulo->SetColor(ParaVector3(restaurando ? kVerde : kBranco));
                mTitulo->GetOwner()->SetPosition(c + Vector2(0.0f, kAlturaDoTitulo));
            }
            mTitulo->SetIsVisible(janela);

            // O reboot: a onda pequena em volta de onde ele chegou.
            if (mReboot >= 0.0f) {
                const float u = std::min(1.0f, mReboot / kAberturaDoReboot);
                Circulo(l, mCentroDoReboot, kRaioDoReboot * u, ComAlfa(kVerde, 1.0f - 0.6f * u), 24);
                Circulo(l, mCentroDoReboot, kRaioDoReboot * u * 0.8f, ComAlfa(kBranco, 0.5f * (1.0f - u)), 24);
            }
        }

        /// Com um snapshot guardado, acesa e cheia; sem, enchendo ate o proximo: os 5 s sao e a
        /// espera da VM.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (mSnapshot || mRestaurando >= 0.0f) return {true, 1.0f};
            const float sao = std::min(1.0f, mSao / kIntervalo);
            const float vm = 1.0f - std::min(1.0f, mEsperaDaVm / kEspera);
            return {false, std::min(sao, vm)};
        }

        /// Encher (a redundancia, S12): os segundos sao e a espera da VM andam mais.
        void Encher(Campo& /*campo*/, const float fracao) override {
            if (mSnapshot || mRestaurando >= 0.0f) return;
            mSao = std::min(kIntervalo, mSao + fracao * kIntervalo);
            mEsperaDaVm = std::max(0.0f, mEsperaDaVm - fracao * kEspera);
        }

    private:
        Carimbo mCarimbo;
        DrawTextComponent* mTitulo = nullptr;
        float mSao = 0.0f;
        float mEsperaDaVm = 0.0f;
        std::optional<Vector2> mSnapshot;   ///< a posicao do aluno (Actor) no snapshot
        std::optional<Vector2> mCentroDoSnapshot;
        int mSnapshots = 0;
        std::deque<Vector2> mRastro;
        float mPassoDoRastro = 0.0f;
        float mRestaurando = -1.0f;         ///< >= 0: a volta pelo rastro esta em curso
        std::vector<Vector2> mVolta;
        float mReboot = -1.0f;              ///< >= 0: a onda do reboot abrindo
        Vector2 mCentroDoReboot;

        void Restaurar(Campo& campo, const float deltaTime) {
            mRestaurando += deltaTime;
            const float u = std::min(1.0f, mRestaurando / kRestaurar);
            // Pelo caminho que fez, de tras para frente.
            const float i = u * static_cast<float>(mVolta.size() - 1);
            const size_t a = std::min(mVolta.size() - 1, static_cast<size_t>(i));
            const size_t b = std::min(mVolta.size() - 1, a + 1);
            const float f = i - static_cast<float>(a);
            campo.aluno.SetPosition(mVolta[a] + (mVolta[b] - mVolta[a]) * f);
            if (auto* corpo = campo.aluno.GetComponent<RigidBodyComponent>()) corpo->SetVelocity(Vector2::Zero);
            if (u < 1.0f) return;

            // Chegou: o snapshot foi usado, a VM leva um tempo para tirar outro, e o reboot apaga os
            // tiros em volta.
            const Vector2 centro = mCentroDoSnapshot.value_or(campo.Centro());
            campo.aluno.SetPosition(*mSnapshot);
            mRestaurando = -1.0f;
            campo.restaurando = false;
            mSnapshot.reset();
            mCentroDoSnapshot.reset();
            campo.tituloDaVm.reset();
            mRastro.clear();
            mVolta.clear();
            mSao = 0.0f;
            mEsperaDaVm = kEspera;
            mCarimbo.Bater("restaurado", centro + Vector2(0.0f, -48.0f), kVerde);
            mReboot = 0.0f;
            mCentroDoReboot = centro;
        }
    };
}

    std::unique_ptr<Poder> CriarSnapshot(Campo& campo) { return std::make_unique<Snapshot>(campo); }
}

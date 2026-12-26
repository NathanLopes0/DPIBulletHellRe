//
// A amostragem (INF 425, o Daniel) valendo na luta: com o foco segurado, os tiros mais perto do aluno entram na
// amostra, um por vez. Ao soltar, os que ela escolheu viram Duvidas, no professor.
//

#include "FocoEmCampo.h"

#include <algorithm>
#include <string>
#include <vector>

#include "TirosDoProfessor.h"
#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF425.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Amostragem;

    /// O circulo em volta de cada um da amostra: quanto maior que o tiro; e a altura do "n = k" em cima do aluno
    /// (px).
    constexpr float kFolga = 6.0f;
    constexpr float kLargura = 60.0f;
    constexpr float kAltura = 16.0f;

    class Amostragem final : public PoderDoFoco {
    public:
        explicit Amostragem(Campo& campo)
            : PoderDoFoco(campo), mTexto(campo.Texto(17, 80)),
              mLugar(campo.Reservar(Campo::Lado::EmCima, kLargura, kAltura, Campo::Vez::Sempre)) {
            mTexto->SetColor(ParaVector3(campo.Cor()));
        }

        void Desenhar(Campo& campo) override {
            const std::vector<BossProjectile*> amostra = DaAmostra(campo);
            DrawLinhasComponent& l = campo.Linhas();
            for (const BossProjectile* p : amostra) {
                const Vector2 onde = CentroDoTiro(*p);
                const float raio = RaioDoTiro(*p) + kFolga;
                Circulo(l, onde, raio, campo.Cor(230), 14);
                Circulo(l, onde, raio + 1.5f, campo.Cor(140), 14);
            }
            // n = k, em cima do aluno, enquanto ele escolhe.
            const std::optional<Vector2> lugar = campo.Onde(mLugar);
            const bool mostra = Segurando() && !amostra.empty() && lugar;
            mTexto->SetIsVisible(mostra);
            if (!mostra) return;
            const std::string n = "n = " + std::to_string(amostra.size());
            if (n != mEscrito) mTexto->SetText(mEscrito = n);
            mTexto->GetOwner()->SetPosition(*lugar - Vector2(0.0f, 0.5f * kAltura));
        }

        /// Puxada por uma conexao, os mais perto viram Duvidas ja.
        void AgirAgora(Campo& campo) override { Trocar(campo, campo.TirosEmVolta(kAlcance, kMaximo)); }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return {false, static_cast<float>(mAmostra.size()) / static_cast<float>(kMaximo)};
        }

    private:
        void NoFoco(Campo& campo, const float segundos) override {
            if (static_cast<int>(mAmostra.size()) >= kMaximo) return;
            mConta.Andar(segundos);
            if (!mConta.Cheia()) return;
            const float t = campo.Relogio();
            for (const BossProjectile* p : campo.TirosEmVolta(kAlcance)) {
                if (Escolhido(*p, t)) continue;
                mConta.Esvaziar();
                mAmostra.emplace_back(*p, t);
                return;
            }
        }

        void AoSoltar(Campo& campo) override {
            mConta.Esvaziar();
            Trocar(campo, DaAmostra(campo));
            mAmostra.clear();
        }

        /// Os que sairam do campo, ou que outro apagou, saem da amostra.
        void Andar(Campo& campo, const float /*deltaTime*/) override {
            if (mAmostra.empty()) return;
            const float t = campo.Relogio();
            std::vector<Lembrado> ainda;
            for (const BossProjectile* p : DaAmostra(campo)) ainda.emplace_back(*p, t);
            mAmostra.swap(ainda);
        }

        void Trocar(Campo& campo, const std::vector<BossProjectile*>& tiros) {
            if (tiros.empty()) return;
            for (BossProjectile* p : tiros) {
                const Vector2 onde = CentroDoTiro(*p);
                p->Kill();
                campo.batalha.Faiscar(onde, Hud::Faisca::Dissolvido);
                campo.aluno.DispararExtra(onde, campo.RumoAoProfessor(onde));
            }
            Carimbar(campo, "n = " + std::to_string(tiros.size()));
            campo.Tocar("toque.wav", 45);
            Agiu();
        }

        [[nodiscard]] bool Escolhido(const BossProjectile& p, const float t) const {
            return std::any_of(mAmostra.begin(), mAmostra.end(), [&](const Lembrado& q) { return q.E(p, t); });
        }

        [[nodiscard]] std::vector<BossProjectile*> DaAmostra(const Campo& campo) const {
            std::vector<BossProjectile*> dela;
            if (mAmostra.empty()) return dela;
            const float t = campo.Relogio();
            for (BossProjectile* p : campo.TirosSoltos()) {
                if (Escolhido(*p, t)) dela.push_back(p);
            }
            return dela;
        }

        DrawTextComponent* mTexto = nullptr;
        Campo::Reserva mLugar;
        std::string mEscrito;
        Aprendizados::Foco::Conta mConta{kEntre};
        std::vector<Lembrado> mAmostra;
    };
}

    std::unique_ptr<Poder> CriarAmostragem(Campo& campo) { return std::make_unique<Amostragem>(campo); }
}

//
// O code freeze (INF 221, a Maria Lucia) valendo na luta: com o foco segurado, nada mais muda perto do prazo -
// os tiros em volta do aluno param. No lancamento, eles quebram.
//

#include "FocoEmCampo.h"

#include <algorithm>
#include <utility>
#include <vector>

#include "TirosDoProfessor.h"
#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF221.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::CodeFreeze;

    /// Os cristais na borda da area: quantos, e o tamanho (px). O de cada tiro parado passa tanto dele (px).
    constexpr int kCristais = 6;
    constexpr float kCristal = 7.0f;
    constexpr float kNoTiro = 11.0f;
    /// O tiro parado que chega a tanto (px) de acertar o aluno quebra antes.
    constexpr float kFolga = 4.0f;
    /// Os ultimos s antes de quebrar: os cristais tremem.
    constexpr float kTremendo = 0.4f;

    /// Um cristal de gelo: tres riscos cruzados.
    void Cristal(DrawLinhasComponent& l, const Vector2 onde, const float tamanho, const float giro, const SDL_Color cor) {
        for (int r = 0; r < 3; ++r) {
            const float a = Math::Pi * static_cast<float>(r) / 3.0f + giro;
            const Vector2 d = Vector2(Math::Cos(a), Math::Sin(a)) * tamanho;
            l.Acrescentar(onde - d, onde + d, cor);
        }
    }

    class CodeFreeze final : public PoderDoFoco {
    public:
        explicit CodeFreeze(Campo& campo) : PoderDoFoco(campo) { campo.EmVolta(kRaio + kCristal); }

        /// Parado, o tiro nao acerta: o que o aluno encosta quebra.
        void AntesDasColisoes(Campo& campo) override {
            if (mResta <= 0.0f) return;
            const auto* colisor = campo.aluno.GetComponent<CircleColliderComponent>();
            const float raio = (colisor ? colisor->GetRadius() : 0.0f) + kFolga;
            const Vector2 c = campo.Centro();
            for (BossProjectile* p : Dentro(campo, kRaio * mArea.Quanto())) {
                if ((CentroDoTiro(*p) - c).Length() <= raio + RaioDoTiro(*p)) Quebrar(campo, *p);
            }
        }

        void Desenhar(Campo& campo) override {
            const float u = mArea.Quanto();
            if (u <= 0.0f) return;
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = campo.Centro();
            const float raio = kRaio * u;
            Circulo(l, c, raio, ComAlfa(campo.Cor(170), u), 40);
            Circulo(l, c, raio - 2.0f, ComAlfa(campo.Cor(80), u), 40);
            const SDL_Color gelo = ComAlfa(kBranco, 0.8f * u);
            const float treme = mResta > 0.0f && mResta < kTremendo ? 0.25f * Math::Sin(60.0f * campo.Relogio()) : 0.0f;
            for (int k = 0; k < kCristais; ++k) {
                const float a = Math::TwoPi * static_cast<float>(k) / static_cast<float>(kCristais);
                Cristal(l, c + Vector2(Math::Cos(a), Math::Sin(a)) * raio, kCristal, a + treme, gelo);
            }
            if (mResta <= 0.0f) return;
            for (const BossProjectile* p : Dentro(campo, raio)) Cristal(l, CentroDoTiro(*p), RaioDoTiro(*p) + kNoTiro, treme, gelo);
        }

        /// Puxado por uma conexao, congela na hora, mesmo com o foco solto, e sem gastar a vez dele.
        void AgirAgora(Campo& campo) override {
            if (mResta > 0.0f) return;
            Congelar(campo, true);
        }

        /// Aceso enquanto vale; depois, recarregando.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (mResta > 0.0f) return {true, mResta / kDura};
            return {false, 1.0f - mFalta / kRecarga};
        }

        void Encher(Campo& /*campo*/, const float fracao) override { mFalta = std::max(0.0f, mFalta - fracao * kRecarga); }

    private:
        void NoFoco(Campo& /*campo*/, const float segundos) override { mPassou = segundos; }

        void Andar(Campo& campo, const float deltaTime) override {
            // Com o modo kernel, a recarga corre mais depressa no foco.
            const float passou = std::max(deltaTime, std::exchange(mPassou, 0.0f));
            if (mResta > 0.0f) {
                mResta -= deltaTime;
                if (mResta <= 0.0f || (!mSozinho && !Segurando())) Lancar(campo);
            } else {
                mFalta = std::max(0.0f, mFalta - passou);
                // Sem tiro nenhum por perto, a vez dele espera.
                if (mFalta <= 0.0f && Segurando() && !Dentro(campo, kRaio).empty()) Congelar(campo, false);
            }
            mArea.Andar(mResta > 0.0f, deltaTime);
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (gerente && mResta > 0.0f) gerente->FrearEmVolta(campo.Centro(), kRaio * mArea.Quanto(), 0.0f);
        }

        void Congelar(Campo& campo, const bool sozinho) {
            mResta = kDura;
            mSozinho = sozinho;
            Carimbar(campo, "freeze");
            campo.Tocar("cadeado.wav", 45);
            Agiu();
        }

        /// O prazo acabou: os parados quebram.
        void Lancar(Campo& campo) {
            for (BossProjectile* p : Dentro(campo, kRaio * mArea.Quanto())) Quebrar(campo, *p);
            mResta = 0.0f;
            if (!mSozinho) mFalta = kRecarga;
            Carimbar(campo, "release");
            campo.Tocar("destrancou.wav", 60);
        }

        static void Quebrar(const Campo& campo, BossProjectile& tiro) {
            campo.batalha.Faiscar(CentroDoTiro(tiro), Hud::Faisca::Dissolvido);
            tiro.Kill();
        }

        /// Os tiros a ate 'raio' px do aluno: os que param, pela mesma conta do freio.
        [[nodiscard]] static std::vector<BossProjectile*> Dentro(const Campo& campo, const float raio) {
            const Vector2 c = campo.Centro();
            std::vector<BossProjectile*> dentro;
            for (BossProjectile* p : campo.TirosSoltos()) {
                if (p->Classe() >= 0 && p->Classe() == campo.aluno.Classe()) continue;
                if ((p->GetPosition() - c).LengthSq() <= raio * raio) dentro.push_back(p);
            }
            return dentro;
        }

        Aprendizados::Foco::Abertura mArea{kAbre};
        /// Quanto falta para quebrar, e para poder congelar de novo (s).
        float mResta = 0.0f;
        float mFalta = 0.0f;
        /// Congelou por uma conexao: soltar o foco nao o quebra antes, e a recarga dele nao se gasta.
        bool mSozinho = false;
        /// Quanto da recarga passou neste quadro com o foco segurado (s).
        float mPassou = 0.0f;
    };
}

    std::unique_ptr<Poder> CriarCodeFreeze(Campo& campo) { return std::make_unique<CodeFreeze>(campo); }
}

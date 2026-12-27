//
// A arvore AVL (INF 213, o Salles) valendo na luta: os raspoes pesam para o lado em que o tiro passou; com
// dois a mais de um lado, a arvore gira - os tiros em volta do aluno dao meia-volta nele e saem para longe.
//

#include "Campo.h"
#include "TirosDoProfessor.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF213.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Avl;

    /// O peso ao lado do aluno: entre um e outro, e o raio (px).
    constexpr float kEntrePesos = 12.0f;
    constexpr float kPeso = 4.5f;
    /// Os que cabem de cada lado, com a folga (px).
    constexpr float kLargura = 2.0f * kPeso + kEntrePesos * static_cast<float>(kLimite - 1) + 5.0f;
    /// O no em volta de cada tiro que gira (px).
    constexpr float kNo = 15.0f;

    class Avl final : public Poder {
    public:
        explicit Avl(Campo& campo)
            : mCarimbo(campo), mEsquerda(campo.Reservar(Campo::Lado::AEsquerda, kLargura, 2.0f * kPeso, Campo::Vez::Sempre)),
              mDireita(campo.Reservar(Campo::Lado::ADireita, kLargura, 2.0f * kPeso, Campo::Vez::Sempre)) {}

        void AoRaspar(Campo& /*campo*/, const BossProjectile& /*tiro*/, const Aprendizados::Raspoes::TiroRente& rente) override {
            // Desequilibrada, ela espera a rotacao: outro raspao so pesa na arvore ja balanceada.
            if (mGiro == 0) mGiro = mFator.Pesar(rente.Lado());
        }

        void ComecarDeUm() override { mFator.ComecarDeUm(); }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            mFator.Andar(deltaTime);
            if (!mNos.empty()) {
                mDesde += deltaTime;
                if (mDesde >= kGira) Soltar(campo);
            } else if (mGiro != 0) {
                Rodar(campo);
            }
        }

        /// Antes das colisoes: cada um no lugar dele da volta, em torno de onde o aluno esta agora.
        void AntesDasColisoes(Campo& campo) override {
            if (mNos.empty()) return;
            const Vector2 aluno = campo.Centro();
            for (BossProjectile* p : campo.TirosSoltos()) {
                const No* no = Achar(*p, campo.Relogio());
                if (!no) continue;
                const Vector2 onde = aluno + Girar(no->desvio, mLado, mDesde / kGira);
                if (EmCimaDoColega(campo, onde)) {
                    campo.batalha.Faiscar(CentroDoTiro(*p), Hud::Faisca::Dissolvido);
                    p->Kill();
                    continue;
                }
                p->SetPosition(p->GetPosition() + (onde - CentroDoTiro(*p)));
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 aluno = campo.Centro();
            // Os pesos do lado em que ela pende.
            const int fator = mFator.Quanto();
            const float lado = fator < 0 ? -1.0f : 1.0f;
            const std::optional<Vector2> lugar = campo.Onde(fator < 0 ? mEsquerda : mDireita);
            for (int k = 0; lugar && k < std::abs(fator); ++k) {
                Disco(l, *lugar + Vector2(lado * (kPeso + kEntrePesos * static_cast<float>(k)), 0.0f), kPeso, campo.Cor(230));
            }
            // Girando: o aluno e a raiz, e cada tiro, um no preso nela por um galho.
            for (const No& no : mNos) {
                const Vector2 onde = Girar(no.desvio, mLado, mDesde / kGira);
                l.Acrescentar(aluno, aluno + onde, campo.Cor(120));
                Circulo(l, aluno + onde, kNo, campo.Cor(220), 12);
            }
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return mGiro != 0 ? Aprendizados::Recarga{false, 1.0f} : mFator.NaGrade();
        }

    private:
        struct No {
            Lembrado quem;
            /// Onde ele estava, a partir do centro do aluno, quando a rotacao comecou.
            Vector2 desvio;
        };

        [[nodiscard]] const No* Achar(const BossProjectile& p, const float agora) const {
            const auto no = std::find_if(mNos.begin(), mNos.end(), [&](const No& n) { return n.quem.E(p, agora); });
            return no != mNos.end() ? &*no : nullptr;
        }

        /// Se quem gira passaria pelo outro aluno: ele nao pediu a volta.
        static bool EmCimaDoColega(const Campo& campo, const Vector2 onde) {
            return std::any_of(campo.batalha.Jogadores().begin(), campo.batalha.Jogadores().end(), [&](const Player* p) {
                return p && p != &campo.aluno && (CentroDoAluno(*p) - onde).LengthSq() < kFolga * kFolga;
            });
        }

        void Rodar(Campo& campo) {
            const Vector2 aluno = campo.Centro();
            for (BossProjectile* p : campo.TirosEmVolta(kAlcance)) {
                p->DescartarMotion();
                mNos.push_back({Lembrado(*p, campo.Relogio()), CentroDoTiro(*p) - aluno});
            }
            // Sem nenhum tiro perto, ela espera um.
            if (mNos.empty()) return;
            mLado = mGiro;
            mGiro = 0;
            mDesde = 0.0f;
            mFator.Girou();
            Agiu();
            mCarimbo.Bater(mLado < 0 ? "rotação à esquerda" : "rotação à direita", campo.LugarDoCarimbo(), campo.Cor());
            campo.Tocar("toque.wav", 40);
        }

        /// Balanceou: cada um segue para longe do aluno, de onde parou.
        void Soltar(Campo& campo) {
            const Vector2 aluno = campo.Centro();
            for (BossProjectile* p : campo.TirosSoltos()) {
                if (!Achar(*p, campo.Relogio())) continue;
                Vector2 rumo = CentroDoTiro(*p) - aluno;
                if (rumo.LengthSq() < 1.0f) rumo = Vector2(0.0f, -1.0f);
                rumo.Normalize();
                Desviar(*p, rumo * std::max(kSai, VelocidadeDoTiro(*p).Length()));
            }
            mNos.clear();
        }

        Carimbo mCarimbo;
        Campo::Reserva mEsquerda;
        Campo::Reserva mDireita;
        Fator mFator;
        /// Para que lado ela vai girar (Fator::Pesar); zero, balanceada.
        int mGiro = 0;
        /// A rotacao de agora: quem gira, para que lado, e ha quanto tempo (s).
        std::vector<No> mNos;
        int mLado = 0;
        float mDesde = 0.0f;
    };
}

    std::unique_ptr<Poder> CriarAvl(Campo& campo) { return std::make_unique<Avl>(campo); }
}

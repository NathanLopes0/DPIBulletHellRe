//
// O nao-determinismo (INF 331, o Vladimir) valendo na luta: a cada 12 s, por 2 s, o aluno esta em dois
// estados - ele e o espelho dele, do outro lado do campo, que anda espelhado e atira junto. Levar tiro
// rejeita o ramo dele: o acerto nao conta, e ele segue no do espelho. O espelho que leva tiro so some.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_set>
#include <utility>
#include <vector>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF331.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::NaoDeterminismo;

    /// Depois do salto para o ramo do espelho, a protecao curta (s): o tiro que encostou nao acerta de
    /// novo no quadro seguinte.
    constexpr float kProtecao = 0.5f;
    /// O x do ramo rejeitado e o circulo duplo da aceitacao somem neste tempo (s).
    constexpr float kVidaDaMarca = 0.5f;
    /// Perto assim (px), a seta do ramo nao cabe e nao se desenha.
    constexpr float kSetaMinima = 60.0f;

    class NaoDeterminismo final : public Poder {
    public:
        explicit NaoDeterminismo(Campo& campo)
            : mCarimbo(campo), mEpsilon(campo.Texto(16, 30)), mQ1(campo.Texto(12, 30)), mQ2(campo.Texto(12, 30)) {
            mEpsilon->SetText("ε");
            mQ1->SetText("q1");
            mQ2->SetText("q2");
            for (DrawTextComponent* t : {mEpsilon, mQ1, mQ2}) t->SetColor(ParaVector3(campo.Cor()));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            for (Marca& m : mMarcas) m.idade += deltaTime;
            mMarcas.erase(std::remove_if(mMarcas.begin(), mMarcas.end(),
                                         [](const Marca& m) { return m.idade > kVidaDaMarca; }),
                          mMarcas.end());
            const float t = Agora();
            const int vezes = kRitmo.Vezes(t);
            // No modo de plataforma, ou preso na camera do Lucas Ferreira, nao ha o outro lado: sem ramo.
            const bool pode = !campo.aluno.Chao() && !campo.aluno.NaCamera();
            if (vezes > mVezes) {
                mVezes = vezes;
                mRamo = pode;
                if (mRamo) mCarimbo.Bater("ε", CentroDoEspelho(campo) + Vector2(0.0f, -50.0f), campo.Cor());
            }
            if (!kRitmo.Agindo(t) || !pode) mRamo = false;
            Acompanhar(campo);
        }

        /// Antes das colisoes: o espelho que encosta num tiro do professor so some.
        void AntesDasColisoes(Campo& campo) override {
            if (!mRamo) return;
            const Vector2 e = CentroDoEspelho(campo);
            // Numa zona da arena tambem: o aluno nao aceita um estado que o machuca.
            if (campo.EmZona(e, 0.0f)) {
                mRamo = false;
                mMarcas.push_back({e, 0.0f, false});
                return;
            }
            for (const BossProjectile* p : campo.Perigos()) {
                const auto* colisor = p->GetComponent<CircleColliderComponent>();
                const Vector2 onde = colisor ? colisor->GetCenter() : p->GetPosition();
                const float alcance = kRaio + (colisor ? colisor->GetRadius() : 0.0f);
                if ((onde - e).LengthSq() > alcance * alcance) continue;
                mRamo = false;
                mMarcas.push_back({e, 0.0f, false});
                return;
            }
        }

        /// No ramo, o acerto rejeita o do aluno: ele segue no do espelho, e o acerto nao conta.
        bool DesfazerOAcerto(Campo& campo) override {
            if (!mRamo) return false;
            mRamo = false;
            const Vector2 de = campo.Centro();
            const Vector2 para = CentroDoEspelho(campo);
            campo.aluno.SetPosition(Espelhado(campo));
            if (auto* corpo = campo.aluno.GetComponent<RigidBodyComponent>()) corpo->SetVelocity(Vector2::Zero);
            // O acerto nao houve: sem o pisca de quem apanhou (Colisoes ja o ligou), so a protecao curta.
            campo.aluno.DefinirInvencivel(false);
            campo.aluno.Proteger(kProtecao);
            mMarcas.push_back({de, 0.0f, false});
            mMarcas.push_back({para, 0.0f, true});
            mCarimbo.Bater("aceita", para + Vector2(0.0f, -50.0f), kVerde);
            campo.Tocar("toque.wav", 50);
            Agiu();
            return true;
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            for (const Marca& m : mMarcas) {
                const float alfa = 1.0f - m.idade / kVidaDaMarca;
                if (m.aceita) {
                    // O estado de aceitacao: o circulo duplo.
                    Circulo(l, m.onde, 17.0f, ComAlfa(kVerde, alfa), 18);
                    Circulo(l, m.onde, 22.0f, ComAlfa(kVerde, alfa), 18);
                } else {
                    const SDL_Color cor = ComAlfa(campo.Cor(), alfa);
                    l.Acrescentar(m.onde + Vector2(-9.0f, -9.0f), m.onde + Vector2(9.0f, 9.0f), cor);
                    l.Acrescentar(m.onde + Vector2(-9.0f, 9.0f), m.onde + Vector2(9.0f, -9.0f), cor);
                }
            }
            for (DrawTextComponent* t : {mEpsilon, mQ1, mQ2}) t->SetIsVisible(mRamo);
            if (!mRamo) return;
            const Vector2 c = campo.Centro();
            const Vector2 e = CentroDoEspelho(campo);
            Contorno(l, e, campo.Cor(230));
            mQ1->GetOwner()->SetPosition(c + Vector2(20.0f, 22.0f));
            mQ2->GetOwner()->SetPosition(e + Vector2(20.0f, 22.0f));
            // A seta pontilhada de um estado ao outro, com o epsilon no meio.
            Vector2 rumo = e - c;
            const float distancia = rumo.Length();
            mEpsilon->SetIsVisible(distancia >= kSetaMinima);
            if (distancia < kSetaMinima) return;
            rumo = rumo * (1.0f / distancia);
            const SDL_Color cor = campo.Cor(200);
            for (float d = 22.0f; d + 7.0f < distancia - 22.0f; d += 12.0f) {
                l.Acrescentar(c + rumo * d, c + rumo * (d + 7.0f), cor);
            }
            const Vector2 ponta = c + rumo * (distancia - 22.0f);
            const Vector2 lado(-rumo.y, rumo.x);
            l.Acrescentar(ponta, ponta - rumo * 7.0f + lado * 4.0f, cor);
            l.Acrescentar(ponta, ponta - rumo * 7.0f - lado * 4.0f, cor);
            mEpsilon->GetOwner()->SetPosition((c + e) * 0.5f + Vector2(0.0f, -14.0f));
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        /// Onde o aluno estaria no ramo do espelho: a posicao dele espelhada nos limites do
        /// Player::PrenderNoCampo (o campo menos um desenho de cada lado).
        [[nodiscard]] static Vector2 Espelhado(const Campo& campo) {
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const auto* desenho = campo.aluno.GetComponent<DrawAnimatedComponent>();
            const float largura = desenho ? static_cast<float>(desenho->GetSpriteWidth()) : 0.0f;
            return Espelho(campo.aluno.GetPosition(), f.x + largura, f.x + f.w - largura);
        }

        /// O centro do espelho: o do aluno, espelhado.
        [[nodiscard]] static Vector2 CentroDoEspelho(const Campo& campo) {
            const Vector2 aoCentro = campo.Centro() - campo.aluno.GetPosition();
            return Espelhado(campo) + Vector2(-aoCentro.x, aoCentro.y);
        }

        /// As Duvidas novas do gatilho; no ramo, cada uma sai tambem do espelho, espelhada. As dos outros
        /// poderes nao se espelham (PlayerProjectile::Extra), nem as que o espelho solta.
        void Acompanhar(Campo& campo) {
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return;
            std::vector<std::pair<Vector2, Vector2>> espelhadas;
            std::unordered_set<std::uint64_t> vivas;
            const Vector2 espelho = Espelhado(campo);
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!tiro || tiro->GetState() != ActorState::Active || tiro->Dono() != &campo.aluno) continue;
                vivas.insert(tiro->Id());
                if (!mVistas.insert(tiro->Id()).second || tiro->Murchando() || tiro->Extra() || !mRamo) continue;
                Vector2 rumo(0.0f, -1.0f);
                if (const auto* corpo = tiro->GetComponent<RigidBodyComponent>();
                    corpo && corpo->GetVelocity().LengthSq() > 1.0f) {
                    rumo = corpo->GetVelocity();
                    rumo.Normalize();
                }
                const Vector2 desvio = tiro->GetPosition() - campo.aluno.GetPosition();
                espelhadas.emplace_back(espelho + Vector2(-desvio.x, desvio.y), Vector2(-rumo.x, rumo.y));
            }
            for (auto it = mVistas.begin(); it != mVistas.end();) {
                it = vivas.count(*it) ? std::next(it) : mVistas.erase(it);
            }
            for (const auto& [onde, rumo] : espelhadas) {
                if (PlayerProjectile* extra = campo.aluno.DispararExtra(onde, rumo)) mVistas.insert(extra->Id());
            }
        }

        Carimbo mCarimbo;
        DrawTextComponent* mEpsilon = nullptr;
        DrawTextComponent* mQ1 = nullptr;
        DrawTextComponent* mQ2 = nullptr;
        int mVezes = 0;
        /// O ramo aberto: o espelho esta no campo.
        bool mRamo = false;
        /// As Duvidas do aluno ja vistas (e as que o espelho soltou).
        std::unordered_set<std::uint64_t> mVistas;
        struct Marca {
            Vector2 onde;
            float idade = 0.0f;
            /// O circulo duplo da aceitacao; senao, o x do ramo rejeitado.
            bool aceita = false;
        };
        std::vector<Marca> mMarcas;
    };
}

    std::unique_ptr<Poder> CriarNaoDeterminismo(Campo& campo) { return std::make_unique<NaoDeterminismo>(campo); }
}

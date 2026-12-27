//
// O estado morto (INF 331, o Vladimir) valendo na luta: o aluno escreve andando, uma letra por virada, e
// com tres em 2 s o professor cai no estado morto do automato, de onde nada sai - por 1,5 s, nenhum tiro
// dele nasce. O que nasceria some ao nascer, como no LIMIT, e os que ja estavam no campo seguem.
//

#include "Campo.h"

#include <algorithm>
#include <cstddef>
#include <unordered_map>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CentroDe.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF331.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::EstadoMorto;

    /// O x de cada tiro que nao nasceu fica este tempo (s).
    constexpr float kVidaDoX = 0.35f;
    /// O raio da volta em si mesmo, em cima do estado (px).
    constexpr float kVolta = 9.0f;
    /// O automato que le o aluno, em cima dele: o vao entre os estados e o raio de
    /// cada um (px).
    constexpr float kEntreEstados = 20.0f;
    constexpr float kEstado = 6.0f;
    /// Aceita a palavra, os estados ficam acesos por tanto (s).
    constexpr float kVidaDaPalavra = 0.45f;

    class EstadoMorto final : public Poder {
    public:
        explicit EstadoMorto(Campo& campo)
            : mCarimbo(campo), mRotulo(campo.Texto(14, 80)),
              mLugar(campo.Reservar(Campo::Lado::EmCima, kEntreEstados * static_cast<float>(kPalavra - 1) + 2.0f * kEstado,
                                    2.0f * kEstado + 6.0f, Campo::Vez::Sempre)) {
            mRotulo->SetText("sem saída");
            mRotulo->SetColor(ParaVector3(campo.Cor()));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            for (Barrado& b : mBarrados) b.idade += deltaTime;
            mBarrados.erase(std::remove_if(mBarrados.begin(), mBarrados.end(),
                                           [](const Barrado& b) { return b.idade > kVidaDoX; }),
                            mBarrados.end());
            mDesdeAPalavra += deltaTime;
            if (Morto()) return;
            mIdades.clear();
            const float t = Agora();
            if (t < mLe) return;
            const auto* corpo = campo.aluno.GetComponent<RigidBodyComponent>();
            const std::size_t antes = mLeitura.letras.size();
            const bool completa = Ler(mLeitura, corpo ? corpo->GetVelocity() : Vector2::Zero, deltaTime);
            if (completa || mLeitura.letras.size() > antes) campo.Tocar("toque.wav", 14);
            if (!completa) return;
            mLe = t + kEspera;
            mDesdeAPalavra = 0.0f;
            Matar(campo);
        }

        /// No IRQ (S12) o professor cai sem palavra nenhuma, e a leitura do aluno nao se gasta.
        void AgirAgora(Campo& campo) override {
            if (!Morto()) Matar(campo);
        }

        /// Depois de tudo andar no quadro, antes das colisoes: o tiro que nasceu agora some antes de
        /// acertar alguem.
        void AntesDasColisoes(Campo& campo) override {
            if (!Morto()) return;
            const std::vector<BossProjectile*> soltos = campo.TirosSoltos();
            for (BossProjectile* p : soltos) {
                // Novo: nao estava no quadro passado, ou o pool o reciclou (a idade voltou).
                const auto antes = mIdades.find(p);
                const bool novo = !mComecando && (antes == mIdades.end() || p->TempoDeVida() < antes->second);
                if (!novo) continue;
                mBarrados.push_back({CentroDe(*p), 0.0f});
                p->Kill();
            }
            mComecando = false;
            mIdades.clear();
            for (BossProjectile* p : soltos) {
                if (p->GetState() == ActorState::Active) mIdades[p] = p->TempoDeVida();
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            for (const Barrado& b : mBarrados) {
                const SDL_Color cor = ComAlfa(campo.Cor(), 1.0f - b.idade / kVidaDoX);
                l.Acrescentar(b.onde + Vector2(-6.0f, -6.0f), b.onde + Vector2(6.0f, 6.0f), cor);
                l.Acrescentar(b.onde + Vector2(-6.0f, 6.0f), b.onde + Vector2(6.0f, -6.0f), cor);
            }
            DesenharOAutomato(campo);
            // O estado em volta do professor, com a volta em si mesmo em cima e o rotulo ao lado.
            const Boss* professor = Morto() ? campo.ProfessorMaisPerto(campo.Centro()) : nullptr;
            mRotulo->SetIsVisible(professor != nullptr);
            if (!professor) return;
            const auto* colisor = professor->GetComponent<CircleColliderComponent>();
            const Vector2 centro = colisor ? colisor->GetCenter() : professor->GetPosition();
            const float raio = (colisor ? colisor->GetRadius() : 40.0f) + 10.0f;
            const SDL_Color cor = campo.Cor(220);
            Circulo(l, centro, raio, cor, 28);
            const Vector2 volta = centro + Vector2(0.0f, -raio - kVolta + 3.0f);
            Circulo(l, volta, kVolta, cor, 12);
            // A ponta da volta, chegando no estado pela direita.
            const Vector2 ponta = centro + Vector2(5.0f, -raio);
            l.Acrescentar(ponta, ponta + Vector2(1.0f, -6.0f), cor);
            l.Acrescentar(ponta, ponta + Vector2(6.0f, -2.0f), cor);
            mRotulo->GetOwner()->SetPosition(volta + Vector2(kVolta + 42.0f, -4.0f));
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return EmT(Agora(), mComecou, mLe);
        }

    private:
        [[nodiscard]] bool Morto() const { return EmT(Agora(), mComecou, mLe).agindo; }

        void Matar(Campo& campo) {
            mComecou = Agora();
            mComecando = true;
            mLeitura = {};
            Agiu();
            mCarimbo.Bater("sem saída", campo.LugarDoCarimbo(), campo.Cor());
            campo.Tocar("toque.wav", 45);
        }

        /// Lendo, um estado por letra que falta, em cima do aluno, ligados: cada virada acende um. Completa a
        /// palavra, os tres piscam.
        void DesenharOAutomato(Campo& campo) const {
            const bool completa = mDesdeAPalavra < kVidaDaPalavra;
            const std::optional<Vector2> lugar = campo.Onde(mLugar);
            if ((!completa && (Morto() || Agora() < mLe)) || !lugar) return;
            DrawLinhasComponent& l = campo.Linhas();
            const float some = completa ? 1.0f - mDesdeAPalavra / kVidaDaPalavra : 1.0f;
            const int lidas = completa ? kPalavra : static_cast<int>(mLeitura.letras.size());
            const Vector2 meio = *lugar - Vector2(0.0f, kEstado);
            const float primeiro = -kEntreEstados * static_cast<float>(kPalavra - 1) / 2.0f;
            for (int k = 0; k < kPalavra; ++k) {
                const Vector2 onde = meio + Vector2(primeiro + kEntreEstados * static_cast<float>(k), 0.0f);
                const bool lida = k < lidas;
                const SDL_Color cor = ComAlfa(completa ? kBranco : campo.Cor(), some * (lida ? 1.0f : 0.5f));
                if (lida) Disco(l, onde, kEstado - 1.0f, ComAlfa(cor, 0.8f));
                Circulo(l, onde, kEstado, cor, 12);
                if (k == 0) continue;
                l.Acrescentar(onde - Vector2(kEntreEstados - kEstado, 0.0f), onde - Vector2(kEstado, 0.0f), cor);
            }
        }

        Carimbo mCarimbo;
        DrawTextComponent* mRotulo = nullptr;
        Campo::Reserva mLugar;
        Leitura mLeitura;
        /// Quando o professor caiu pela ultima vez (negativo: nunca) e quando o automato volta a ler (s do
        /// relogio do poder).
        float mComecou = -1.0f;
        float mLe = kPrimeiro;
        float mDesdeAPalavra = kVidaDaPalavra;
        /// No primeiro quadro da vez, os tiros que ja estao no campo nao nascem.
        bool mComecando = false;
        /// A idade de cada tiro no quadro passado.
        std::unordered_map<const BossProjectile*, float> mIdades;
        struct Barrado {
            Vector2 onde;
            float idade = 0.0f;
        };
        std::vector<Barrado> mBarrados;
    };
}

    std::unique_ptr<Poder> CriarEstadoMorto(Campo& campo) { return std::make_unique<EstadoMorto>(campo); }
}

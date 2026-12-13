//
// O CSS responsivo (INF 321, o Lucas) valendo na luta: uma Duvida do gatilho em cada quatro leva o
// estilo do momento, como uma pagina com @media - parado, display: grid (quatro em bloco); andando,
// transform: rotate (uma volta em volta do aluno, e sobe); no foco, width: 200% (duas lado a lado).
//

#include "Campo.h"

#include <algorithm>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF321.h"
#include "../../../Curso/Aprendizados/Poderes/INF331.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Css;

    /// Parado so conta depois deste tempo sem andar (s): o mesmo do fecho de Kleene.
    constexpr float kParadoDeVerdade = Aprendizados::Kleene::kTolerancia;
    /// A caixa em volta do bloco novo fica na tela este tempo (s).
    constexpr float kVidaDaCaixa = 0.25f;
    /// A regra so aparece de novo depois deste tempo (s), ou quando o @media muda.
    constexpr float kEntreCarimbos = 3.0f;

    class Css final : public Poder {
    public:
        explicit Css(Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            for (Caixa& c : mCaixas) c.idade += deltaTime;
            mCaixas.erase(std::remove_if(mCaixas.begin(), mCaixas.end(),
                                         [](const Caixa& c) { return c.idade > kVidaDaCaixa; }),
                          mCaixas.end());
            const auto* corpo = campo.aluno.GetComponent<RigidBodyComponent>();
            const bool mexendo = corpo && Aprendizados::Kleene::Direcao(corpo->GetVelocity()) != 0;
            mParado = mexendo ? 0.0f : mParado + deltaTime;
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return;
            // As Duvidas novas do gatilho: a quarta de cada quatro leva o estilo. As extras nao contam:
            // um poder nao multiplica o que o outro soltou.
            std::unordered_set<std::uint64_t> vivas;
            std::vector<PlayerProjectile*> novas;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!tiro || tiro->GetState() != ActorState::Active || tiro->Dono() != &campo.aluno) continue;
                if (tiro->Murchando()) continue;
                vivas.insert(tiro->Id());
                if (tiro->Extra() || !mVistas.insert(tiro->Id()).second) continue;
                if (Estiliza(mDuvidas++)) novas.push_back(tiro.get());
            }
            for (auto it = mVistas.begin(); it != mVistas.end();) {
                it = vivas.count(*it) ? std::next(it) : mVistas.erase(it);
            }
            for (auto it = mGirando.begin(); it != mGirando.end();) {
                if (vivas.count(it->first)) {
                    ++it;
                    continue;
                }
                campo.Soltar(it->first);
                it = mGirando.erase(it);
            }
            for (PlayerProjectile* tiro : novas) Estilizar(campo, *tiro);
            Girar(campo, *gerente);
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            for (const Caixa& c : mCaixas) {
                const float alfa = 1.0f - c.idade / kVidaDaCaixa;
                Retangulo(l, c.centro - c.meio, c.centro + c.meio, ComAlfa(Campo::Cor(), alfa));
            }
            // A volta do rotate, tracejada, enquanto alguma gira.
            if (mGirando.empty()) return;
            const Vector2 c = campo.Centro();
            const SDL_Color cor = Campo::Cor(150);
            constexpr int kTracos = 18;
            for (int k = 0; k < kTracos; ++k) {
                const float a0 = Math::TwoPi * static_cast<float>(k) / static_cast<float>(kTracos);
                const float a1 = a0 + Math::TwoPi * 0.5f / static_cast<float>(kTracos);
                l.Acrescentar(c + Vector2(Math::Cos(a0), Math::Sin(a0)) * kGiro,
                              c + Vector2(Math::Cos(a1), Math::Sin(a1)) * kGiro, cor);
            }
        }

        /// Enchendo a cada Duvida do gatilho ate a quarta; acesa enquanto alguma gira ou o bloco aparece.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (!mGirando.empty() || !mCaixas.empty()) return {true, 1.0f};
            return {false, static_cast<float>(mDuvidas % kCadaQuantas) / static_cast<float>(kCadaQuantas - 1)};
        }

        /// Agir agora (a compilacao, S12): a proxima Duvida do gatilho ja leva o estilo.
        void AgirAgora(Campo& /*campo*/) override {
            while (!Estiliza(mDuvidas)) ++mDuvidas;
        }

    private:
        void Estilizar(Campo& campo, PlayerProjectile& tiro) {
            const Media media = DoMomento(mParado < kParadoDeVerdade, campo.aluno.Focado());
            const Vector2 onde = tiro.GetPosition();
            auto* corpo = tiro.GetComponent<RigidBodyComponent>();
            const Vector2 velocidade = corpo ? corpo->GetVelocity() : Vector2(0.0f, -PlayerProjectile::kVelocidade);
            Vector2 rumo(0.0f, -1.0f);
            if (velocidade.LengthSq() > 1.0f) {
                rumo = velocidade;
                rumo.Normalize();
            }
            // Cada copia sai com a velocidade da original.
            const auto Copia = [&](const Vector2 desvio) {
                if (PlayerProjectile* extra = campo.aluno.DispararExtra(onde + desvio, rumo)) {
                    if (auto* c = extra->GetComponent<RigidBodyComponent>()) c->SetVelocity(velocidade);
                }
            };
            switch (media) {
                case Media::Parado:
                    // display: grid - a original num canto, e as tres copias nos outros.
                    tiro.SetPosition(onde + Vector2(-kGrade, -kGrade));
                    Copia(Vector2(kGrade, -kGrade));
                    Copia(Vector2(-kGrade, kGrade));
                    Copia(Vector2(kGrade, kGrade));
                    mCaixas.push_back({onde, Vector2(kGrade + 14.0f, kGrade + 14.0f), 0.0f});
                    break;
                case Media::Foco:
                    // width: 200% - a original e uma copia, lado a lado.
                    tiro.SetPosition(onde + Vector2(-kLargura, 0.0f));
                    Copia(Vector2(kLargura, 0.0f));
                    mCaixas.push_back({onde, Vector2(kLargura + 14.0f, 14.0f), 0.0f});
                    break;
                case Media::Andando:
                    // transform: rotate - ela para de voar e da a volta no aluno. A que outro poder ja
                    // segura (Campo::Prender: a promessa) fica com ele.
                    if (!corpo || !campo.Prender(tiro.Id())) return;
                    corpo->SetVelocity(Vector2::Zero);
                    mGirando[tiro.Id()] = Agora();
                    break;
            }
            if (media != mUltimaMedia || Agora() - mCarimbado >= kEntreCarimbos) {
                mCarimbo.Bater(Regra(media), campo.Centro() + Vector2(0.0f, -kGiro - 26.0f), Campo::Cor());
                mUltimaMedia = media;
                mCarimbado = Agora();
            }
            Agiu();
        }

        /// As que giram seguem a volta em volta do aluno; no fim dela, sobem na rapidez da Duvida.
        void Girar(Campo& campo, ProjectileManager& gerente) {
            if (mGirando.empty()) return;
            const Vector2 c = campo.Centro();
            const float t = Agora();
            for (const auto& tiro : gerente.GetPlayerProjectiles()) {
                if (!tiro) continue;
                const auto it = mGirando.find(tiro->Id());
                if (it == mGirando.end()) continue;
                const float idade = t - it->second;
                tiro->SetPosition(c + NaVolta(idade));
                if (idade < kVolta) continue;
                if (auto* corpo = tiro->GetComponent<RigidBodyComponent>()) {
                    corpo->SetVelocity(Vector2(0.0f, -PlayerProjectile::kVelocidade));
                }
                campo.Soltar(it->first);
                mGirando.erase(it);
            }
        }

        Carimbo mCarimbo;
        std::unordered_set<std::uint64_t> mVistas;
        int mDuvidas = 0;
        /// Ha quanto tempo (s) o aluno nao anda.
        float mParado = 0.0f;
        /// A ultima regra carimbada, e quando (relogio do poder).
        Media mUltimaMedia = Media::Parado;
        float mCarimbado = -kEntreCarimbos;
        /// As que giram, e desde quando (relogio do poder).
        std::unordered_map<std::uint64_t, float> mGirando;
        struct Caixa {
            Vector2 centro;
            Vector2 meio;
            float idade = 0.0f;
        };
        std::vector<Caixa> mCaixas;
    };
}

    std::unique_ptr<Poder> CriarCss(Campo& campo) { return std::make_unique<Css>(campo); }
}

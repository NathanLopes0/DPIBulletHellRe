//
// A avaliacao preguicosa (INF 340, o Luizinho) valendo na luta: uma Duvida do gatilho em cada quatro nao
// e avaliada - fica parada onde saiu, como um thunk. Quando o professor passa em cima dela, ela e
// forcada e solta tres Duvidas para o alto. Cabem quatro no campo; a quinta forca a mais velha. Na conexao
// alocacao preguicosa, as soltas perseguem os destrutiveis mais perto; sem nenhum, o professor.
//

#include "Campo.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <deque>
#include <limits>
#include <unordered_set>
#include <vector>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CentroDe.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF340.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Preguicosa;

    /// A caixinha do thunk: a meia largura (px), quanto ela pulsa e a que ritmo (rad/s).
    constexpr float kCaixa = 11.0f;
    constexpr float kPulso = 1.5f;
    constexpr float kRitmoDoPulso = 3.0f;
    /// O pontilhado ate o alto do campo: o traco e o passo (px).
    constexpr float kTraco = 5.0f;
    constexpr float kPasso = 14.0f;
    /// Forcado, o '!' fica tanto (s) onde ele estava.
    constexpr float kVidaDoForcado = 0.5f;

    class Preguicosa final : public Poder {
    public:
        explicit Preguicosa(Campo& campo) : mCarimbo(campo) {
            for (DrawTextComponent*& r : mLambdas) {
                r = campo.Texto(16, 30);
                r->SetText("λ");
                r->SetColor(ParaVector3(campo.Cor()));
            }
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            mPulsando += deltaTime;
            for (Forcado& f : mForcados) f.idade += deltaTime;
            mForcados.erase(std::remove_if(mForcados.begin(), mForcados.end(),
                                           [](const Forcado& f) { return f.idade > kVidaDoForcado; }),
                            mForcados.end());
            Guiar(campo);
            Adiar(campo);
            // O professor passa em cima: o thunk da coluna dele e forcado. O que nasceu com ele em cima
            // espera ele sair da coluna e voltar (Forca).
            for (auto it = mThunks.begin(); it != mThunks.end();) {
                const bool emCima = ProfessorEmCima(campo, it->onde.x);
                if (!Forca(it->saiu, emCima)) {
                    if (!emCima) it->saiu = true;
                    ++it;
                    continue;
                }
                Forcar(campo, it->onde);
                it = mThunks.erase(it);
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const float r = kCaixa + kPulso * Math::Sin(mPulsando * kRitmoDoPulso);
            for (size_t k = 0; k < mLambdas.size(); ++k) {
                const bool tem = k < mThunks.size();
                mLambdas[k]->SetIsVisible(tem);
                if (!tem) continue;
                const Vector2 c = mThunks[k].onde;
                Retangulo(l, c - Vector2(r, r), c + Vector2(r, r), campo.Cor(230));
                mLambdas[k]->GetOwner()->SetPosition(c + Vector2(0.0f, -1.0f));
                // O pontilhado ate o alto: a coluna em que o professor o forca.
                for (float y = c.y - r - kPasso; y > f.y + kTraco; y -= kPasso) {
                    l.Acrescentar(Vector2(c.x, y), Vector2(c.x, y - kTraco), campo.Cor(70));
                }
            }
            // As guiadas: o tracejado ate o que cada uma persegue.
            for (const Mira& m : mMiras) Tracejado(l, m.de, m.ate, kTraco, campo.Relogio() * 90.0f, 2.0f, campo.Cor(170));
            // Forcado: o lambda virou '!', e a caixa abre.
            for (const Forcado& fo : mForcados) {
                const float u = fo.idade / kVidaDoForcado;
                const SDL_Color cor = ComAlfa(kBranco, 1.0f - u);
                const float aberta = kCaixa * (1.0f + u);
                Retangulo(l, fo.onde - Vector2(aberta, aberta), fo.onde + Vector2(aberta, aberta), cor);
                l.Acrescentar(fo.onde + Vector2(0.0f, -7.0f), fo.onde + Vector2(0.0f, 2.0f), cor);
                l.Acrescentar(fo.onde + Vector2(0.0f, 5.0f), fo.onde + Vector2(0.0f, 7.0f), cor);
            }
        }

        /// Acesa enquanto ha thunk no campo, pelo tanto que cabe; sem nenhum, enchendo a cada Duvida ate
        /// a quarta.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (!mThunks.empty()) return {true, static_cast<float>(mThunks.size()) / static_cast<float>(kNoCampo)};
            return {false, static_cast<float>(mDuvidas % kCadaQuantas) / static_cast<float>(kCadaQuantas - 1)};
        }

        /// Agir agora (a compilacao, S12): a analise de rigor do -O2 forca os thunks todos de uma vez. Puxada
        /// pela conexao (a alocacao preguicosa), as Duvidas deles saem guiadas.
        void AgirAgora(Campo& campo) override {
            const bool guiadas = campo.Puxado(*this);
            for (const Thunk& th : mThunks) Forcar(campo, th.onde, guiadas);
            mThunks.clear();
        }

    private:
        /// As Duvidas novas do gatilho: a quarta de cada quatro nao e avaliada - some, e o thunk fica no
        /// lugar dela. A que outro poder ja segura (Campo::Prender) conta, mas fica com ele.
        void Adiar(Campo& campo) {
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return;
            std::unordered_set<std::uint64_t> vivas;
            std::vector<Vector2> novos;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!campo.MinhaNoAr(tiro.get())) continue;
                if (tiro->Murchando() || tiro->Extra()) continue;
                vivas.insert(tiro->Id());
                if (!mVistas.insert(tiro->Id()).second) continue;
                if (!Adia(mDuvidas++) || campo.Presa(tiro->Id())) continue;
                novos.push_back(tiro->GetPosition());
                tiro->Gastar();
            }
            SoAsVivas(mVistas, vivas);
            if (novos.empty()) return;
            // Cabem kNoCampo: os mais velhos sao forcados para caber os novos.
            const int forcados = Forcados(static_cast<int>(mThunks.size()), static_cast<int>(novos.size()));
            for (int k = 0; k < forcados && !mThunks.empty(); ++k) {
                Forcar(campo, mThunks.front().onde);
                mThunks.pop_front();
            }
            for (const Vector2& onde : novos) {
                if (static_cast<int>(mThunks.size()) < kNoCampo) mThunks.push_back({onde, false});
            }
        }

        /// As que a conexao soltou viram, a cada quadro, para o destrutivel que lhes cabe (Repartir), ou para o
        /// professor.
        void Guiar(Campo& campo) {
            mMiras.clear();
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (mGuiadas.empty() || !gerente) return;
            std::vector<PlayerProjectile*> guiadas;
            std::vector<Vector2> onde;
            std::unordered_set<std::uint64_t> vivas;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!campo.MinhaNoAr(tiro.get()) || tiro->Murchando() || mGuiadas.count(tiro->Id()) == 0) continue;
                vivas.insert(tiro->Id());
                // A que outro poder segura (Campo::Prender) fica com ele.
                if (campo.Presa(tiro->Id())) continue;
                guiadas.push_back(tiro.get());
                onde.push_back(tiro->GetPosition());
            }
            SoAsVivas(mGuiadas, vivas);
            std::vector<Vector2> alvos;
            for (const BossProjectile* p : campo.TirosEmVolta(std::numeric_limits<float>::infinity())) {
                if (p->Derrubavel() && !p->Blindado()) alvos.push_back(CentroDe(*p));
            }
            const std::vector<int> quais = Repartir(onde, alvos);
            for (std::size_t k = 0; k < guiadas.size(); ++k) {
                auto* corpo = guiadas[k]->GetComponent<RigidBodyComponent>();
                if (!corpo) continue;
                Vector2 rumo = campo.RumoAoProfessor(onde[k]);
                if (quais[k] >= 0) {
                    const Vector2 alvo = alvos[static_cast<std::size_t>(quais[k])];
                    mMiras.push_back({onde[k], alvo});
                    rumo = alvo - onde[k];
                    // Em cima do alvo: a colisao resolve.
                    if (rumo.LengthSq() < 1.0f) continue;
                    rumo.Normalize();
                }
                corpo->SetVelocity(rumo * PlayerProjectile::kVelocidade);
            }
        }

        static bool ProfessorEmCima(const Campo& campo, const float x) {
            for (const Boss* corpo : campo.batalha.Corpos()) {
                if (!corpo || corpo->GetState() != ActorState::Active) continue;
                const auto* colisor = corpo->GetComponent<CircleColliderComponent>();
                const float centro = colisor ? colisor->GetCenter().x : corpo->GetPosition().x;
                if (PassaEmCima(x, centro, colisor ? colisor->GetRadius() : 40.0f)) return true;
            }
            return false;
        }

        /// Forcado: a rajada sobe em leque de onde ele estava.
        void Forcar(Campo& campo, const Vector2 onde, const bool guiadas = false) {
            for (int k = 0; k < kRajada; ++k) {
                const PlayerProjectile* duvida = campo.aluno.DispararExtra(onde, Rumo(k));
                if (guiadas && duvida) mGuiadas.insert(duvida->Id());
            }
            mForcados.push_back({onde, 0.0f});
            // Ao lado do thunk: em cima do aluno ficam os carimbos dos outros poderes.
            mCarimbo.Bater("force", onde + Vector2(34.0f, -22.0f), campo.Cor());
            Agiu();
        }

        Carimbo mCarimbo;
        std::array<DrawTextComponent*, kNoCampo> mLambdas{};
        /// As Duvidas do gatilho ja vistas, e quantas ja passaram.
        std::unordered_set<std::uint64_t> mVistas;
        int mDuvidas = 0;
        /// Os thunks no campo, do mais velho ao mais novo.
        /// Cada thunk: onde esta, e se o professor ja saiu da coluna dele desde que nasceu.
        struct Thunk {
            Vector2 onde;
            bool saiu = false;
        };
        std::deque<Thunk> mThunks;
        /// As Duvidas que a conexao soltou e ainda voam, e o que cada uma persegue no quadro.
        std::unordered_set<std::uint64_t> mGuiadas;
        struct Mira {
            Vector2 de;
            Vector2 ate;
        };
        std::vector<Mira> mMiras;
        float mPulsando = 0.0f;
        struct Forcado {
            Vector2 onde;
            float idade = 0.0f;
        };
        std::vector<Forcado> mForcados;
    };
}

    std::unique_ptr<Poder> CriarPreguicosa(Campo& campo) { return std::make_unique<Preguicosa>(campo); }
}

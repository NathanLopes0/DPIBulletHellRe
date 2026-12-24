//
// O return (INF 110, o Andre) valendo na luta: a cada seis Duvidas do gatilho sai uma chamada, o cartao
// f(x), que sobe ate o professor; o acerto volta como retorno, que cai ate o meio do campo, derrubando o
// que for derrubavel no caminho, e espera. Quem pega o retorno chama de novo, e a chamada sai mais
// rapida.
//

#include "Campo.h"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_set>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Actor.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF110.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Return;

    /// O cartao: a meia largura e a meia altura (px).
    constexpr float kCartaoX = 18.0f;
    constexpr float kCartaoY = 11.0f;

    Vector2 CentroDe(const Actor& quem) {
        const auto* colisor = quem.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : quem.GetPosition();
    }

    class Return final : public Poder {
    public:
        explicit Return(Campo& campo)
            : mCarimbo(campo), mRotulo(campo.Texto(13, 90)), mRotuloDoRetorno(campo.Texto(13, 90)) {
            mRotulo->SetText("f(x)");
            mRotulo->SetColor(ParaVector3(kBranco));
            mRotuloDoRetorno->SetColor(ParaVector3(campo.Cor()));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return;
            // As Duvidas novas do gatilho: a sexta de cada seis e uma chamada, se nao ha outra no ar nem
            // um retorno esperando (uma funcao por vez).
            std::unordered_set<std::uint64_t> vivas;
            bool chamadaViva = false;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!tiro || tiro->GetState() != ActorState::Active || tiro->Dono() != &campo.aluno) continue;
                if (tiro->Murchando()) continue;
                vivas.insert(tiro->Id());
                if (mVistas.insert(tiro->Id()).second && !tiro->Extra() && Chama(mDuvidas++) && !mChamada &&
                    !mRetorno && campo.Prender(tiro->Id())) {
                    mChamada = Chamada{tiro->Id(), 1};
                }
                if (mChamada && mChamada->id == tiro->Id()) {
                    chamadaViva = true;
                    Guiar(campo, *tiro, mChamada->seguidas);
                }
            }
            for (auto it = mVistas.begin(); it != mVistas.end();) {
                it = vivas.count(*it) ? std::next(it) : mVistas.erase(it);
            }
            // A chamada que saiu do campo sem acertar acaba ali.
            if (mChamada && !chamadaViva) {
                campo.Soltar(mChamada->id);
                mChamada.reset();
            }
            // O pedido de uma conexao (Campo::Pedido): o retorno que espera volta ja; sem ele, sai uma chamada.
            // Com uma no ar, o pedido espera ela acertar, ou se perder.
            if (campo.Atender(Campo::Pedido::Retornar) > 0) mPedido = true;
            if (mPedido && !mChamada) {
                mPedido = false;
                if (mRetorno) Pegar(campo);
                else Chamar(campo, 1);
            }
            if (mRetorno) Cair(campo);
        }

        /// Logo antes das colisoes: a chamada que vai acertar o professor neste quadro vira retorno.
        void AntesDasColisoes(Campo& campo) override {
            if (!mChamada) return;
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!tiro || tiro->GetState() != ActorState::Active || tiro->Id() != mChamada->id) continue;
                for (Boss* corpo : campo.batalha.Corpos()) {
                    const auto* colisor = corpo ? corpo->GetComponent<CircleColliderComponent>() : nullptr;
                    if (!colisor || corpo->GetState() != ActorState::Active || !tiro->Alcanca(*colisor)) continue;
                    // Com o escudo de pe, a chamada so murcha: nao houve acerto, e nao ha retorno.
                    if (!corpo->AceitaDano()) continue;
                    // O acerto vale como o de sempre; o retorno nasce onde ele foi.
                    mRetorno = Retorno{tiro->GetPosition(), campo.Relogio(), mChamada->seguidas, tiro->GetPosition()};
                    campo.Soltar(mChamada->id);
                    mChamada.reset();
                    Agiu();
                    return;
                }
                return;
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            bool rotulo = false;
            bool doRetorno = false;
            if (mChamada) {
                if (ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis()) {
                    for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                        if (!tiro || tiro->Id() != mChamada->id) continue;
                        Cartao(l, tiro->GetPosition(), kBranco);
                        // O f(x) logo acima do cartao: a Duvida cobre o meio dele.
                        mRotulo->GetOwner()->SetPosition(tiro->GetPosition() + Vector2(0.0f, -kCartaoY - 9.0f));
                        rotulo = true;
                    }
                }
            }
            if (mRetorno) {
                // O retorno: o cartao com o numero de chamadas seguidas; piscando no fim da espera.
                const float sobra = Sobra(campo);
                const bool pisca = sobra < 1.0f && std::fmod(sobra, 0.25f) < 0.12f;
                if (!pisca) {
                    Cartao(l, mRetorno->onde, campo.Cor(), 1.6f);
                    Escrever("return " + std::to_string(mRetorno->seguidas), mRetorno->onde + Vector2(0.0f, -1.0f));
                    doRetorno = true;
                }
            }
            mRotulo->SetIsVisible(rotulo);
            mRotuloDoRetorno->SetIsVisible(doRetorno);
        }

        /// Acesa com a chamada no ar ou o retorno esperando (o que falta da espera); sem nenhum, enchendo
        /// a cada Duvida ate a sexta.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& campo) const override {
            if (mRetorno) return {true, std::clamp(Sobra(campo) / kEspera, 0.0f, 1.0f)};
            if (mChamada) return {true, 1.0f};
            return {false, static_cast<float>(mDuvidas % kCadaQuantas) / static_cast<float>(kCadaQuantas - 1)};
        }

        /// Agir agora (a compilacao, S12): a chamada sai na hora, se nao ha outra no ar nem retorno esperando.
        void AgirAgora(Campo& campo) override {
            if (!mChamada && !mRetorno) Chamar(campo, 1);
        }

    private:
        struct Chamada {
            std::uint64_t id = 0;
            /// Quantas chamadas seguidas: 1 a do gatilho, e mais uma a cada retorno pego.
            int seguidas = 1;
        };
        struct Retorno {
            Vector2 de;
            float desde = 0.0f;   ///< relogio da luta
            int seguidas = 1;
            Vector2 onde;
        };

        /// A chamada voa para o professor mais perto, na rapidez da vez.
        static void Guiar(Campo& campo, PlayerProjectile& tiro, const int seguidas) {
            auto* corpo = tiro.GetComponent<RigidBodyComponent>();
            if (!corpo) return;
            const float rapidez = Rapidez(seguidas) * PlayerProjectile::kVelocidade;
            Vector2 rumo(0.0f, -1.0f);
            if (const Boss* professor = campo.ProfessorMaisPerto(tiro.GetPosition())) {
                const Vector2 ate = CentroDe(*professor) - tiro.GetPosition();
                if (ate.LengthSq() > 1.0f) {
                    rumo = ate;
                    rumo.Normalize();
                }
            }
            corpo->DefinirVelocidadeMaxima(rapidez);
            corpo->SetVelocity(rumo * rapidez);
        }

        /// Uma chamada nova, do aluno: a 'seguidas'-esima.
        void Chamar(Campo& campo, const int seguidas) {
            const Vector2 de = campo.Centro();
            PlayerProjectile* tiro = campo.aluno.DispararExtra(de, Vector2(0.0f, -1.0f));
            if (!tiro || !campo.Prender(tiro->Id())) return;
            mVistas.insert(tiro->Id());
            mChamada = Chamada{tiro->Id(), seguidas};
            Guiar(campo, *tiro, seguidas);
        }

        /// O tempo de espera que sobra (s): conta depois de chegar ao meio.
        [[nodiscard]] float Sobra(const Campo& campo) const {
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const float meio = f.y + f.h / 2.0f;
            const float queda = std::fabs(meio - mRetorno->de.y) / kQueda;
            return queda + kEspera - (campo.Relogio() - mRetorno->desde);
        }

        /// O retorno cai ate o meio, derrubando os derrubaveis, e espera: quem o pega chama de novo.
        void Cair(Campo& campo) {
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            mRetorno->onde = Queda(mRetorno->de, f.y + f.h / 2.0f, campo.Relogio() - mRetorno->desde);
            for (BossProjectile* p : campo.TirosSoltos()) {
                if (!p->Derrubavel()) continue;
                const auto* colisor = p->GetComponent<CircleColliderComponent>();
                const Vector2 onde = colisor ? colisor->GetCenter() : p->GetPosition();
                const float alcance = kRaio + (colisor ? colisor->GetRadius() : 0.0f);
                if ((onde - mRetorno->onde).LengthSq() > alcance * alcance) continue;
                p->Kill();
                campo.batalha.Faiscar(onde, Hud::Faisca::Derrubada);
            }
            if (Sobra(campo) <= 0.0f) {
                mRetorno.reset();
                return;
            }
            if ((mRetorno->onde - campo.Centro()).LengthSq() > kPegar * kPegar || mChamada) return;
            Pegar(campo);
        }

        /// O retorno pego: { } em volta do aluno, e a chamada de novo, mais rapida.
        void Pegar(Campo& campo) {
            const int seguidas = mRetorno->seguidas + 1;
            mRetorno.reset();
            mCarimbo.Bater("{ f(x) }", campo.Centro() + Vector2(0.0f, -48.0f), campo.Cor());
            campo.Tocar("toque.wav", 40);
            Chamar(campo, seguidas);
        }

        void Cartao(DrawLinhasComponent& l, const Vector2 c, const SDL_Color cor, const float largura = 1.0f) const {
            const Vector2 meia(kCartaoX * largura, kCartaoY);
            Retangulo(l, c - meia, c + meia, cor);
        }

        void Escrever(const std::string& texto, const Vector2 onde) {
            if (texto != mEscrito) {
                mEscrito = texto;
                mRotuloDoRetorno->SetText(texto);
            }
            mRotuloDoRetorno->GetOwner()->SetPosition(onde);
        }

        Carimbo mCarimbo;
        /// O "f(x)" da chamada, e o "return N" do retorno.
        DrawTextComponent* mRotulo = nullptr;
        DrawTextComponent* mRotuloDoRetorno = nullptr;
        std::string mEscrito;
        std::unordered_set<std::uint64_t> mVistas;
        int mDuvidas = 0;
        /// Uma conexao pediu o retorno, e a chamada no ar ainda nao acertou.
        bool mPedido = false;
        std::optional<Chamada> mChamada;
        std::optional<Retorno> mRetorno;
    };
}

    std::unique_ptr<Poder> CriarReturn(Campo& campo) { return std::make_unique<Return>(campo); }
}

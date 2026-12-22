//
// A recursao (INF 332, o Arroyo) como agravante: uma chamada lenta cai do alto e, de tempos em tempos, vira
// duas menores, ate o caso base. Quem a derruba antes da divisao corta a arvore dali para baixo.
//

#include "AgravanteEmCampo.h"

#include <algorithm>
#include <vector>

#include "../Battle.h"
#include "../PoderesDoAluno/Campo.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"

namespace Agravantes {
namespace {

    namespace R = Recursao;

    /// O dourado dos trabalhos dele.
    constexpr SDL_Color kChamada{250, 205, 90, 255};
    /// A chamada nasce tanto (px) abaixo do alto do campo, e o lugar dela acende tanto (s) antes.
    constexpr float kDoAlto = 12.0f;
    constexpr float kAviso = 0.8f;
    constexpr float kRaio = 22.0f;
    /// O galho da arvore fica no campo por tanto (s) depois da divisao.
    constexpr float kGalho = 1.4f;
    /// Abaixo desta rapidez (px/s), o tiro esta seguro por um poder: a divisao espera.
    constexpr float kAndando = 20.0f;

    class RecursaoEmCampo final : public Agravante {
    public:
        explicit RecursaoEmCampo(const int nivel) : mNivel(Nivel(nivel)) {}

        void Atualizar(PoderesDoAluno::Campo& campo, const float /*deltaTime*/) override {
            const float agora = campo.Relogio();
            const auto velho = [agora](const Galho& g) { return agora - g.quando > kGalho; };
            mGalhos.erase(std::remove_if(mGalhos.begin(), mGalhos.end(), velho), mGalhos.end());

            // So as que ainda tem divisao pela frente; a que sumiu (derrubada, ou fora do campo) nao chama.
            mSeguidos.Conferir(campo.TirosSoltos());
            const std::vector<Chamada> antes = std::move(mChamadas);
            mChamadas.clear();
            for (const Chamada& c : antes) {
                if (!mSeguidos.Vivo(c.tiro)) continue;
                const auto* corpo = c.tiro->GetComponent<RigidBodyComponent>();
                const Vector2 v = corpo ? corpo->GetVelocity() : Vector2::Zero;
                if (agora - c.quando < R::kAteChamar || v.Length() < kAndando) mChamadas.push_back(c);
                else Dividir(campo, c, v);
            }

            if (agora < R::Periodo(mNivel) * static_cast<float>(mVez + 1)) return;
            Chamar(campo, DeOnde(campo, mVez++), Vector2(0.0f, R::Rapidez(mNivel)), 0);
        }

        void Desenhar(PoderesDoAluno::Campo& campo) override {
            const float agora = campo.Relogio();
            // O lugar da proxima chamada, acendendo.
            const float falta = R::Periodo(mNivel) * static_cast<float>(mVez + 1) - agora;
            if (falta < kAviso) {
                const float t = 1.0f - falta / kAviso;
                PoderesDoAluno::Circulo(campo.Linhas(), DeOnde(campo, mVez), kRaio * (1.4f - 0.4f * t),
                                        PoderesDoAluno::ComAlfa(kChamada, t));
            }
            // A arvore: um galho de cada chamada ate onde ela esta, e os das que ja se dividiram, sumindo.
            for (const Chamada& c : mChamadas) {
                if (mSeguidos.Vivo(c.tiro)) Galhar(campo, c.deOnde, c.tiro->GetPosition(), 0.45f);
            }
            for (const Galho& g : mGalhos) Galhar(campo, g.de, g.ate, 0.45f * (1.0f - (agora - g.quando) / kGalho));
        }

    private:
        struct Chamada {
            BossProjectile* tiro;
            Vector2 deOnde;
            float quando;
            int divisoes;
        };
        struct Galho {
            Vector2 de;
            Vector2 ate;
            float quando;
        };

        static Vector2 DeOnde(const PoderesDoAluno::Campo& campo, const int vez) {
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            return Vector2(f.x + f.w * R::Coluna(vez), f.y + kDoAlto);
        }

        void Chamar(PoderesDoAluno::Campo& campo, const Vector2 onde, const Vector2 velocidade, const int divisoes) {
            BossProjectile* tiro = Lancar(campo.batalha, onde, velocidade, mContagem, Id::Recursao);
            if (!tiro) return;
            tiro->SetScale(tiro->GetScale() * R::Tamanho(mNivel, divisoes));
            if (divisoes >= R::Profundidade(mNivel)) return;
            mSeguidos.Seguir(tiro);
            mChamadas.push_back({tiro, onde, campo.Relogio(), divisoes});
        }

        void Dividir(PoderesDoAluno::Campo& campo, const Chamada& c, const Vector2 v) {
            const Vector2 onde = c.tiro->GetPosition();
            mGalhos.push_back({c.deOnde, onde, campo.Relogio()});
            for (const float lado : {-1.0f, 1.0f}) {
                Chamar(campo, onde, Mutacao::Girar(v, lado * R::Abertura(c.divisoes)), c.divisoes + 1);
            }
            c.tiro->Kill();
        }

        static void Galhar(PoderesDoAluno::Campo& campo, const Vector2 de, const Vector2 ate, const float alfa) {
            campo.Linhas().Acrescentar(de, ate, PoderesDoAluno::ComAlfa(kChamada, alfa));
        }

        int mNivel;
        int mVez = 0;
        int mContagem = 0;
        Seguidos mSeguidos;
        std::vector<Chamada> mChamadas;
        std::vector<Galho> mGalhos;
    };
}

    std::unique_ptr<Agravante> CriarRecursao(const int nivel) { return std::make_unique<RecursaoEmCampo>(nivel); }
}

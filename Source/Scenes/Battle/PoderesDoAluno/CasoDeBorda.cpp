//
// O caso de borda (INF 221, a Maria Lucia) valendo na luta: cada raspao testa a borda, e o terceiro acha um
// defeito no professor. As proximas Duvidas do gatilho valem o dobro.
//

#include "Campo.h"
#include "RaspaoEmCampo.h"

#include <cstdint>
#include <iterator>
#include <unordered_set>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF221.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::CasoDeBorda;

    /// Os riscos da carga, embaixo do aluno: o raio do arco (px), o comprimento de cada um e o angulo entre
    /// dois (graus).
    constexpr float kRaioDaCarga = 46.0f;
    constexpr float kRisco = 8.0f;
    constexpr float kEntreRiscos = 10.0f;
    /// O anel da Duvida carregada (px).
    constexpr float kAnel = 19.0f;

    class CasoDeBorda final : public ACadaRaspoes {
    public:
        explicit CasoDeBorda(const Campo& campo) : ACadaRaspoes(campo, kRaspoes) {}

        /// Puxado por uma conexao, o defeito aparece sem os raspoes.
        void AgirAgora(Campo& campo) override {
            Achar(campo);
            Agiu();
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = campo.Centro();
            // Um risco por Duvida que ainda sai carregada.
            for (int k = 0; k < mDuvidas; ++k) {
                const float graus = 90.0f + kEntreRiscos * (static_cast<float>(k) - 0.5f * static_cast<float>(mDuvidas - 1));
                const Vector2 d(Math::Cos(Math::ToRadians(graus)), Math::Sin(Math::ToRadians(graus)));
                Grossa(l, c + d * kRaioDaCarga, c + d * (kRaioDaCarga + kRisco), 4.0f, campo.Cor(230));
            }
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!tiro || tiro->GetState() != ActorState::Active || tiro->Murchando()) continue;
                if (tiro->Dono() != &campo.aluno || tiro->Peso() <= 1.0f) continue;
                Circulo(l, tiro->GetPosition(), kAnel, kBranco, 12);
            }
        }

    private:
        void Contou(Campo& campo, const Aprendizados::Raspoes::TiroRente& /*rente*/, const int n) override {
            if (n < kRaspoes) Carimbar(campo, Teste(n));
        }

        bool Agir(Campo& campo, const Aprendizados::Raspoes::TiroRente& /*rente*/) override {
            Achar(campo);
            return true;
        }

        void Achar(Campo& campo) {
            mDuvidas = kDuvidas;
            Carimbar(campo, std::string(Teste(kRaspoes)) + ": falhou!");
            campo.Tocar("toque.wav", 45);
        }

        /// As Duvidas que saem levam a carga. A que um poder soltou nao a gasta: ela e de quem atira.
        void Andar(Campo& campo, const float /*deltaTime*/) override {
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return;
            std::unordered_set<std::uint64_t> vivas;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!campo.MinhaNoAr(tiro.get())) continue;
                vivas.insert(tiro->Id());
                if (!mVistas.insert(tiro->Id()).second || tiro->Extra() || tiro->Murchando() || mDuvidas <= 0) continue;
                --mDuvidas;
                tiro->Carregar(kPeso);
            }
            SoAsVivas(mVistas, vivas);
        }

        /// Quantas ainda saem carregadas.
        int mDuvidas = 0;
        /// As Duvidas do aluno ja vistas, pelo Id: cada uma se carrega, ou nao, quando sai.
        std::unordered_set<std::uint64_t> mVistas;
    };
}

    std::unique_ptr<Poder> CriarCasoDeBorda(Campo& campo) { return std::make_unique<CasoDeBorda>(campo); }
}

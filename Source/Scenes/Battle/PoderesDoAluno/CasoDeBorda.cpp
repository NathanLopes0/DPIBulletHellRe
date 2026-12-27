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

    /// Os riscos da carga, em cima do aluno: o comprimento de cada um, e de um ao outro (px).
    constexpr float kRisco = 8.0f;
    constexpr float kEntreRiscos = 7.0f;
    /// O anel da Duvida carregada (px).
    constexpr float kAnel = 19.0f;

    class CasoDeBorda final : public ACadaRaspoes {
    public:
        explicit CasoDeBorda(Campo& campo)
            : ACadaRaspoes(campo, kRaspoes),
              mLugar(campo.Reservar(Campo::Lado::EmCima, kEntreRiscos * static_cast<float>(kDuvidas), kRisco + 6.0f,
                                    Campo::Vez::SoAoAgir)) {}

        /// Puxado por uma conexao, o defeito aparece sem os raspoes.
        void AgirAgora(Campo& campo) override {
            Achar(campo);
            Agiu();
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const std::optional<Vector2> lugar = campo.Onde(mLugar);
            // Um risco por Duvida que ainda sai carregada.
            for (int k = 0; lugar && k < mDuvidas; ++k) {
                const Vector2 pe = *lugar + Vector2(kEntreRiscos * (static_cast<float>(k) - 0.5f * static_cast<float>(mDuvidas - 1)), 0.0f);
                Grossa(l, pe, pe - Vector2(0.0f, kRisco), 4.0f, campo.Cor(230));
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

        Campo::Reserva mLugar;
        /// Quantas ainda saem carregadas.
        int mDuvidas = 0;
        /// As Duvidas do aluno ja vistas, pelo Id: cada uma se carrega, ou nao, quando sai.
        std::unordered_set<std::uint64_t> mVistas;
    };
}

    std::unique_ptr<Poder> CriarCasoDeBorda(Campo& campo) { return std::make_unique<CasoDeBorda>(campo); }
}

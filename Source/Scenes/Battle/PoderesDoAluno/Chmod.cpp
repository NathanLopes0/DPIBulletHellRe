//
// O chmod 777 (INF 451, o Goulart) valendo na luta: quatro raspoes, e os tiros mais perto do aluno ganham
// permissao para todos - as Duvidas dele passam a derruba-los.
//

#include "RaspaoEmCampo.h"
#include "TirosDoProfessor.h"

#include <algorithm>
#include <vector>

#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF451.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Chmod;

    /// O rwxrwxrwx embaixo de cada tiro aberto: nove quadradinhos, tres a tres (px).
    constexpr float kBit = 3.0f;
    constexpr float kPasso = 5.0f;
    constexpr float kEntreGrupos = 4.0f;
    /// O clarao de quem abriu: quanto dura (s) e quanto passa do tiro (px).
    constexpr float kVidaDoClarao = 0.5f;
    constexpr float kClarao = 24.0f;

    class Chmod final : public ACadaRaspoes {
    public:
        explicit Chmod(const Campo& campo) : ACadaRaspoes(campo, kRaspoes) {}

        void Desenhar(Campo& campo) override {
            if (mAbertos.empty()) return;
            DrawLinhasComponent& l = campo.Linhas();
            const float agora = campo.Relogio();
            for (const BossProjectile* p : campo.TirosSoltos()) {
                const auto aberto = std::find_if(mAbertos.begin(), mAbertos.end(), [&](const Lembrado& a) { return a.E(*p, agora); });
                if (aberto == mAbertos.end()) continue;
                const Vector2 c = CentroDoTiro(*p);
                const float raio = RaioDoTiro(*p);
                Clarao(l, c, raio + kClarao, (agora - aberto->quando) / kVidaDoClarao, campo.Cor());
                for (int k = 0; k < 9; ++k) {
                    const float x = kPasso * static_cast<float>(k - 4) + kEntreGrupos * static_cast<float>(k / 3 - 1);
                    const Vector2 bit = c + Vector2(x, raio + 9.0f);
                    l.Preencher(bit - Vector2(0.5f * kBit, 0.5f * kBit), bit + Vector2(0.5f * kBit, 0.5f * kBit), campo.Cor(230));
                }
            }
        }

    private:
        bool Agir(Campo& campo, const Aprendizados::Raspoes::TiroRente& /*rente*/) override {
            int abriu = 0;
            for (BossProjectile* p : campo.TirosEmVolta(kAlcance)) {
                if (abriu >= kArquivos) break;
                if (p->Derrubavel() || p->Blindado()) continue;
                p->DefinirDerrubavel(true);
                mAbertos.emplace_back(*p, campo.Relogio());
                ++abriu;
            }
            // Sem nenhum fechado por perto, a permissao espera.
            if (abriu == 0) return false;
            Carimbar(campo, "chmod 777");
            campo.Tocar("toque.wav", 40);
            return true;
        }

        void Andar(Campo& campo, float /*deltaTime*/) override {
            if (mAbertos.empty()) return;
            // Esquece os que ja sairam do campo.
            const std::vector<BossProjectile*> soltos = campo.TirosSoltos();
            const float agora = campo.Relogio();
            mAbertos.erase(std::remove_if(mAbertos.begin(), mAbertos.end(), [&](const Lembrado& a) {
                return std::none_of(soltos.begin(), soltos.end(), [&](const BossProjectile* p) { return a.E(*p, agora); });
            }), mAbertos.end());
        }

        std::vector<Lembrado> mAbertos;
    };
}

    std::unique_ptr<Poder> CriarChmod(Campo& campo) { return std::make_unique<Chmod>(campo); }
}

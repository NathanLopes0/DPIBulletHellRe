//
// A particao (INF 332, o Arroyo) valendo na luta: a cada 12 s, por 1,5 s, o aluno e o pivo do quicksort
// - os tiros na faixa de 240 px acima dele, dentro do corredor, deslizam para o seu lado, e um corredor
// se abre para cima. Com o HLT, ele abre caminho entre os tiros congelados, e a vez so se gasta quando o
// clock volta.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>

#include "../Battle.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CentroDe.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF332.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Particao;

    class Particao final : public Poder {
    public:
        explicit Particao(Campo& campo) : mCarimbo(campo) { campo.DesenhaLonge(); }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            const float t = Agora();
            const int vezes = kRitmo.Vezes(t);
            const Vector2 c = campo.Centro();
            if (vezes > mVezes) {
                mVezes = vezes;
                mCarimbo.Bater("pivô", c + Vector2(0.0f, -kFaixa - 14.0f), campo.Cor());
                campo.Avisar(Campo::Feito::CorredorAbriu, c);
                mAberto = true;
            }
            if (!kRitmo.Agindo(t)) {
                if (mAberto) campo.Avisar(Campo::Feito::CorredorFechou, c);
                mAberto = false;
                return;
            }
            // O deslize anda no tempo da luta: e o tiro do professor que se move.
            for (BossProjectile* p : campo.TirosSoltos()) {
                const Vector2 centro = CentroDe(*p);
                const float x = Desliza(centro.x, c.y - centro.y, c.x, deltaTime);
                if (x != centro.x) campo.Empurrar(*p, x - centro.x);
            }
        }

        void Desenhar(Campo& campo) override {
            const float t = Agora();
            if (!kRitmo.Agindo(t) || mVezes == 0) return;
            DrawLinhasComponent& l = campo.Linhas();
            const float idade = t - kRitmo.Comeco(mVezes - 1);
            const float alfa = std::clamp((kRitmo.duracao - idade) / 0.3f, 0.0f, 1.0f);
            const Vector2 c = campo.Centro();
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const float topo = std::max(f.y, c.y - kFaixa);
            // O pivo: a linha do aluno para cima.
            l.Acrescentar(c, Vector2(c.x, topo), ComAlfa(kBranco, 0.6f * alfa));
            // As bordas do corredor, tracejadas, e as setas de cada lado, para fora.
            const SDL_Color cor = ComAlfa(campo.Cor(210), alfa);
            for (const float lado : {-1.0f, 1.0f}) {
                const float x = c.x + lado * kCorredor;
                for (float y = c.y - 16.0f; y - 6.0f > topo; y -= 12.0f) l.Acrescentar(Vector2(x, y), Vector2(x, y - 6.0f), cor);
                for (int k = 0; k < 3; ++k) {
                    const Vector2 p(x + lado * 10.0f, topo + 30.0f + static_cast<float>(k) * 60.0f);
                    if (p.y > c.y - 20.0f) break;
                    l.Acrescentar(p, p + Vector2(-lado * 6.0f, -6.0f), cor);
                    l.Acrescentar(p, p + Vector2(-lado * 6.0f, 6.0f), cor);
                }
            }
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

        [[nodiscard]] bool EsperaOClock() const override { return true; }

    private:
        Carimbo mCarimbo;
        int mVezes = 0;
        bool mAberto = false;
    };
}

    std::unique_ptr<Poder> CriarParticao(Campo& campo) { return std::make_unique<Particao>(campo); }
}

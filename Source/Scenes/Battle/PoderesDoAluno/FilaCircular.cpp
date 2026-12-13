//
// A fila circular (INF 213, o Salles) valendo na luta: por um tempo, as bordas do lado se ligam -
// saindo por uma, o aluno entra pela outra, como o indice que volta ao comeco: (i + 1) % n.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF213.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::FilaCircular;

    /// As bordas ligadas, tracejadas e andando: o traco, o vao e a rapidez (px, px/s). Uma desce e a
    /// outra sobe - a fila dando a volta.
    constexpr float kTraco = 10.0f;
    constexpr float kVaoDoTraco = 8.0f;
    constexpr float kAndamento = 60.0f;
    /// As bordas apagam neste tempo antes do fim da vez (s).
    constexpr float kApagando = 0.5f;
    /// O anel que fica na saida e na chegada (px).
    constexpr float kRaioDoAnel = 22.0f;
    /// O carimbo nao sai do campo: fica a isto da borda, no minimo (px).
    constexpr float kMargemDoCarimbo = 70.0f;

    class FilaCircular final : public Poder {
    public:
        explicit FilaCircular(Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& /*campo*/, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            for (Anel& a : mAneis) a.idade += deltaTime;
            mAneis.erase(std::remove_if(mAneis.begin(), mAneis.end(), [](const Anel& a) { return a.idade > kVidaDaVolta; }),
                         mAneis.end());
        }

        /// Depois de tudo andar - e do Player::PrenderNoCampo -, antes das colisoes: encostado numa
        /// borda do lado e andando para fora, o aluno sai do outro lado.
        void AntesDasColisoes(Campo& campo) override {
            if (!kRitmo.Agindo(Agora())) return;
            Player& aluno = campo.aluno;
            // No modo de plataforma, ou preso na camera do Lucas Ferreira, a borda e parede de verdade.
            if (aluno.Chao() || aluno.NaCamera()) return;
            const auto* desenho = aluno.GetComponent<DrawAnimatedComponent>();
            const auto* corpo = aluno.GetComponent<RigidBodyComponent>();
            if (!desenho || !corpo) return;
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            // Os mesmos limites do PrenderNoCampo: o campo menos um desenho de cada lado.
            const auto largura = static_cast<float>(desenho->GetSpriteWidth());
            const Vector2 antes = aluno.GetPosition();
            const std::optional<float> x = Volta(antes.x, corpo->GetVelocity().x, f.x + largura, f.x + f.w - largura);
            if (!x) return;
            const Vector2 saida = campo.Centro();
            aluno.SetPosition(Vector2(*x, antes.y));
            const Vector2 chegada = saida + Vector2(*x - antes.x, 0.0f);
            mAneis.push_back({saida, 0.0f});
            mAneis.push_back({chegada, 0.0f});
            const float xDoCarimbo = std::clamp(chegada.x, f.x + kMargemDoCarimbo, f.x + f.w - kMargemDoCarimbo);
            mCarimbo.Bater("(i + 1) % n", Vector2(xDoCarimbo, chegada.y - 44.0f), Campo::Cor());
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const float t = Agora();
            if (kRitmo.Agindo(t)) {
                const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
                const float fim = kRitmo.Comeco(kRitmo.Vezes(t) - 1) + kRitmo.duracao;
                const float alfa = std::clamp((fim - t) / kApagando, 0.0f, 1.0f);
                const SDL_Color cor = ComAlfa(Campo::Cor(), 0.3f + 0.6f * alfa);
                const float periodo = kTraco + kVaoDoTraco;
                const float fase = std::fmod(t * kAndamento, periodo);
                const float x0 = f.x + 2.0f;
                const float x1 = f.x + f.w - 2.0f;
                const float topo = f.y;
                const float baixo = f.y + f.h;
                for (float y = topo - periodo + fase; y < baixo; y += periodo) {
                    // A esquerda desce...
                    const float a = std::max(topo, y);
                    const float z = std::min(baixo, y + kTraco);
                    if (z > a) l.Acrescentar(Vector2(x0, a), Vector2(x0, z), cor);
                    // ...e a direita sobe.
                    const float ra = std::max(topo, topo + baixo - y - kTraco);
                    const float rz = std::min(baixo, topo + baixo - y);
                    if (rz > ra) l.Acrescentar(Vector2(x1, ra), Vector2(x1, rz), cor);
                }
            }
            // A saida e a chegada: um anel que abre e some em cada uma.
            for (const Anel& a : mAneis) {
                const float u = a.idade / kVidaDaVolta;
                Circulo(l, a.onde, kRaioDoAnel * (0.6f + 0.6f * u), ComAlfa(Campo::Cor(), 1.0f - u), 20);
            }
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        Carimbo mCarimbo;
        struct Anel {
            Vector2 onde;
            float idade = 0.0f;
        };
        std::vector<Anel> mAneis;
    };
}

    std::unique_ptr<Poder> CriarFilaCircular(Campo& campo) { return std::make_unique<FilaCircular>(campo); }
}

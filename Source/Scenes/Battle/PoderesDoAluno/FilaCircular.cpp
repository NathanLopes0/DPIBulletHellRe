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
#include "../../../Curso/Aprendizados/Impulso.h"
#include "../../../Curso/Aprendizados/Poderes/INF213.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::FilaCircular;

    /// As bordas ligadas, tracejadas e andando: o traco, o vao e a rapidez (px, px/s). Uma desce e a
    /// outra sobe - a fila dando a volta.
    constexpr float kTraco = 10.0f;
    constexpr float kVaoDoTraco = 8.0f;
    constexpr float kAndamento = 60.0f;
    /// As bordas ligadas ficam a isto da moldura, para dentro (px): embaixo dela, ninguem as via.
    constexpr float kDaMoldura = 5.0f;
    /// A saida, na altura do aluno: duas divisas para fora em cada borda, a isto dela e uma da outra (px),
    /// indo e voltando kVaivem px, a kPulso rad/s.
    constexpr float kDaSaida = 12.0f;
    constexpr float kDivisa = 9.0f;
    constexpr float kVaivem = 4.0f;
    constexpr float kPulso = 9.0f;
    /// As bordas apagam neste tempo antes do fim da vez (s).
    constexpr float kApagando = 0.5f;
    /// O clarao da saida e da chegada (px).
    constexpr float kClarao = 58.0f;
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
            campo.DarImpeto(Aprendizados::Impulso::kDepoisDoSalto);
            campo.Avisar(Campo::Feito::DeuAVolta, chegada);
            const float xDoCarimbo = std::clamp(chegada.x, f.x + kMargemDoCarimbo, f.x + f.w - kMargemDoCarimbo);
            mCarimbo.Bater("(i + 1) % n", Vector2(xDoCarimbo, chegada.y - 44.0f), campo.Cor());
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const float t = Agora();
            if (kRitmo.Agindo(t)) {
                const Hud::Caixa area = campo.DentroDaMoldura();
                const float fim = kRitmo.Comeco(kRitmo.Vezes(t) - 1) + kRitmo.duracao;
                const float alfa = std::clamp((fim - t) / kApagando, 0.0f, 1.0f);
                const SDL_Color cor = ComAlfa(campo.Cor(), 0.3f + 0.6f * alfa);
                const float periodo = kTraco + kVaoDoTraco;
                const float fase = std::fmod(t * kAndamento, periodo);
                const float x0 = area.esquerda + kDaMoldura;
                const float x1 = area.direita - kDaMoldura;
                const float topo = area.topo;
                const float baixo = area.baixo;
                for (float y = topo - periodo + fase; y < baixo; y += periodo) {
                    // A esquerda desce...
                    const float a = std::max(topo, y);
                    const float z = std::min(baixo, y + kTraco);
                    if (z > a) Grossa(l, Vector2(x0, a), Vector2(x0, z), 3.0f, cor);
                    // ...e a direita sobe.
                    const float ra = std::max(topo, topo + baixo - y - kTraco);
                    const float rz = std::min(baixo, topo + baixo - y);
                    if (rz > ra) Grossa(l, Vector2(x1, ra), Vector2(x1, rz), 3.0f, cor);
                }
                const float y = campo.Centro().y;
                const float vai = kVaivem * std::sin(t * kPulso);
                for (const float lado : {-1.0f, 1.0f}) {
                    for (int k = 1; k <= 2; ++k) {
                        const Vector2 ponta((lado < 0.0f ? x0 : x1) - lado * (kDaSaida * static_cast<float>(k) - vai), y);
                        Grossa(l, ponta, ponta + Vector2(-lado * kDivisa, -kDivisa), 3.0f, cor);
                        Grossa(l, ponta, ponta + Vector2(-lado * kDivisa, kDivisa), 3.0f, cor);
                    }
                }
            }
            // A saida e a chegada: um clarao em cada uma.
            for (const Anel& a : mAneis) Clarao(l, a.onde, kClarao, a.idade / kVidaDaVolta, campo.Cor());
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

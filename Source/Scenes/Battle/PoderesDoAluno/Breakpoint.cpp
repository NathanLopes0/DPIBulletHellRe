//
// O breakpoint (INF 110, o Andre) valendo na luta: o primeiro tiro do professor que chega a 60 px do
// aluno para ali por 1,5 s, como num depurador; um a cada 2 s. O aluno sai do caminho com calma, e o
// tiro segue depois.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>

#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF110.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Breakpoint;

    /// O tiro parado: o ponteiro guardado so e o mesmo tiro se a idade bate - o pool o recicla. A mesma
    /// folga do HLT.
    constexpr float kFolgaDaIdade = 0.15f;
    /// O circulo do breakpoint, o da margem do editor (px): a esquerda do tiro, como na margem, porque o
    /// desenho do tiro cobre o que fica embaixo dele.
    constexpr float kRaioDoPonto = 9.0f;
    constexpr float kMargem = 36.0f;
    /// A linha em que parou, realcada como no editor: ate onde vai a direita do tiro e a meia altura (px).
    constexpr float kLinhaAte = 112.0f;
    constexpr float kMeiaLinha = 13.0f;
    constexpr float kPulso = 8.0f;

    Vector2 CentroDe(const BossProjectile& p) {
        const auto* colisor = p.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : p.GetPosition();
    }

    class Breakpoint final : public Poder {
    public:
        explicit Breakpoint(Campo& campo) : mCarimbo(campo), mLinha(campo.Texto(17, 140)) {
            mLinha->SetColor(ParaVector3(campo.Cor()));
        }

        void Atualizar(Campo& /*campo*/, const float deltaTime) override { mCarimbo.Andar(deltaTime); }

        /// Antes das colisoes: o parado volta para onde parou; acabada a parada, segue com a velocidade
        /// de antes; e, podendo, o primeiro que chega perto para. Os ponteiros guardados so servem de
        /// chave: so os tiros vivos deste quadro (Campo::TirosSoltos) sao tocados.
        void AntesDasColisoes(Campo& campo) override {
            const float t = Agora();
            const float agora = campo.Relogio();
            const std::vector<BossProjectile*> soltos = campo.TirosSoltos();
            if (mParado) {
                BossProjectile* p = Achar(soltos, agora);
                const bool parado = t - mUltimo < kParada;
                // So a posicao fica presa: a velocidade nao e tocada, e o tiro segue com ela no fim. Assim
                // outro poder que guarda e devolve a velocidade (o HLT) nunca guarda um zero daqui.
                if (p && parado) p->SetPosition(mParado->posicao);
                if (!parado || !p) {
                    mParado.reset();
                    campo.Avisar(Campo::Feito::TiroSeguiu, campo.Centro());
                }
            }
            if (mParado || !Pode(t, mUltimo)) return;
            // O primeiro que chega: o mais perto, dentro do alcance, entre os que vem na direcao do aluno
            // e o machucariam (o parado, o que se afasta e o da classe dele nao gastam a vez).
            const Vector2 c = campo.Centro();
            BossProjectile* alvo = nullptr;
            float perto = kAlcance * kAlcance;
            for (BossProjectile* p : soltos) {
                if (p->Classe() >= 0 && p->Classe() == campo.aluno.Classe()) continue;
                const auto* corpo = p->GetComponent<RigidBodyComponent>();
                const Vector2 ate = c - CentroDe(*p);
                if (!corpo || Vector2::Dot(corpo->GetVelocity(), ate) <= 0.0f) continue;
                const float d = ate.LengthSq();
                if (d <= perto) {
                    alvo = p;
                    perto = d;
                }
            }
            if (!alvo) return;
            mParado = Parado{alvo, alvo->GetPosition(), alvo->TempoDeVida(), agora};
            campo.Avisar(Campo::Feito::TiroParou, CentroDe(*alvo), alvo);
            mUltimo = t;
            mLinhaAtual = Linha(mVez++);
            Agiu();
            mCarimbo.Bater("break", CentroDe(*alvo) + Vector2(0.0f, -26.0f), campo.Cor());
            campo.Tocar("toque.wav", 35);
        }

        void Desenhar(Campo& campo) override {
            const bool visivel = mParado.has_value();
            mLinha->SetIsVisible(visivel);
            if (!visivel) return;
            BossProjectile* p = Achar(campo.TirosSoltos(), campo.Relogio());
            if (!p) return;
            // O circulo do breakpoint na margem, a esquerda do tiro parado, pulsando, e a linha dele realcada,
            // com o numero a direita.
            const Vector2 c = CentroDe(*p);
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 ponto = c - Vector2(kMargem, 0.0f);
            const Vector2 de(ponto.x, c.y - kMeiaLinha);
            const Vector2 ate(c.x + kLinhaAte, c.y + kMeiaLinha);
            l.Preencher(de, ate, campo.Cor(50));
            l.Acrescentar(de, Vector2(ate.x, de.y), campo.Cor(120));
            l.Acrescentar(Vector2(de.x, ate.y), ate, campo.Cor(120));
            l.Clarear(ponto, 26.0f, campo.Cor(static_cast<Uint8>(100.0f + 50.0f * std::sin(campo.Relogio() * kPulso))));
            Disco(l, ponto, kRaioDoPonto, campo.Cor());
            Circulo(l, ponto, kRaioDoPonto, campo.Cor(), 16);
            const std::string texto = "‖ linha " + std::to_string(mLinhaAtual);
            if (texto != mEscrito) {
                mEscrito = texto;
                mLinha->SetText(texto);
            }
            mLinha->GetOwner()->SetPosition(c + Vector2(66.0f, 0.0f));
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return EmT(Agora(), mUltimo);
        }

        /// Encher 'fracao' da espera (a redundancia, S12): o proximo pode parar antes. A parada em curso
        /// nao encurta.
        void Encher(Campo& /*campo*/, const float fracao) override {
            if (mUltimo < 0.0f || Agora() - mUltimo < kParada) return;
            mUltimo = std::max(Agora() - kEntre, mUltimo - fracao * kEntre);
        }

    private:
        struct Parado {
            const BossProjectile* tiro = nullptr;   ///< so a chave: nunca seguido
            Vector2 posicao;
            float idade = 0.0f;
            float desde = 0.0f;
        };

        /// O tiro parado entre os vivos deste quadro, se ainda e o mesmo (a idade bate).
        [[nodiscard]] BossProjectile* Achar(const std::vector<BossProjectile*>& soltos, const float agora) const {
            if (!mParado) return nullptr;
            for (BossProjectile* p : soltos) {
                if (p != mParado->tiro) continue;
                const float esperada = mParado->idade + (agora - mParado->desde);
                return std::fabs(p->TempoDeVida() - esperada) <= kFolgaDaIdade ? p : nullptr;
            }
            return nullptr;
        }

        Carimbo mCarimbo;
        DrawTextComponent* mLinha = nullptr;
        std::string mEscrito;
        std::optional<Parado> mParado;
        /// Quando o ultimo parou (relogio do poder); negativo nunca.
        float mUltimo = -1.0f;
        int mVez = 0;
        int mLinhaAtual = 0;
    };
}

    std::unique_ptr<Poder> CriarBreakpoint(Campo& campo) { return std::make_unique<Breakpoint>(campo); }
}

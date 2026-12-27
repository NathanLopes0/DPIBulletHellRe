//
// O Round Robin (INF 451, o Goulart) valendo na luta: a cada 15 s, por 4 s, os tiros do professor entram
// no rodizio - cada um ganha um grupo (1 a 4), e so o grupo da vez anda, por 0,35 s; os outros esperam
// parados. Os tiros sao reconhecidos pelo endereco e pela idade, como os do semaforo.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <unordered_map>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF451.h"

namespace PoderesDoAluno {
namespace {

    namespace R = Aprendizados::RoundRobin;

    /// O tiro guardado so e o mesmo se a idade bate (o pool recicla). A folga do semaforo.
    constexpr float kFolgaDaIdade = 0.15f;
    /// O relogio de quatro fatias a direita do aluno: o raio e quanto abaixo do centro dele (px).
    constexpr float kRelogio = 19.0f;
    constexpr float kDoAlunoY = 24.0f;
    /// O anel de quem anda (px).
    constexpr float kAnel = 13.0f;

    /// O arco da fatia 'grupo' do relogio em volta de 'c'.
    void Arco(DrawLinhasComponent& l, const Vector2 c, const float raio, const int grupo, const SDL_Color cor) {
        constexpr int kPedacos = 4;
        const float fatia = Math::TwoPi / static_cast<float>(R::kGrupos);
        const float comeco = fatia * static_cast<float>(grupo) - Math::Pi / 2.0f;
        Vector2 antes = c + Vector2(std::cos(comeco), std::sin(comeco)) * raio;
        for (int k = 1; k <= kPedacos; ++k) {
            const float a = comeco + fatia * static_cast<float>(k) / kPedacos;
            const Vector2 agora = c + Vector2(std::cos(a), std::sin(a)) * raio;
            Grossa(l, antes, agora, 2.0f, cor);
            antes = agora;
        }
    }

    class RoundRobin final : public Poder {
    public:
        explicit RoundRobin(Campo& campo)
            : mCarimbo(campo),
              mLugar(campo.Reservar(Campo::Lado::ADireita, 2.0f * kRelogio + 5.0f, 2.0f * kRelogio, Campo::Vez::SoAoAgir)) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            const float t = Agora();
            const int vezes = R::kRitmo.Vezes(t);
            if (vezes > mVezes) {
                mVezes = vezes;
                mTiros.clear();
                mProximo = 0;
                mCarimbo.Bater("quantum", campo.LugarDoCarimbo(), campo.Cor());
                campo.Tocar("toque.wav", 35);
            }
            if (!R::kRitmo.Agindo(t)) mTiros.clear();
        }

        /// Antes das colisoes: o grupo da vez segue; os outros voltam para onde esperam.
        void AntesDasColisoes(Campo& campo) override {
            const float t = Agora();
            if (!R::kRitmo.Agindo(t)) return;
            const int daVez = R::DaVez(t - R::kRitmo.Comeco(mVezes - 1));
            const float agora = campo.Relogio();
            std::unordered_map<const BossProjectile*, Estado> vivos;
            for (BossProjectile* p : campo.TirosSoltos()) {
                auto it = mTiros.find(p);
                Estado e;
                if (it != mTiros.end() &&
                    std::fabs(p->TempoDeVida() - (it->second.idade + (agora - it->second.desde))) <= kFolgaDaIdade) {
                    e = it->second;
                } else {
                    e = Estado{p->TempoDeVida(), agora, p->GetPosition(), mProximo++ % R::kGrupos};
                }
                if (e.grupo == daVez) {
                    e.posicao = p->GetPosition();
                } else {
                    p->SetPosition(e.posicao);
                }
                vivos[p] = e;
            }
            mTiros = std::move(vivos);
            mDaVez = daVez;
        }

        void Desenhar(Campo& campo) override {
            const float t = Agora();
            if (!R::kRitmo.Agindo(t)) return;
            DrawLinhasComponent& l = campo.Linhas();
            // De que grupo e cada um: parado, o arco da fatia dele no relogio; na vez dele, o anel inteiro.
            for (const auto& [p, e] : mTiros) {
                if (e.grupo == mDaVez) Circulo(l, e.posicao, kAnel, campo.Cor(200), 10);
                else Arco(l, e.posicao, kAnel, e.grupo, campo.Cor(150));
            }
            // O relogio de quatro fatias, perto do aluno, girando com o quantum.
            const std::optional<Vector2> lugar = campo.Onde(mLugar);
            if (!lugar) return;
            const Vector2 c = *lugar + Vector2(kRelogio, kDoAlunoY);
            Circulo(l, c, kRelogio, campo.Cor(200), 20);
            // A fatia da vez, cheia.
            const float fatia = Math::TwoPi / static_cast<float>(R::kGrupos);
            const float comeco = fatia * static_cast<float>(mDaVez) - Math::Pi / 2.0f;
            constexpr int kPedacos = 6;
            for (int k = 0; k < kPedacos; ++k) {
                const float a0 = comeco + fatia * static_cast<float>(k) / kPedacos;
                const float a1 = comeco + fatia * static_cast<float>(k + 1) / kPedacos;
                l.Triangulo(c, c + Vector2(std::cos(a0), std::sin(a0)) * kRelogio,
                            c + Vector2(std::cos(a1), std::sin(a1)) * kRelogio, campo.Cor(170));
            }
            for (int k = 0; k < R::kGrupos; ++k) {
                const float a = Math::TwoPi * static_cast<float>(k) / static_cast<float>(R::kGrupos) - Math::Pi / 2.0f;
                l.Acrescentar(c, c + Vector2(std::cos(a), std::sin(a)) * kRelogio, campo.Cor(90));
            }
            const float meio = comeco + 0.5f * fatia;
            Grossa(l, c, c + Vector2(std::cos(meio), std::sin(meio)) * (kRelogio - 3.0f), 2.5f, kBranco);
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return R::kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &R::kRitmo; }

    private:
        struct Estado {
            float idade = 0.0f;   ///< a idade dele quando entrou no rodizio
            float desde = 0.0f;   ///< o relogio da luta quando entrou
            Vector2 posicao;      ///< onde ele espera (ou onde estava, andando)
            int grupo = 0;
        };

        Carimbo mCarimbo;
        Campo::Reserva mLugar;
        std::unordered_map<const BossProjectile*, Estado> mTiros;
        int mProximo = 0;
        int mVezes = 0;
        int mDaVez = 0;
    };
}

    std::unique_ptr<Poder> CriarRoundRobin(Campo& campo) { return std::make_unique<RoundRobin>(campo); }
}

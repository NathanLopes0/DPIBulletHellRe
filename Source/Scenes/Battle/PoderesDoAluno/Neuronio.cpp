//
// O neuronio (INF 420, o Julio) valendo na luta: cada raspao e uma sinapse, que pesa mais quanto mais rente o
// tiro passou. No limiar, o neuronio dispara: um pulso corre ate o professor.
//

#include "Campo.h"
#include "TirosDoProfessor.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <vector>

#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/CombosEmCampo.h"
#include "../../../Curso/Aprendizados/Poderes/INF420.h"
#include "../../../Regras/Raspao.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Neuronio;

    /// O potencial em volta do aluno: por fora da faixa do raspao (px).
    constexpr float kPorFora = 9.0f;
    /// A sinapse: de onde ela vem (px, da faixa para fora) e quanto fica na tela (s).
    constexpr float kDendrito = 10.0f;
    constexpr float kVidaDaSinapse = 0.45f;
    /// O axonio fica aceso depois que o pulso chega (s).
    constexpr float kApaga = 0.35f;

    class Neuronio final : public Poder {
    public:
        explicit Neuronio(Campo& campo) : mCarimbo(campo) {
            // O off-by-one alarga a faixa depois dos poderes criados: conta ja com ela larga.
            campo.EmVolta(Raspao::kAlcance * Aprendizados::OffByOne::kMaisLarga + kPorFora + kDendrito);
        }

        void ComecarDeUm() override { mCorpo.ComecarDeUm(); }

        void AoRaspar(Campo& campo, const BossProjectile& tiro, const Aprendizados::Raspoes::TiroRente& /*rente*/) override {
            // O tiro acabou de entrar na faixa, e ainda chega mais perto: o peso so se sabe quando ele se afasta.
            mPassando.push_back({Lembrado(tiro, campo.Relogio()), Folga(campo, tiro), CentroDoTiro(tiro)});
        }

        /// O tiro que acertou o aluno nao e sinapse.
        void AoSerAcertado(Campo& /*campo*/) override { mPassando.clear(); }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            mCorpo.Andar(deltaTime);
            for (Sinapse& s : mSinapses) s.idade += deltaTime;
            mSinapses.erase(std::remove_if(mSinapses.begin(), mSinapses.end(),
                                           [](const Sinapse& s) { return s.idade > kVidaDaSinapse; }),
                            mSinapses.end());
            Seguir(campo);
            if (mPulso >= 0.0f) {
                const float antes = mPulso;
                mPulso += deltaTime;
                if (antes < kPulso && mPulso >= kPulso) campo.Acertar(campo.Centro(), kVale);
                if (mPulso > kPulso + kApaga) mPulso = -1.0f;
            }
            // Um pulso por vez, e so com professor na outra ponta.
            if (mDisparos <= 0 || mPulso >= 0.0f || !campo.CentroDoProfessor(campo.Centro())) return;
            --mDisparos;
            mPulso = 0.0f;
            Agiu();
            mCarimbo.Bater("disparou!", campo.LugarDoCarimbo(), kBranco);
            campo.Tocar("toque.wav", 50);
            campo.Avisar(Campo::Feito::Disparou, campo.Centro());
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = campo.Centro();
            const float raio = campo.aluno.AlcanceDoRaspao() + kPorFora;
            // As sinapses: um dendrito de cada tiro que passou, mais grosso quanto mais pesa.
            for (const Sinapse& s : mSinapses) {
                const float u = s.idade / kVidaDaSinapse;
                const Vector2 fora = c + s.rumo * (raio + kDendrito);
                Grossa(l, fora, c + s.rumo * raio, 2.0f * static_cast<float>(s.peso), ComAlfa(kBranco, 1.0f - u));
                Disco(l, fora + (c - fora) * std::min(1.0f, 2.0f * u), 2.0f + static_cast<float>(s.peso), ComAlfa(kBranco, 1.0f - u));
            }
            // O potencial: o anel que se fecha ate o limiar, de baixo para cima pelos dois lados.
            constexpr int kPedacos = 14;
            const float ate = Math::Pi * mCorpo.Fracao();
            for (const float lado : {-1.0f, 1.0f}) {
                const auto em = [&](const float u) {
                    const float a = 0.5f * Math::Pi + lado * ate * u;
                    return c + Vector2(std::cos(a), std::sin(a)) * raio;
                };
                for (int k = 0; k < kPedacos && ate > 0.0f; ++k) {
                    Grossa(l, em(static_cast<float>(k) / kPedacos), em(static_cast<float>(k + 1) / kPedacos), 4.0f, campo.Cor(230));
                }
            }
            const std::optional<Vector2> professor = campo.CentroDoProfessor(c);
            if (mPulso < 0.0f || !professor) return;
            // O axonio, ondulado, com o pulso correndo nele.
            const float corre = std::min(1.0f, mPulso / kPulso);
            const float alfa = 1.0f - std::max(0.0f, mPulso - kPulso) / kApaga;
            constexpr int kTrechos = 18;
            for (int k = 0; k < kTrechos; ++k) {
                const float u = static_cast<float>(k) / kTrechos;
                if (u > corre) break;
                const float brilho = std::clamp(1.0f - 3.0f * (corre - u), 0.35f, 1.0f);
                Grossa(l, NoAxonio(c, *professor, u), NoAxonio(c, *professor, u + 1.0f / kTrechos), 4.0f,
                       ComAlfa(brilho > 0.6f ? kBranco : campo.Cor(), brilho * alfa));
            }
            Clarao(l, *professor, 60.0f, (mPulso - kPulso) / kApaga, kBranco);
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return mDisparos > 0 ? Aprendizados::Recarga{false, 1.0f} : mCorpo.NaGrade();
        }

    private:
        /// Um tiro que ainda atravessa a faixa: a menor folga ate agora (px), e onde ele estava nela.
        struct Passando {
            Lembrado quem;
            float folga = 0.0f;
            Vector2 onde;
        };
        struct Sinapse {
            Vector2 rumo;   ///< do aluno para o tiro (unitario)
            int peso = 1;
            float idade = 0.0f;
        };

        static float RaioDoAluno(const Campo& campo) {
            const auto* colisor = campo.aluno.GetComponent<CircleColliderComponent>();
            return colisor ? colisor->GetRadius() : 0.0f;
        }

        /// Entre a borda do tiro e a do aluno (px).
        static float Folga(const Campo& campo, const BossProjectile& tiro) {
            return (CentroDoTiro(tiro) - campo.Centro()).Length() - RaioDoTiro(tiro) - RaioDoAluno(campo);
        }

        /// Ponto 'u' (0 a 1) do axonio de 'de' a 'ate'.
        static Vector2 NoAxonio(const Vector2 de, const Vector2 ate, const float u) {
            const Vector2 d = ate - de;
            const float comprimento = std::max(1.0f, d.Length());
            const Vector2 lado(-d.y / comprimento, d.x / comprimento);
            return de + d * u + lado * (14.0f * std::sin(2.0f * Math::TwoPi * u) * std::sin(Math::Pi * u));
        }

        /// Cada um que comecou a se afastar, ou sumiu, vira uma sinapse.
        void Seguir(Campo& campo) {
            if (mPassando.empty()) return;
            const std::vector<BossProjectile*> soltos = campo.TirosSoltos();
            std::vector<Passando> ainda;
            for (Passando& passa : mPassando) {
                const auto tiro = std::find_if(soltos.begin(), soltos.end(),
                                               [&](const BossProjectile* p) { return passa.quem.E(*p, campo.Relogio()); });
                if (tiro != soltos.end()) {
                    const float folga = Folga(campo, **tiro);
                    if (folga < passa.folga) {
                        passa.folga = folga;
                        passa.onde = CentroDoTiro(**tiro);
                        ainda.push_back(passa);
                        continue;
                    }
                }
                Somar(campo, passa);
            }
            mPassando = std::move(ainda);
        }

        void Somar(const Campo& campo, const Passando& passa) {
            // No periodo refratario ela nao soma, e por isso nao se desenha.
            if (mCorpo.Refratario()) return;
            const int peso = Peso(passa.folga, campo.aluno.AlcanceDoRaspao() - RaioDoAluno(campo));
            Vector2 rumo = passa.onde - campo.Centro();
            if (rumo.LengthSq() < 1.0f) rumo = Vector2(0.0f, -1.0f);
            rumo.Normalize();
            mSinapses.push_back({rumo, peso, 0.0f});
            if (mCorpo.Somar(peso)) ++mDisparos;
        }

        Carimbo mCarimbo;
        Corpo mCorpo;
        std::vector<Passando> mPassando;
        std::vector<Sinapse> mSinapses;
        /// Quantos disparos esperam o axonio livre, e ha quanto tempo saiu o de agora (s); negativo, nenhum.
        int mDisparos = 0;
        float mPulso = -1.0f;
    };
}

    std::unique_ptr<Poder> CriarNeuronio(Campo& campo) { return std::make_unique<Neuronio>(campo); }
}

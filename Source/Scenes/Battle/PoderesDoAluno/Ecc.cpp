//
// O ECC (INF 250, o Ricardo) valendo na luta: armado, o codigo de correcao de erro desfaz o proximo
// acerto - o acerto vira um bit virado, e o ECC o desvira. Arma de novo 15 s depois.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF250.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Ecc;

    /// A palavra em cima do aluno: o lado de cada bit e o vao entre eles (px).
    constexpr float kBit = 7.0f;
    constexpr float kVaoDoBit = 2.5f;
    /// Os bits e, separado, o de paridade (px).
    constexpr float kSepara = 3.0f;
    constexpr float kLargura = static_cast<float>(kBits + 1) * kBit + static_cast<float>(kBits) * kVaoDoBit + kSepara;
    /// O clarao da correcao em volta do aluno (px).
    constexpr float kClarao = 66.0f;
    /// O bit virado, antes de o ECC o desvirar.
    constexpr SDL_Color kVermelho{235, 90, 90, 255};

    class Ecc final : public Poder {
    public:
        explicit Ecc(Campo& campo)
            : mCarimbo(campo), mLugar(campo.Reservar(Campo::Lado::EmCima, kLargura, kBit + 5.0f, Campo::Vez::Sempre)) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            // Na metade da correcao, o bit volta: corrigido.
            if (mUltima >= 0.0f && !mAvisouCorrigido && Agora() - mUltima >= kCorrigindo / 2.0f) {
                mAvisouCorrigido = true;
                mCarimbo.Bater("ECC: corrigido", campo.LugarDoCarimbo(), kVerde);
            }
        }

        /// Armado, o acerto nao tira nota: e um bit corrigido.
        bool DesfazerOAcerto(Campo& campo) override {
            const float t = Agora();
            if (!Armado(t, mUltima)) return false;
            mUltima = t;
            Agiu();
            mAvisouCorrigido = false;
            mBit = (mBit + 3) % kBits;
            // O acerto nao houve: sem o pisca de quem apanhou (Colisoes ja o ligou), so uma protecao
            // curta - o tiro que encostou nao acerta de novo no quadro seguinte.
            campo.aluno.DefinirInvencivel(false);
            campo.aluno.Proteger(kCorrigindo);
            mCarimbo.Bater("bit virado", campo.LugarDoCarimbo(), kVermelho);
            campo.Tocar("destrancou.wav");
            return true;
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const float t = Agora();
            const Vector2 c = campo.Centro();
            const Aprendizados::Recarga r = EmT(t, mUltima);
            const bool armado = Armado(t, mUltima);
            const bool corrigindo = r.agindo;
            // Os bits e, separado, o de paridade; armado, todos acesos; recarregando, acendendo um a um.
            const int acesos = armado ? kBits : static_cast<int>(std::floor(r.cheia * static_cast<float>(kBits)));
            const std::optional<Vector2> lugar = campo.Onde(mLugar);
            const Vector2 canto = lugar.value_or(c) - Vector2(0.5f * kLargura, kBit);
            for (int k = 0; lugar && k <= kBits; ++k) {
                const bool paridade = k == kBits;
                const float x = canto.x + static_cast<float>(k) * (kBit + kVaoDoBit) + (paridade ? kSepara : 0.0f);
                const float y = canto.y;
                SDL_Color cor = (paridade ? armado : k < acesos) ? campo.Cor(230) : campo.Cor(70);
                if (corrigindo && k == mBit) {
                    // Virado no comeco, desvirado no fim.
                    const bool virado = t - mUltima < kCorrigindo / 2.0f;
                    cor = virado ? kVermelho : kVerde;
                }
                Retangulo(l, Vector2(x, y), Vector2(x + kBit, y + kBit), cor);
                if (cor.a > 100) l.Preencher(Vector2(x, y), Vector2(x + kBit, y + kBit), ComAlfa(cor, 0.7f));
            }
            // A correcao: vermelho enquanto o bit esta virado, verde quando volta.
            if (corrigindo) {
                const float u = (t - mUltima) / kCorrigindo;
                Clarao(l, c, kClarao, std::fmod(2.0f * u, 1.0f), u < 0.5f ? kVermelho : kVerde);
            }
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return EmT(Agora(), mUltima);
        }

        /// Encher (a redundancia, S12): arma mais cedo - o relogio dele adianta, sem passar da hora de
        /// armar. Corrigindo, nada muda.
        void Encher(Campo& /*campo*/, const float fracao) override {
            const float t = Agora();
            if (Armado(t, mUltima) || EmT(t, mUltima).agindo) return;
            const float arma = mUltima < 0.0f ? kPrimeiro : mUltima + kRecarga;
            const float espera = mUltima < 0.0f ? kPrimeiro : kRecarga - kCorrigindo;
            Relogio().t = std::min(arma, t + fracao * espera);
        }

    private:
        Carimbo mCarimbo;
        Campo::Reserva mLugar;
        /// Quando corrigiu pela ultima vez (s de luta); negativo nunca.
        float mUltima = -1.0f;
        bool mAvisouCorrigido = true;
        /// O bit que vira: cada correcao, um outro.
        int mBit = 0;
    };
}

    std::unique_ptr<Poder> CriarEcc(Campo& campo) { return std::make_unique<Ecc>(campo); }
}

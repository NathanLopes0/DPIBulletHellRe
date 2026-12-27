//
// O lote (INF 420, o Julio) valendo na luta: com o foco segurado o aluno para de atirar, e as Duvidas vao para
// o lote. Ao soltar, ele inteiro sai para cima de uma vez. Os poderes de tiro
// que seguem o professor contam as Duvidas dele como as do gatilho (Campo::ContaParaSeguir).
//

#include "FocoEmCampo.h"

#include <algorithm>
#include <string>

#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF420.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Lote;

    constexpr int kLinhas = (kMaximo + kColunas - 1) / kColunas;
    /// O lado de cada Duvida na matriz (px).
    constexpr float kLado = 5.0f;
    /// O lote sai uma linha por vez, a cada tanto (s): juntas demais, elas pareceriam uma so.
    constexpr float kEntreLinhas = 0.035f;
    /// Meia matriz, com a folga dos colchetes (px).
    const Vector2 kMetade(0.5f * kCelula * static_cast<float>(kColunas) + 3.0f, 0.5f * kCelula * static_cast<float>(kLinhas) + 3.0f);
    /// De quanto acima do centro do aluno as Duvidas saem (px): sempre dali, onde quer que a matriz se desenhe.
    constexpr float kAcima = 59.0f;

    class Lote final : public PoderDoFoco {
    public:
        explicit Lote(Campo& campo)
            : PoderDoFoco(campo),
              mLugar(campo.Reservar(Campo::Lado::EmCima, 2.0f * kMetade.x + 3.0f, 2.0f * kMetade.y, Campo::Vez::Colado)) {
            campo.aluno.SegurarOTiroNoFoco(true);
        }

        void Desenhar(Campo& campo) override {
            const int tem = Quantas(mConta.Fracao());
            const std::optional<Vector2> lugar = campo.Onde(mLugar);
            if ((tem <= 0 && !Segurando() && mSaem <= 0) || !lugar) return;
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 meio = *lugar - Vector2(0.0f, kMetade.y);
            const bool cheio = tem >= kMaximo;
            // Os colchetes da matriz, um de cada lado.
            const SDL_Color cor = cheio ? kBranco : campo.Cor(200);
            for (const float lado : {-1.0f, 1.0f}) {
                const float x = meio.x + lado * kMetade.x;
                Grossa(l, Vector2(x, meio.y - kMetade.y), Vector2(x, meio.y + kMetade.y), 2.5f, cor);
                for (const float y : {meio.y - kMetade.y, meio.y + kMetade.y}) Grossa(l, Vector2(x, y), Vector2(x - lado * 6.0f, y), 2.5f, cor);
            }
            for (int k = 0; k < kMaximo; ++k) {
                const Vector2 onde = meio + Lugar(k), m(0.5f * kLado, 0.5f * kLado);
                l.Preencher(onde - m, onde + m, campo.Cor(k < tem ? 230 : 45));
            }
        }

        /// O lote enchendo; saindo, aceso.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (mSaem > 0) return {true, static_cast<float>(mSaem) / static_cast<float>(kMaximo)};
            return {false, mConta.Fracao()};
        }

        /// Encher (as conexoes): mais Duvidas no lote, que esperam ate a proxima vez que o aluno soltar o foco.
        void Encher(Campo& /*campo*/, const float fracao) override { mConta.Encher(fracao); }
        /// O que sai nao impede o proximo de encher.
        [[nodiscard]] bool CabeMais(const Campo& /*campo*/) const override { return !mConta.Cheia(); }

    private:
        /// O lote junta as Duvidas que o botao atiraria: com o tiro travado nao ha o que juntar, e com o SIMD, em
        /// que sairiam duas por vez, ele enche tantas vezes mais depressa.
        void NoFoco(Campo& campo, const float segundos) override {
            if (campo.aluno.TiroTravado()) return;
            const bool faltava = !mConta.Cheia();
            mConta.Andar(segundos * static_cast<float>(campo.pistas));
            if (faltava && mConta.Cheia()) campo.Tocar("powerup.wav", 45);
        }

        void AoSoltar(Campo& campo) override {
            const int tem = Quantas(mConta.Fracao());
            mConta.Esvaziar();
            if (tem <= 0) return;
            mSaem += tem;
            mProxima = 0.0f;
            Carimbar(campo, "batch = " + std::to_string(tem));
            campo.Tocar("carimbo.wav", 45);
            Agiu();
        }

        void Andar(Campo& campo, const float deltaTime) override {
            if (mSaem <= 0) return;
            mProxima -= deltaTime;
            while (mSaem > 0 && mProxima <= 0.0f) {
                mProxima += kEntreLinhas;
                const Vector2 meio = campo.Centro() - Vector2(0.0f, kAcima);
                // A linha da frente sai primeiro, e a de tras com o que sobrou.
                const int linha = std::min(kColunas, mSaem);
                for (int k = 0; k < linha; ++k) {
                    const Vector2 de = meio + Lugar(k);
                    if (const auto* duvida = campo.aluno.DispararExtra(de, Vector2(0.0f, -1.0f))) campo.MarcarDoLote(duvida->Id());
                }
                mSaem -= linha;
            }
        }

        Campo::Reserva mLugar;
        Aprendizados::Foco::Conta mConta{kSegundos};
        /// As que ainda vao sair, e em quanto tempo sai a proxima linha (s).
        int mSaem = 0;
        float mProxima = 0.0f;
    };
}

    std::unique_ptr<Poder> CriarLote(Campo& campo) { return std::make_unique<Lote>(campo); }
}

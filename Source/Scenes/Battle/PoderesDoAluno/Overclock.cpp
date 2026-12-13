//
// O overclock (INF 250, o Ricardo) valendo na luta: o clock sobe sozinho e, em 8 GHz, arranca.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <deque>
#include <string>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF250.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Overclock;

    /// Quanto o rastro do arranque fica na tela depois de passar (s).
    constexpr float kVidaDoRastro = 0.35f;
    /// O mostrador aparece daqui para cima (GHz): o aluno ve o arranque chegando, e o resto do tempo
    /// a onda basta.
    constexpr float kMostradorDesde = 4.0f;

    class Overclock final : public Poder {
    public:
        explicit Overclock(Campo& campo) : mCarimbo(campo), mMostrador(campo.Texto(15, 80)) {
            // O aluno para no campo com o centro a uma altura do desenho do fundo, e o desenho dele vai
            // ate meia altura abaixo disso (Player::PrenderNoCampo, MolduraDoCampo).
            const SDL_FRect area = campo.batalha.GetPlayfieldBounds();
            const auto* desenho = campo.aluno.GetComponent<DrawAnimatedComponent>();
            const float altura = desenho ? static_cast<float>(desenho->GetSpriteHeight()) : 48.0f;
            mFundoVisivel = area.y + area.h - altura / 2.0f;
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            for (PontoDoRastro& p : mRastro) p.idade += deltaTime;
            while (!mRastro.empty() && mRastro.front().idade > kVidaDoRastro) mRastro.pop_front();

            const float t = Agora();
            const int vezes = kRitmo.Vezes(t);
            if (vezes > mVezes) {
                // 8 GHz: arranca.
                mVezes = vezes;
                campo.aluno.Impulsionar(kArranque, kFator);
                mProximaBorda = 0.0f;
                mCarimbo.Bater("8 GHz", campo.Centro() + Vector2(0.0f, -42.0f), kBranco);
                campo.Tocar("powerup.wav", 40);
            }
            if (!kRitmo.Agindo(t)) return;
            mRastro.push_back({campo.Centro(), 0.0f});
            // Uma Duvida a mais em cada borda do clock.
            mProximaBorda -= deltaTime;
            if (mProximaBorda <= 0.0f) {
                mProximaBorda += kEntreBordas;
                campo.aluno.DispararExtra(campo.Centro(), Vector2(0.0f, -1.0f));
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = campo.Centro();
            const float t = Agora();
            const bool arrancando = kRitmo.Agindo(t);
            const float clock = Clock(t);

            // Subindo: a onda quadrada embaixo dele acelera com o clock, mais forte quanto mais perto
            // dos 8 GHz, e o mostrador diz quanto na segunda metade. Colado no fundo do campo nao cabe
            // embaixo: os dois vao para cima da cabeca. Restaurando, a volta e da VM: o clock some.
            bool mostrador = false;
            if (!arrancando && !campo.restaurando) {
                const SDL_FRect area = campo.batalha.GetPlayfieldBounds();
                const float precisa = c.y + 58.0f;
                if (!mOndaEmCima && precisa > mFundoVisivel) mOndaEmCima = true;
                if (mOndaEmCima && precisa + 16.0f <= mFundoVisivel) mOndaEmCima = false;
                const bool embaixo = !mOndaEmCima;
                const float x0 = std::max(c.x - 34.0f, area.x + 2.0f);
                const float x1 = std::min(c.x + 34.0f, area.x + area.w - 2.0f);
                const float u = (clock - kClockMinimo) / (kClockMaximo - kClockMinimo);
                const SDL_Color cor = Campo::Cor(static_cast<Uint8>(70.0f + 170.0f * u));
                OndaQuadrada(l, x0, x1, embaixo ? c.y + 30.0f : c.y - 36.0f, 34.0f / clock, 9.0f, t * 40.0f * clock, cor);
                if (clock >= kMostradorDesde) {
                    mostrador = true;
                    mMostrador->SetText(std::to_string(static_cast<int>(std::floor(clock))) + " GHz");
                    mMostrador->SetColor(ParaVector3(clock >= kClockMaximo - 1.0f ? kBranco : Campo::Cor()));
                    const Vector2 onde(std::clamp(c.x, area.x + 40.0f, area.x + area.w - 40.0f),
                                       embaixo ? c.y + 46.0f : c.y - 52.0f);
                    mMostrador->GetOwner()->SetPosition(onde);
                    // Em cima do titulo da janela da VM o mostrador sai; a onda fica, e ela tambem diz
                    // o clock.
                    if (campo.tituloDaVm) {
                        mostrador = std::fabs(onde.x - campo.tituloDaVm->x) >= 80.0f ||
                                    std::fabs(onde.y - campo.tituloDaVm->y) >= 18.0f;
                    }
                }
            }
            mMostrador->SetIsVisible(mostrador);

            // O rastro do arranque e a propria onda quadrada, que apaga atras dele.
            for (size_t i = 1; i < mRastro.size(); ++i) {
                const PontoDoRastro& a = mRastro[i - 1];
                const PontoDoRastro& b = mRastro[i];
                const Vector2 d = b.onde - a.onde;
                if (d.LengthSq() < 0.25f) continue;
                Vector2 lado(-d.y, d.x);
                lado.Normalize();
                const float sa = (i % 2 == 0) ? 5.0f : -5.0f;
                const SDL_Color cor = ComAlfa(Campo::Cor(), 1.0f - b.idade / kVidaDoRastro);
                l.Acrescentar(a.onde + lado * sa, b.onde + lado * sa, cor);
                l.Acrescentar(b.onde + lado * sa, b.onde - lado * sa, cor);
            }
            if (!arrancando) return;

            // No arranque, o aluno fica branco de quente e o ar treme em cima dele.
            const float u = 1.0f - kRitmo.EmT(t).cheia;
            Circulo(l, c, 17.0f + 2.0f * Math::Sin(t * 40.0f), ComAlfa(kBranco, 0.85f - 0.4f * u), 14);
            for (int k = -1; k <= 1; ++k) {
                const float x = c.x + 9.0f * static_cast<float>(k);
                for (int s = 0; s < 3; ++s) {
                    const float y0 = c.y - 22.0f - 7.0f * static_cast<float>(s);
                    const float onda = 3.0f * Math::Sin(t * 26.0f + static_cast<float>(s + k));
                    l.Acrescentar(Vector2(x + onda, y0), Vector2(x - onda, y0 - 7.0f), ComAlfa(kBranco, 0.7f));
                }
            }
        }

        /// Enche com o clock, de 1 a 8 GHz; no arranque, acesa, esvaziando.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        Carimbo mCarimbo;
        DrawTextComponent* mMostrador = nullptr;
        /// Os arranques ja dados.
        int mVezes = 0;
        float mProximaBorda = 0.0f;
        struct PontoDoRastro {
            Vector2 onde;
            float idade = 0.0f;
        };
        std::deque<PontoDoRastro> mRastro;
        /// A onda e o mostrador vao para cima da cabeca quando nao cabem embaixo; voltam com folga,
        /// para nao trocarem de lado a cada quadro.
        bool mOndaEmCima = false;
        /// Onde o desenho do aluno acaba, no fundo do campo (a moldura cobre o resto).
        float mFundoVisivel = 0.0f;
    };
}

    std::unique_ptr<Poder> CriarOverclock(Campo& campo) { return std::make_unique<Overclock>(campo); }
}

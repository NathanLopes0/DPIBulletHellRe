//
// O overclock (INF 250, o Ricardo) valendo na luta: cada raspao sobe o clock do aluno; em 8 GHz ele roda mais
// depressa que o professor, e por um tempo o professor e os tiros dele andam em camera lenta. Levar tiro
// esquenta, e o clock cai.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF250.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Overclock;

    /// O mostrador aparece daqui para cima (GHz): o aluno ve a camera lenta chegando, e o resto do tempo a onda
    /// basta.
    constexpr float kMostradorDesde = 5.0f;
    /// O andar da onda e do mostrador, quando vao para cima da cabeca (px).
    constexpr float kAltura = 32.0f;
    /// O acento do que esquenta: o clock perto do maximo.
    constexpr SDL_Color kQuente{255, 176, 84, 255};
    /// Cair de menos que isto (GHz) nao se anuncia.
    constexpr float kQuedaQueSeVe = 5.0f;
    /// O professor perde um quadro (Boss::Congelar): qualquer tempo menor que o do quadro.
    constexpr float kUmQuadro = 0.001f;
    /// O veu da camera lenta, por baixo dos tiros (o alfa, com a cor do aluno).
    constexpr Uint8 kVeu = 34;

    class Overclock final : public Poder {
    public:
        explicit Overclock(Campo& campo)
            : mCarimbo(campo), mMostrador(campo.Texto(15, 80)), mAndar(campo.andares.Reservar(kAltura, true)) {
            // O aluno para no campo com o centro a uma altura do desenho do fundo, e o desenho dele vai
            // ate meia altura abaixo disso (Player::PrenderNoCampo, MolduraDoCampo).
            const SDL_FRect area = campo.batalha.GetPlayfieldBounds();
            const auto* desenho = campo.aluno.GetComponent<DrawAnimatedComponent>();
            const float altura = desenho ? static_cast<float>(desenho->GetSpriteHeight()) : 48.0f;
            mFundoVisivel = area.y + area.h - altura / 2.0f;
        }

        void ComecarDeUm() override { mClock.ComecarDeUm(); }

        void AoRaspar(Campo& campo, const BossProjectile& /*tiro*/, const Aprendizados::Raspoes::TiroRente& /*rente*/) override {
            if (!mClock.Raspou()) return;
            Agiu();
            mCarimbo.Bater("8 GHz", campo.LugarDoCarimbo(), kBranco);
            campo.Tocar("powerup.wav", 80);
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            mClock.Andar(deltaTime);
            mFase += kRapidezDaOnda * mClock.Ghz() * deltaTime;
            if (!mClock.NoTurbo()) return;
            if (ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis()) gerente->Frear(kLento);
            if (ProfessorAnda(campo.Relogio())) return;
            for (Boss* corpo : campo.batalha.Corpos()) {
                if (corpo && corpo->GetState() == ActorState::Active) corpo->Congelar(kUmQuadro);
            }
        }

        /// Levou tiro: o clock esquenta, e cai.
        void AoSerAcertado(Campo& campo) override {
            const bool seVe = !mClock.NoTurbo() && mClock.Ghz() >= kQuedaQueSeVe;
            mClock.Esquentar();
            if (seVe) mCarimbo.Bater(EmGhz(mClock.Ghz()), campo.LugarDoCarimbo(), campo.Cor());
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = campo.Centro();
            const SDL_FRect area = campo.batalha.GetPlayfieldBounds();
            const bool turbo = mClock.NoTurbo();
            if (turbo) {
                l.Preencher(Vector2(area.x, area.y), Vector2(area.x + area.w, area.y + area.h), campo.Cor(kVeu));
                // O aluno, branco de quente, com o que falta da camera lenta em volta dele.
                const float falta = Math::TwoPi * mClock.Resta();
                constexpr int kPedacos = 24;
                const auto em = [&](const int k) {
                    const float a = -0.5f * Math::Pi + falta * static_cast<float>(k) / kPedacos;
                    return c + Vector2(std::cos(a), std::sin(a)) * 50.0f;
                };
                for (int k = 0; k < kPedacos; ++k) Grossa(l, em(k), em(k + 1), 4.0f, kBranco);
            }

            // A onda quadrada embaixo dele aperta e acelera com o clock, e o mostrador diz quanto na segunda
            // metade. Colado no fundo do campo nao cabe embaixo: os dois vao para cima da cabeca. Restaurando,
            // a volta e da VM: o clock some.
            bool mostrador = false;
            if (!campo.restaurando) {
                const float precisa = c.y + 58.0f;
                if (!mOndaEmCima && precisa > mFundoVisivel) mOndaEmCima = true;
                if (mOndaEmCima && precisa + 16.0f <= mFundoVisivel) mOndaEmCima = false;
                const bool embaixo = !mOndaEmCima;
                const float pe = c.y - campo.andares.Pe(mAndar);
                const float x0 = std::max(c.x - 34.0f, area.x + 2.0f);
                const float x1 = std::min(c.x + 34.0f, area.x + area.w - 2.0f);
                const float u = (mClock.Ghz() - kMinimo) / (kMaximo - kMinimo);
                const SDL_Color cor = turbo ? kBranco : campo.Cor(static_cast<Uint8>(90.0f + 150.0f * u));
                OndaQuadrada(l, x0, x1, embaixo ? c.y + 34.0f : pe - 5.0f, 34.0f / mClock.Ghz(), 9.0f, mFase, cor);
                if (mClock.Ghz() >= kMostradorDesde) {
                    mostrador = true;
                    mMostrador->SetText(EmGhz(mClock.Ghz()));
                    mMostrador->SetColor(ParaVector3(turbo ? kBranco : mClock.Ghz() >= kMaximo - kPorRaspao ? kQuente : campo.Cor()));
                    const Vector2 onde(std::clamp(c.x, area.x + 40.0f, area.x + area.w - 40.0f),
                                       embaixo ? c.y + 50.0f : pe - 22.0f);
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
        }

        /// Enche com o clock, de 3 a 8 GHz; da camera lenta ate esfriar, acesa, esvaziando.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override { return mClock.NaGrade(); }

    private:
        /// Quanto a onda anda por GHz (px/s).
        static constexpr float kRapidezDaOnda = 12.0f;

        static std::string EmGhz(const float ghz) { return std::to_string(static_cast<int>(std::floor(ghz))) + " GHz"; }

        Carimbo mCarimbo;
        DrawTextComponent* mMostrador = nullptr;
        int mAndar;
        Clock mClock;
        float mFase = 0.0f;
        /// A onda e o mostrador vao para cima da cabeca quando nao cabem embaixo; voltam com folga,
        /// para nao trocarem de lado a cada quadro.
        bool mOndaEmCima = false;
        /// Onde o desenho do aluno acaba, no fundo do campo (a moldura cobre o resto).
        float mFundoVisivel = 0.0f;
    };
}

    std::unique_ptr<Poder> CriarOverclock(Campo& campo) { return std::make_unique<Overclock>(campo); }
}

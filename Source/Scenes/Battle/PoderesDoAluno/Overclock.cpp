//
// O overclock (INF 250, o Ricardo) valendo na luta: o clock sobe sozinho, mais depressa perto do professor,
// e em 8 GHz a primeira corrida do aluno arranca. O desvio curto sai na velocidade de sempre, antes e no meio
// do arranque: mais rapido, ele passaria do ponto. Levar tiro na subida corta o clock pela metade.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <deque>
#include <string>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Impulso.h"
#include "../../../Curso/Aprendizados/Poderes/INF250.h"
#include "../../../Curso/Aprendizados/Poderes/INF331.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Overclock;

    /// Quanto o rastro do arranque fica na tela depois de passar (s).
    constexpr float kVidaDoRastro = 0.35f;
    /// O mostrador aparece daqui para cima (GHz): o aluno ve o arranque chegando, e o resto do tempo
    /// a onda basta.
    constexpr float kMostradorDesde = 4.0f;
    /// O arranque e renovado a cada quadro por este tempo (s).
    constexpr float kRenovar = 0.05f;
    /// A onda perto do professor, e o anel em volta dele: aparece a tanto (px) de entrar.
    constexpr SDL_Color kQuenteDeCor{255, 176, 84, 255};
    constexpr float kAnelDesde = 130.0f;
    /// Cair de menos que isto (GHz) nao se anuncia.
    constexpr float kQuedaQueSeVe = 3.0f;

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

            // O clock anda no relogio do poder: com o cache (S12), sobe mais depressa.
            const float t = Agora();
            const float dt = std::max(0.0f, t - mAntes);
            mAntes = t;
            const Vector2 c = campo.Centro();
            const Boss* professor = campo.ProfessorMaisPerto(c);
            mAtePerto = professor ? (CentroDo(*professor) - c).Length() - kPerto : kAnelDesde;
            Player& aluno = campo.aluno;
            // O arranque nao soma com outro impulso (Player::Impulsionar): com o de outro valendo, o clock
            // espera em 8 GHz.
            const bool livre = Aprendizados::Impulso::PodeRenovar(aluno.Impulsionado(), aluno.FatorDoImpulso(), kFator, mDono);
            const auto* corpo = aluno.GetComponent<RigidBodyComponent>();
            const int lado = corpo ? Aprendizados::Kleene::Direcao(corpo->GetVelocity()) : 0;
            mCorrendo = lado != 0 && lado == mLado ? mCorrendo + deltaTime : 0.0f;
            mLado = lado;
            if (mCiclo.Andar(dt, mAtePerto <= 0.0f, livre && mCorrendo >= kCorrida)) {
                Agiu();
                mProximaBorda = 0.0f;
                mCarimbo.Bater("8 GHz", c + Vector2(0.0f, -42.0f), kBranco);
                campo.Tocar("powerup.wav", 40);
            }
            mDono = mCiclo.Arrancando() && livre;
            if (mDono && mCorrendo >= kEmbalo) aluno.Impulsionar(kRenovar, kFator);
            if (!mCiclo.Arrancando()) return;
            mRastro.push_back({campo.Centro(), 0.0f});
            // Uma Duvida a mais em cada borda do clock.
            mProximaBorda -= deltaTime;
            if (mProximaBorda <= 0.0f) {
                mProximaBorda += kEntreBordas;
                campo.aluno.DispararExtra(campo.Centro(), Vector2(0.0f, -1.0f));
            }
        }

        /// Levou tiro: o clock cai pela metade.
        void AoSerAcertado(Campo& campo) override {
            const bool seVe = !mCiclo.Arrancando() && mCiclo.Clock() >= kQuedaQueSeVe;
            mCiclo.Cair();
            if (!seVe) return;
            const std::string queda = std::to_string(static_cast<int>(std::floor(mCiclo.Clock()))) + " GHz";
            mCarimbo.Bater(queda, campo.Centro() + Vector2(0.0f, -42.0f), campo.Cor());
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = campo.Centro();
            const float t = Agora();
            const bool arrancando = mCiclo.Arrancando();
            const float clock = mCiclo.Clock();
            const bool quente = mAtePerto <= 0.0f;

            // Chegando perto do professor, o anel em volta dele: dentro, o clock sobe mais depressa.
            if (!arrancando && mAtePerto < kAnelDesde) {
                if (const Boss* professor = campo.ProfessorMaisPerto(c)) {
                    const float alfa = quente ? 0.6f : 0.4f * (1.0f - mAtePerto / kAnelDesde);
                    Circulo(l, CentroDo(*professor), kPerto, ComAlfa(quente ? kQuenteDeCor : campo.Cor(), alfa), 48);
                }
            }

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
                const SDL_Color cor = quente ? ComAlfa(kQuenteDeCor, 0.5f + 0.5f * u)
                                             : campo.Cor(static_cast<Uint8>(70.0f + 170.0f * u));
                OndaQuadrada(l, x0, x1, embaixo ? c.y + 30.0f : c.y - 36.0f, 34.0f / clock, 9.0f, t * 40.0f * clock, cor);
                if (clock >= kMostradorDesde) {
                    mostrador = true;
                    mMostrador->SetText(std::to_string(static_cast<int>(std::floor(clock))) + " GHz");
                    mMostrador->SetColor(ParaVector3(clock >= kClockMaximo - 1.0f ? kBranco
                                                     : quente                    ? kQuenteDeCor
                                                                                 : campo.Cor()));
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
                const SDL_Color cor = ComAlfa(campo.Cor(), 1.0f - b.idade / kVidaDoRastro);
                l.Acrescentar(a.onde + lado * sa, b.onde + lado * sa, cor);
                l.Acrescentar(b.onde + lado * sa, b.onde - lado * sa, cor);
            }
            if (!arrancando) return;

            // No arranque, o aluno fica branco de quente e o ar treme em cima dele.
            const float u = 1.0f - mCiclo.NaGrade().cheia;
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
            return mCiclo.NaGrade();
        }

    private:
        static Vector2 CentroDo(const Boss& professor) {
            const auto* colisor = professor.GetComponent<CircleColliderComponent>();
            return colisor ? colisor->GetCenter() : professor.GetPosition();
        }

        Carimbo mCarimbo;
        DrawTextComponent* mMostrador = nullptr;
        Ciclo mCiclo;
        float mAntes = 0.0f;
        /// Quanto falta (px) para o aluno estar perto do professor; dentro, negativo.
        float mAtePerto = kAnelDesde;
        /// Para onde o aluno anda (Kleene::Direcao) e ha quanto tempo (s) para esse mesmo lado.
        int mLado = 0;
        float mCorrendo = 0.0f;
        /// Se o impulso valendo e o dele (Aprendizados::Impulso::PodeRenovar).
        bool mDono = false;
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

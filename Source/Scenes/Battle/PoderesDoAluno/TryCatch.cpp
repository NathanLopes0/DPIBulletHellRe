//
// O try/catch (INF 340, o Luizinho) valendo na luta: a cada 15 s, um bloco try se abre em volta do aluno
// por 3 s. O acerto que vier nele e capturado - nao tira nota -, e o finally responde com um leque de
// cinco Duvidas. Um acerto por bloco: capturado, ele fecha.
//

#include "Campo.h"

#include <array>
#include <cstddef>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF340.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::TryCatch;

    /// As chaves do bloco: a distancia do centro do aluno, a meia altura e a aba (px).
    constexpr float kLado = 34.0f;
    constexpr float kMeia = 34.0f;
    constexpr float kAba = 9.0f;
    constexpr float kTraco = 3.0f;
    /// A altura do "try" (px).
    constexpr float kRotulo = 18.0f;
    /// Ao capturar, as chaves se fecham no aluno neste tempo (s), num clarao (px).
    constexpr float kFecha = 0.45f;
    constexpr float kClarao = 74.0f;

    /// A chave em (x, y): '{' com 'lado' 1, '}' com -1.
    void Chave(DrawLinhasComponent& l, const float x, const float y, const float lado, const SDL_Color cor) {
        const float aba = kAba * lado;
        const std::array<Vector2, 7> pontos{Vector2(x + aba, y - kMeia), Vector2(x, y - kMeia + 7.0f),
                                            Vector2(x, y - 7.0f),        Vector2(x - aba, y),
                                            Vector2(x, y + 7.0f),        Vector2(x, y + kMeia - 7.0f),
                                            Vector2(x + aba, y + kMeia)};
        for (std::size_t k = 0; k + 1 < pontos.size(); ++k) Grossa(l, pontos[k], pontos[k + 1], kTraco, cor);
    }

    class TryCatch final : public Poder {
    public:
        explicit TryCatch(Campo& campo) : mCarimbo(campo), mTry(campo.Texto(17, 50)),
              mLugar(campo.Reservar(Campo::Lado::EmCima, 32.0f, kRotulo, Campo::Vez::SoAoAgir)) {
            campo.EmVolta(kLado + kAba);
            mTry->SetText("try");
            mTry->SetColor(ParaVector3(campo.Cor()));
        }

        void Atualizar(Campo& /*campo*/, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            mDesdeOCatch += deltaTime;
            const int vezes = kRitmo.Vezes(Agora());
            if (vezes <= mVezes) return;
            // O bloco abre de novo, pronto para capturar.
            mVezes = vezes;
            mCapturou = false;
        }

        /// Com o bloco aberto, o primeiro acerto e capturado: nao tira nota, e o finally responde.
        bool DesfazerOAcerto(Campo& campo) override {
            if (!Aberto()) return false;
            mCapturou = true;
            mDesdeOCatch = 0.0f;
            // O acerto nao houve: sem o pisca de quem apanhou (Colisoes ja o ligou), so uma protecao
            // curta - o tiro que encostou nao acerta de novo no quadro seguinte.
            campo.aluno.DefinirInvencivel(false);
            campo.aluno.Proteger(kProtecao);
            const Vector2 de = campo.Centro();
            for (int k = 0; k < kDuvidas; ++k) campo.aluno.DispararExtra(de, Rumo(k));
            mCarimbo.Bater("catch", campo.LugarDoCarimbo(kMeia + 26.0f), kBranco);
            campo.Tocar("destrancou.wav");
            Agiu();
            return true;
        }

        void Desenhar(Campo& campo) override {
            const bool aberto = Aberto();
            const std::optional<Vector2> lugar = campo.Onde(mLugar);
            mTry->SetIsVisible(aberto && lugar);
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = campo.Centro();
            if (mDesdeOCatch < kFecha) {
                const float u = mDesdeOCatch / kFecha;
                const float lado = kLado * (1.0f - 0.7f * u);
                Clarao(l, c, kClarao, u, kBranco);
                Chave(l, c.x - lado, c.y, 1.0f, ComAlfa(kBranco, 1.0f - u));
                Chave(l, c.x + lado, c.y, -1.0f, ComAlfa(kBranco, 1.0f - u));
            }
            if (!aberto) return;
            const SDL_Color cor = campo.Cor(230);
            Chave(l, c.x - kLado, c.y, 1.0f, cor);
            Chave(l, c.x + kLado, c.y, -1.0f, cor);
            if (lugar) mTry->GetOwner()->SetPosition(*lugar - Vector2(0.0f, 0.5f * kRotulo));
        }

        /// Enchendo ate o proximo bloco; aceso enquanto ele esta aberto. Capturado, ele fecha antes.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            const Aprendizados::Recarga r = kRitmo.EmT(Agora());
            if (r.agindo && mCapturou) return {false, 0.0f};
            return r;
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        [[nodiscard]] bool Aberto() const { return kRitmo.Agindo(Agora()) && !mCapturou; }

        Carimbo mCarimbo;
        DrawTextComponent* mTry = nullptr;
        Campo::Reserva mLugar;
        int mVezes = 0;
        bool mCapturou = false;
        /// Ha quanto tempo (s) capturou o ultimo.
        float mDesdeOCatch = kFecha;
    };
}

    std::unique_ptr<Poder> CriarTryCatch(Campo& campo) { return std::make_unique<TryCatch>(campo); }
}

//
// O try/catch (INF 340, o Luizinho) valendo na luta: a cada 15 s, um bloco try se abre em volta do aluno
// por 3 s. O acerto que vier nele e capturado - nao tira nota -, e o finally responde com um leque de
// cinco Duvidas. Um acerto por bloco: capturado, ele fecha.
//

#include "Campo.h"

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF340.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::TryCatch;

    /// As chaves do bloco: a distancia do centro do aluno, a meia altura e a aba (px).
    constexpr float kLado = 26.0f;
    constexpr float kMeia = 24.0f;
    constexpr float kAba = 5.0f;

    /// A chave em (x, y): '{' com 'lado' 1, '}' com -1.
    void Chave(DrawLinhasComponent& l, const float x, const float y, const float lado, const SDL_Color cor) {
        const float aba = kAba * lado;
        l.Acrescentar(Vector2(x + aba, y - kMeia), Vector2(x, y - kMeia + 4.0f), cor);
        l.Acrescentar(Vector2(x, y - kMeia + 4.0f), Vector2(x, y - 4.0f), cor);
        l.Acrescentar(Vector2(x, y - 4.0f), Vector2(x - aba, y), cor);
        l.Acrescentar(Vector2(x - aba, y), Vector2(x, y + 4.0f), cor);
        l.Acrescentar(Vector2(x, y + 4.0f), Vector2(x, y + kMeia - 4.0f), cor);
        l.Acrescentar(Vector2(x, y + kMeia - 4.0f), Vector2(x + aba, y + kMeia), cor);
    }

    class TryCatch final : public Poder {
    public:
        explicit TryCatch(Campo& campo) : mCarimbo(campo), mTry(campo.Texto(12, 40)) {
            mTry->SetText("try");
            mTry->SetColor(ParaVector3(Campo::Cor()));
        }

        void Atualizar(Campo& /*campo*/, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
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
            // O acerto nao houve: sem o pisca de quem apanhou (Colisoes ja o ligou), so uma protecao
            // curta - o tiro que encostou nao acerta de novo no quadro seguinte.
            campo.aluno.DefinirInvencivel(false);
            campo.aluno.Proteger(kProtecao);
            const Vector2 de = campo.Centro();
            for (int k = 0; k < kDuvidas; ++k) campo.aluno.DispararExtra(de, Rumo(k));
            mCarimbo.Bater("catch", de + Vector2(0.0f, -kMeia - 26.0f), kBranco);
            campo.Tocar("destrancou.wav");
            return true;
        }

        void Desenhar(Campo& campo) override {
            const bool aberto = Aberto();
            mTry->SetIsVisible(aberto);
            if (!aberto) return;
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = campo.Centro();
            const SDL_Color cor = Campo::Cor(220);
            Chave(l, c.x - kLado, c.y, 1.0f, cor);
            Chave(l, c.x + kLado, c.y, -1.0f, cor);
            mTry->GetOwner()->SetPosition(c + Vector2(-kLado - 14.0f, -kMeia - 6.0f));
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
        int mVezes = 0;
        bool mCapturou = false;
    };
}

    std::unique_ptr<Poder> CriarTryCatch(Campo& campo) { return std::make_unique<TryCatch>(campo); }
}

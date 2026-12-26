//
// As n-rainhas (INF 332, o Arroyo) valendo na luta: a cada 10 s, um tabuleiro de 4 x 4 casas se abre
// em volta do aluno, com quatro rainhas que nao se atacam; por 0,6 s, os tiros na linha, na coluna ou
// nas diagonais de alguma delas se apagam.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF332.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::NRainhas;

    /// O lado do tabuleiro (px).
    constexpr float kLado = static_cast<float>(kN) * kCasa;
    /// A folga alem do raio do tiro (px): o tiro que roca a linha tambem se apaga.
    constexpr float kFolga = 4.0f;
    /// O x do tiro apagado fica na tela este tempo (s).
    constexpr float kVidaDoX = 0.4f;

    /// A coroa da rainha, em traco: a base e tres pontas.
    void Coroa(DrawLinhasComponent& l, const Vector2 c, const SDL_Color cor) {
        const Vector2 e(-8.0f, 5.0f);
        const Vector2 d(8.0f, 5.0f);
        l.Acrescentar(c + e, c + d, cor);
        const Vector2 pontas[5] = {Vector2(-8.0f, -6.0f), Vector2(-4.0f, 0.0f), Vector2(0.0f, -8.0f), Vector2(4.0f, 0.0f),
                                   Vector2(8.0f, -6.0f)};
        l.Acrescentar(c + e, c + pontas[0], cor);
        for (int k = 0; k < 4; ++k) l.Acrescentar(c + pontas[k], c + pontas[k + 1], cor);
        l.Acrescentar(c + pontas[4], c + d, cor);
    }

    /// O tracejado de 'de' a 'ate'.
    void Tracejado(DrawLinhasComponent& l, const Vector2 de, const Vector2 ate, const SDL_Color cor) {
        Vector2 rumo = ate - de;
        const float distancia = rumo.Length();
        if (distancia < 1.0f) return;
        rumo = rumo * (1.0f / distancia);
        for (float d = 0.0f; d < distancia; d += 8.0f) l.Acrescentar(de + rumo * d, de + rumo * std::min(distancia, d + 4.0f), cor);
    }

    class NRainhas final : public Poder {
    public:
        explicit NRainhas(Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            for (Apagado& a : mApagados) a.idade += deltaTime;
            mApagados.erase(std::remove_if(mApagados.begin(), mApagados.end(),
                                           [](const Apagado& a) { return a.idade > kVidaDoX; }),
                            mApagados.end());
            const int vezes = kRitmo.Vezes(Agora());
            if (vezes <= mVezes) return;
            mVezes = vezes;
            // O tabuleiro abre com o aluno no meio, e fica ali; dentro do campo.
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const Vector2 c = campo.Centro();
            mCanto = Vector2(std::clamp(c.x - kLado / 2.0f, f.x, f.x + f.w - kLado),
                             std::clamp(c.y - kLado / 2.0f, f.y, f.y + f.h - kLado));
            mRainhas = Solucao(vezes - 1);
            mCarimbo.Bater("n = 4", mCanto + Vector2(kLado / 2.0f, -16.0f), campo.Cor());
        }

        /// Antes das colisoes, enquanto o tabuleiro esta aceso: os tiros na mira de alguma rainha se apagam.
        void AntesDasColisoes(Campo& campo) override {
            if (!kRitmo.Agindo(Agora()) || mVezes == 0) return;
            for (BossProjectile* p : campo.TirosSoltos()) {
                const auto* colisor = p->GetComponent<CircleColliderComponent>();
                const Vector2 onde = colisor ? colisor->GetCenter() : p->GetPosition();
                const float raio = colisor ? colisor->GetRadius() : 0.0f;
                if (!NaMira(mRainhas, onde - mCanto, raio + kFolga)) continue;
                p->Kill();
                campo.batalha.Faiscar(onde, Hud::Faisca::Dissolvido);
                mApagados.push_back({onde, 0.0f});
                // Util uma vez por vez, e nao por tiro.
                if (mUtilNaVez != mVezes) Agiu();
                mUtilNaVez = mVezes;
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            for (const Apagado& a : mApagados) {
                const SDL_Color cor = ComAlfa(campo.Cor(), 1.0f - a.idade / kVidaDoX);
                l.Acrescentar(a.onde + Vector2(-6.0f, -6.0f), a.onde + Vector2(6.0f, 6.0f), cor);
                l.Acrescentar(a.onde + Vector2(-6.0f, 6.0f), a.onde + Vector2(6.0f, -6.0f), cor);
            }
            const float t = Agora();
            if (!kRitmo.Agindo(t) || mVezes == 0) return;
            const float alfa = std::clamp(1.2f - (t - kRitmo.Comeco(mVezes - 1)) / kRitmo.duracao, 0.0f, 1.0f);
            // O tabuleiro pontilhado.
            const SDL_Color grade = ComAlfa(campo.Cor(120), alfa);
            for (int k = 0; k <= kN; ++k) {
                const float d = static_cast<float>(k) * kCasa;
                Tracejado(l, mCanto + Vector2(d, 0.0f), mCanto + Vector2(d, kLado), grade);
                Tracejado(l, mCanto + Vector2(0.0f, d), mCanto + Vector2(kLado, d), grade);
            }
            // As linhas acesas de cada rainha - a linha, a coluna e as duas diagonais -, ate a borda.
            const SDL_Color mira = ComAlfa(campo.Cor(200), alfa);
            for (int linha = 0; linha < kN; ++linha) {
                const Vector2 q = mCanto + Vector2((static_cast<float>(mRainhas[static_cast<std::size_t>(linha)]) + 0.5f) * kCasa,
                                                   (static_cast<float>(linha) + 0.5f) * kCasa);
                l.Acrescentar(Vector2(mCanto.x, q.y), Vector2(mCanto.x + kLado, q.y), mira);
                l.Acrescentar(Vector2(q.x, mCanto.y), Vector2(q.x, mCanto.y + kLado), mira);
                for (const float s : {1.0f, -1.0f}) {
                    // A diagonal de inclinacao 's' cortada no tabuleiro.
                    const Vector2 a = Cortar(q, Vector2(-1.0f, -s));
                    const Vector2 b = Cortar(q, Vector2(1.0f, s));
                    l.Acrescentar(a, b, mira);
                }
                Coroa(l, q, ComAlfa(kBranco, alfa));
            }
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        /// De 'q', andando em 'passo' (uma diagonal), ate a borda do tabuleiro.
        [[nodiscard]] Vector2 Cortar(const Vector2 q, const Vector2 passo) const {
            const float ateX = passo.x > 0.0f ? mCanto.x + kLado - q.x : q.x - mCanto.x;
            const float ateY = passo.y > 0.0f ? mCanto.y + kLado - q.y : q.y - mCanto.y;
            return q + passo * std::min(ateX, ateY);
        }

        Carimbo mCarimbo;
        int mVezes = 0;
        int mUtilNaVez = 0;
        /// O canto de cima a esquerda do tabuleiro da vez, e as rainhas dele.
        Vector2 mCanto;
        Tabuleiro mRainhas{};
        struct Apagado {
            Vector2 onde;
            float idade = 0.0f;
        };
        std::vector<Apagado> mApagados;
    };
}

    std::unique_ptr<Poder> CriarNRainhas(Campo& campo) { return std::make_unique<NRainhas>(campo); }
}

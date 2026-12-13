//
// O gradiente descendente (INF 420, o Julio) valendo na luta: os tiros perto viram um relevo, e o
// aluno escorrega morro abaixo.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <deque>
#include <memory>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF420.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Gradiente;

    /// A seta vira para a descida nova com esta rapidez (1/s): segue os tiros sem tremer de um quadro
    /// para o outro, e encolhe sem eles.
    constexpr float kVirar = 10.0f;
    /// Onde fica o morro das curvas de nivel, atras do aluno (px), e o raio da curva de dentro.
    constexpr float kMorro = 110.0f;
    constexpr float kPrimeiraCurva = 50.0f;

    /// A seta pequena do rastro, de ponta para 'rumo'.
    void Setinha(DrawLinhasComponent& l, const Vector2 onde, const Vector2 rumo, const float tamanho, const SDL_Color cor) {
        const Vector2 lado(-rumo.y, rumo.x);
        l.Acrescentar(onde - rumo * tamanho + lado * tamanho, onde, cor);
        l.Acrescentar(onde - rumo * tamanho - lado * tamanho, onde, cor);
    }

    /// 'v' girado de 'a' radianos.
    Vector2 Girado(const Vector2 v, const float a) {
        return Vector2(v.x * std::cos(a) - v.y * std::sin(a), v.x * std::sin(a) + v.y * std::cos(a));
    }

    class Gradiente final : public Poder {
    public:
        explicit Gradiente(Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            for (Setinhas& s : mRastro) s.idade += deltaTime;
            while (!mRastro.empty() && mRastro.front().idade > kVidaDoRastro) mRastro.pop_front();

            const float t = Agora();
            const int vezes = kRitmo.Vezes(t);
            if (vezes > mVezes) {
                mVezes = vezes;
                mCarimbo.Bater("gradiente", campo.Centro() + Vector2(0.0f, -54.0f), Campo::Cor());
            }
            // Na vez, os tiros soltos perto do aluno viram o relevo, e a descida sai dele. So os de
            // dentro do campo: o que ja saiu por baixo nao acerta mais, e nao se ve.
            const bool agindo = kRitmo.Agindo(t);
            Vector2 descida(0.0f, 0.0f);
            mTiros.clear();
            if (agindo) {
                const SDL_FRect area = campo.batalha.GetPlayfieldBounds();
                for (const BossProjectile* p : campo.TirosSoltos()) {
                    const Vector2 onde = p->GetPosition();
                    if (onde.x < area.x || onde.x > area.x + area.w || onde.y < area.y || onde.y > area.y + area.h) continue;
                    mTiros.push_back(onde);
                }
                descida = Descida(campo.Centro(), mTiros);
            }
            mSeta = mSeta + (descida - mSeta) * (1.0f - std::exp(-kVirar * deltaTime));

            // O escorregao: o aluno desliza sozinho na descida, somado ao que ele mesmo anda (o
            // PrenderNoCampo o segura na borda). Nao no chao do jogo de plataforma, nem preso na camera,
            // nem na volta do snapshot: ali quem manda e outro.
            mDesdeASetinha += deltaTime;
            if (descida.LengthSq() < 0.5f || campo.aluno.Chao() || campo.aluno.NaCamera() || campo.restaurando) return;
            const Vector2 escorregao = descida * (kEscorregao * Inclinacao(campo.Centro(), mTiros));
            campo.aluno.SetPosition(campo.aluno.GetPosition() + escorregao * deltaTime);
            if (escorregao.LengthSq() >= kRastroDesde * kRastroDesde && mDesdeASetinha >= kPassoDoRastro) {
                mDesdeASetinha = 0.0f;
                mRastro.push_back({campo.Centro(), descida, 0.0f});
            }
        }

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            // O rastro da descida: setas pequenas, apagando.
            for (const Setinhas& s : mRastro) {
                Setinha(l, s.onde, s.rumo, 5.0f, ComAlfa(Campo::Cor(), 0.85f * (1.0f - s.idade / kVidaDoRastro)));
            }
            const float forca = std::min(1.0f, mSeta.Length());
            if (forca < 0.05f) return;
            Vector2 d = mSeta;
            d.Normalize();
            const Vector2 c = campo.Centro();
            const Vector2 lado(-d.y, d.x);

            // O nabla na base da seta: o triangulo de ponta para baixo, como o simbolo.
            const Vector2 b = c + d * 32.0f;
            const SDL_Color branco = ComAlfa(kBranco, forca);
            l.Acrescentar(b + Vector2(-6.0f, -5.0f), b + Vector2(6.0f, -5.0f), branco);
            l.Acrescentar(b + Vector2(6.0f, -5.0f), b + Vector2(0.0f, 6.0f), branco);
            l.Acrescentar(b + Vector2(0.0f, 6.0f), b + Vector2(-6.0f, -5.0f), branco);
            // A seta da descida, saindo dele.
            const SDL_Color cor = ComAlfa(Campo::Cor(), forca);
            const Vector2 ponta = c + d * (42.0f + 26.0f * forca);
            l.Acrescentar(c + d * 42.0f, ponta, cor);
            l.Acrescentar(c + d * 42.0f + lado, ponta + lado, cor);
            l.Acrescentar(ponta - d * 9.0f + lado * 6.0f, ponta, cor);
            l.Acrescentar(ponta - d * 9.0f - lado * 6.0f, ponta, cor);

            // Tres curvas de nivel do lado dos tiros: arcos em volta de um morro atras do aluno, a mais
            // perto dele mais forte.
            const Vector2 morro = c - d * kMorro;
            for (int k = 0; k < 3; ++k) {
                const float raio = kPrimeiraCurva + 16.0f * static_cast<float>(k);
                const float abertura = 0.5f - 0.06f * static_cast<float>(k);
                const SDL_Color nivel = ComAlfa(Campo::Cor(), forca * (0.3f + 0.2f * static_cast<float>(k)));
                Vector2 antes = morro + Girado(d, -abertura) * raio;
                for (int s = 1; s <= 8; ++s) {
                    const Vector2 p = morro + Girado(d, -abertura + 2.0f * abertura * static_cast<float>(s) / 8.0f) * raio;
                    l.Acrescentar(antes, p, nivel);
                    antes = p;
                }
            }
        }

        /// Esperando, enche ate a proxima vez; no relevo, acesa, esvaziando.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        struct Setinhas {
            Vector2 onde;
            Vector2 rumo;
            float idade = 0.0f;
        };

        Carimbo mCarimbo;
        int mVezes = 0;
        /// A seta da descida, virando devagar: o comprimento (0 a 1) e a forca do desenho.
        Vector2 mSeta{0.0f, 0.0f};
        std::deque<Setinhas> mRastro;
        float mDesdeASetinha = 0.0f;
        /// Os tiros do relevo neste quadro (os soltos, dentro do campo).
        std::vector<Vector2> mTiros;
    };
}

    std::unique_ptr<Poder> CriarGradiente(Campo& campo) { return std::make_unique<Gradiente>(campo); }
}

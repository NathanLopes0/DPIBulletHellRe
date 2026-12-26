//
// O overfitting (INF 425, o Daniel) como agravante: o professor decora o caminho que o aluno acabou de
// fazer - os ultimos 3 s, sem o ultimo segundo - e, de tempos em tempos, manda tiros lentos da parede mais
// perto de cada ponto dele, mirando ali. Quem repete o caminho encontra os tiros. Na dupla, ele decora o
// caminho de cada um, e mira num de cada vez.
//

#include "AgravanteEmCampo.h"

#include <utility>
#include <vector>

#include "../Battle.h"
#include "../PoderesDoAluno/Campo.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"

namespace Agravantes {
namespace {

    namespace O = Overfitting;

    constexpr SDL_Color kCurva{235, 110, 80, 255};
    /// Os tiros nascem tanto (px) dentro da parede; o caminho decorado aparece por tanto (s).
    constexpr float kDaParede = 12.0f;
    constexpr float kMarca = 1.0f;

    class OverfittingEmCampo final : public Agravante {
    public:
        OverfittingEmCampo(const int nivel, std::vector<Player*> alunos)
            : mNivel(Nivel(nivel)), mAlunos(std::move(alunos)), mCaminhos(mAlunos.size()) {}

        void Atualizar(PoderesDoAluno::Campo& campo, const float deltaTime) override {
            const float t = campo.Relogio();
            for (std::size_t k = 0; k < mAlunos.size(); ++k) {
                mCaminhos[k].Guardar(t, PoderesDoAluno::CentroDoAluno(*mAlunos[k]));
            }
            if (mMarcada >= 0.0f) mMarcada += deltaTime;
            if (t - mUltimo < O::Periodo(mNivel)) return;
            const std::vector<Vector2> pontos = mCaminhos[AlunoDaVez(mAlunos, mVez)].Escolher(t, O::Tiros(mNivel));
            if (pontos.empty()) return;
            ++mVez;
            mUltimo = t;
            mDecorados = pontos;
            mMarcada = 0.0f;
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            for (const Vector2& p : pontos) {
                const int parede = O::Parede(p.x, f.x, f.x + f.w);
                const Vector2 de(parede < 0 ? f.x + kDaParede : f.x + f.w - kDaParede, p.y);
                Vector2 rumo = p - de;
                if (rumo.LengthSq() < 1.0f) rumo = Vector2(static_cast<float>(-parede), 0.0f);
                rumo.Normalize();
                Lancar(campo.batalha, de, rumo * O::Rapidez(mNivel), mContagem, Id::Overfitting);
            }
        }

        void Desenhar(PoderesDoAluno::Campo& campo) override {
            if (mMarcada < 0.0f || mMarcada > kMarca || mDecorados.empty()) return;
            // O caminho decorado: a curva que passa pelos pontos, sumindo.
            const SDL_Color cor = PoderesDoAluno::ComAlfa(kCurva, 1.0f - mMarcada / kMarca);
            for (std::size_t k = 0; k < mDecorados.size(); ++k) {
                PoderesDoAluno::Circulo(campo.Linhas(), mDecorados[k], 5.0f, cor, 8);
                if (k > 0) campo.Linhas().Acrescentar(mDecorados[k - 1], mDecorados[k], cor);
            }
        }

    private:
        int mNivel;
        std::vector<Player*> mAlunos;
        /// Um por aluno.
        std::vector<O::Caminho> mCaminhos;
        int mVez = 0;
        float mUltimo = 0.0f;
        int mContagem = 0;
        std::vector<Vector2> mDecorados;
        float mMarcada = -1.0f;
    };
}

    std::unique_ptr<Agravante> CriarOverfitting(const int nivel, std::vector<Player*> alunos) {
        return std::make_unique<OverfittingEmCampo>(nivel, std::move(alunos));
    }
}

//
// O ORDER BY (INF 220, o Thiago) valendo na luta: cinco raspoes, e os tiros em volta do aluno se arrumam em
// colunas e caem retos, com ele no meio de duas.
//

#include "RaspaoEmCampo.h"
#include "TirosDoProfessor.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF220.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::OrderBy;

    /// O tracejado das colunas: cada traco e a rapidez com que ele desce (px, px/s).
    constexpr float kTraco = 12.0f;
    constexpr float kDesce = 140.0f;

    class OrderBy final : public ACadaRaspoes {
    public:
        explicit OrderBy(const Campo& campo) : ACadaRaspoes(campo, kRaspoes) {}

        void Desenhar(Campo& campo) override {
            if (mDesde >= kVez) return;
            // As colunas, descendo e apagando com a vez.
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            const SDL_Color cor = ComAlfa(campo.Cor(), 0.7f * (1.0f - mDesde / kVez));
            for (const float x : mColunas) {
                Tracejado(campo.Linhas(), Vector2(x, mTopo), Vector2(x, f.y + f.h), kTraco, kDesce * mDesde, 2.0f, cor);
            }
        }

    private:
        /// Um tiro arrumado: a coluna dele (px) e a rapidez com que cai (px/s).
        struct Linha {
            Lembrado quem;
            float coluna = 0.0f;
            float cai = 0.0f;
        };

        bool Agir(Campo& campo, const Aprendizados::Raspoes::TiroRente& /*rente*/) override {
            const std::vector<BossProjectile*> tiros = campo.TirosEmVolta(kAlcance);
            if (tiros.empty()) return false;
            const Vector2 aluno = campo.Centro();
            mLinhas.clear();
            mColunas.clear();
            for (BossProjectile* p : tiros) {
                const float coluna = Coluna(CentroDoTiro(*p).x, aluno.x, RaioDoTiro(*p));
                const float cai = std::max(kCai, VelocidadeDoTiro(*p).Length());
                Desviar(*p, Vector2(0.0f, cai));
                mLinhas.push_back({Lembrado(*p, campo.Relogio()), coluna, cai});
                if (std::find(mColunas.begin(), mColunas.end(), coluna) == mColunas.end()) mColunas.push_back(coluna);
            }
            const SDL_FRect f = campo.batalha.GetPlayfieldBounds();
            mTopo = std::max(f.y, aluno.y - kAlcance);
            mDesde = 0.0f;
            Carimbar(campo, "ORDER BY x");
            campo.Tocar("toque.wav", 40);
            campo.Avisar(Campo::Feito::Ordenou, aluno);
            return true;
        }

        void Andar(Campo& campo, const float deltaTime) override {
            if (mDesde >= kVez) return;
            mDesde += deltaTime;
            if (mLinhas.empty()) return;
            // Cada um chega na coluna dele no fim do kArruma, e dali cai reto.
            const float resta = kArruma - mDesde;
            for (BossProjectile* p : campo.TirosSoltos()) {
                const auto linha = std::find_if(mLinhas.begin(), mLinhas.end(),
                                                [&](const Linha& l) { return l.quem.E(*p, campo.Relogio()); });
                if (linha == mLinhas.end()) continue;
                const float falta = linha->coluna - CentroDoTiro(*p).x;
                Desviar(*p, Vector2(resta > 0.0f ? falta / std::max(resta, deltaTime) : 0.0f, linha->cai));
            }
            if (resta <= 0.0f) mLinhas.clear();
        }

        /// Os tiros que ainda vao para a coluna deles.
        std::vector<Linha> mLinhas;
        std::vector<float> mColunas;
        float mTopo = 0.0f;
        float mDesde = kVez;
    };
}

    std::unique_ptr<Poder> CriarOrderBy(Campo& campo) { return std::make_unique<OrderBy>(campo); }
}

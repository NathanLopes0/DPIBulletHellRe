//
// O fecho convexo (INF 332, o Arroyo) valendo na luta: cada raspao marca um ponto onde o aluno estava; com
// cinco, o contorno deles se fecha, e os tiros dentro dele, ou perto, somem.
//

#include "RaspaoEmCampo.h"
#include "TirosDoProfessor.h"

#include <algorithm>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF332.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::FechoConvexo;

    /// O ponto marcado (px), e quanto o contorno fica na tela depois de fechar (s).
    constexpr float kPonto = 5.0f;
    constexpr float kVidaDoFecho = 0.5f;

    class FechoConvexo final : public ACadaRaspoes {
    public:
        explicit FechoConvexo(const Campo& campo) : ACadaRaspoes(campo, kRaspoes) {}

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            // O contorno que os pontos de agora ja dao.
            Contornar(l, Fecho(mPontos), campo.Cor(130), 2.0f);
            for (const Vector2& ponto : mPontos) Disco(l, ponto, kPonto, campo.Cor(230));
            if (mFecho.empty()) return;
            // Fechando: o contorno acende, e o que ele cerca clareia; depois, os dois apagam.
            const float acende = std::min(1.0f, mDesde / kFecha);
            const float apaga = std::clamp(1.0f - (mDesde - kFecha) / kVidaDoFecho, 0.0f, 1.0f);
            for (std::size_t k = 1; k + 1 < mFecho.size(); ++k) {
                l.Triangulo(mFecho[0], mFecho[k], mFecho[k + 1], ComAlfa(campo.Cor(), 0.3f * acende * apaga));
            }
            Contornar(l, mFecho, ComAlfa(kBranco, acende * apaga), 5.0f);
        }

    private:
        static void Contornar(DrawLinhasComponent& l, const std::vector<Vector2>& cantos, const SDL_Color cor,
                              const float largura) {
            for (std::size_t k = 0; k < cantos.size(); ++k) Grossa(l, cantos[k], cantos[(k + 1) % cantos.size()], largura, cor);
        }

        void Contou(Campo& /*campo*/, const Aprendizados::Raspoes::TiroRente& rente, int /*n*/) override {
            mPontos.push_back(rente.aluno);
        }

        bool Agir(Campo& campo, const Aprendizados::Raspoes::TiroRente& /*rente*/) override {
            mFecho = Fecho(mPontos);
            mPontos.clear();
            mDesde = 0.0f;
            mCorta = true;
            Carimbar(campo, "fecho convexo");
            campo.Tocar("toque.wav", 45);
            return true;
        }

        void Andar(Campo& campo, const float deltaTime) override {
            if (mFecho.empty()) return;
            mDesde += deltaTime;
            if (mCorta && mDesde >= kFecha) {
                mCorta = false;
                for (BossProjectile* p : campo.TirosSoltos()) {
                    const Vector2 onde = CentroDoTiro(*p);
                    if (!Dentro(mFecho, onde)) continue;
                    campo.batalha.Faiscar(onde, Hud::Faisca::Dissolvido);
                    p->Kill();
                }
            }
            if (mDesde >= kFecha + kVidaDoFecho) mFecho.clear();
        }

        /// Os pontos marcados desde o ultimo fecho.
        std::vector<Vector2> mPontos;
        /// O contorno que se fecha agora, ha quanto tempo (s), e se ele ainda vai cortar.
        std::vector<Vector2> mFecho;
        float mDesde = 0.0f;
        bool mCorta = false;
    };
}

    std::unique_ptr<Poder> CriarFechoConvexo(Campo& campo) { return std::make_unique<FechoConvexo>(campo); }
}

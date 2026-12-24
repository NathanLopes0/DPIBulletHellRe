//
// A correlacao (INF 425, o Daniel) valendo na luta: quatro raspoes, e somem os tiros do campo que andam no
// mesmo rumo do ultimo que raspou o aluno.
//

#include "RaspaoEmCampo.h"
#include "TirosDoProfessor.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <string>
#include <vector>

#include "../Battle.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF425.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Correlacao;

    /// A reta de cada um que some, no rumo dele: o meio comprimento e a ponta (px), e quanto dura (s).
    constexpr float kMeiaReta = 46.0f;
    constexpr float kPonta = 12.0f;
    constexpr float kVidaDaReta = 0.6f;

    /// "0,98": o r com duas casas.
    std::string EmTexto(const float r) {
        const int centesimos = std::clamp(static_cast<int>(std::lround(100.0f * r)), 0, 100);
        const std::string casas = std::to_string(centesimos % 100);
        return std::to_string(centesimos / 100) + (casas.size() < 2 ? ",0" : ",") + casas;
    }

    class Correlacao final : public ACadaRaspoes {
    public:
        explicit Correlacao(const Campo& campo) : ACadaRaspoes(campo, kRaspoes) {}

        void Desenhar(Campo& campo) override {
            if (mDesde >= kVidaDaReta) return;
            // As retas, todas paralelas: e por isso que eles sumiram.
            const SDL_Color cor = ComAlfa(campo.Cor(), 1.0f - mDesde / kVidaDaReta);
            for (const Vector2& onde : mRetas) {
                const Vector2 ponta = onde + mRumo * kMeiaReta;
                Grossa(campo.Linhas(), onde - mRumo * kMeiaReta, ponta, 3.0f, cor);
                PontaDeSeta(campo.Linhas(), ponta, mRumo, kPonta, cor);
            }
        }

    private:
        bool Agir(Campo& campo, const Aprendizados::Raspoes::TiroRente& rente) override {
            const std::vector<BossProjectile*> tiros = campo.TirosEmVolta(std::numeric_limits<float>::max());
            std::vector<Vector2> velocidades;
            velocidades.reserve(tiros.size());
            for (const BossProjectile* p : tiros) velocidades.push_back(VelocidadeDoTiro(*p));
            const std::vector<std::size_t> fortes = Correlacionados(rente.velocidade, velocidades);
            if (fortes.empty()) return false;
            mRetas.clear();
            mRumo = rente.velocidade;
            mRumo.Normalize();
            mDesde = 0.0f;
            for (const std::size_t k : fortes) {
                mRetas.push_back(CentroDoTiro(*tiros[k]));
                campo.batalha.Faiscar(mRetas.back(), Hud::Faisca::Dissolvido);
                tiros[k]->Kill();
            }
            // O menor r dos que sumiram.
            Carimbar(campo, "r = " + EmTexto(R(rente.velocidade, velocidades[fortes.back()])));
            campo.Tocar("toque.wav", 45);
            return true;
        }

        void Andar(Campo& /*campo*/, const float deltaTime) override { mDesde += deltaTime; }

        std::vector<Vector2> mRetas;
        Vector2 mRumo;
        float mDesde = kVidaDaReta;
    };
}

    std::unique_ptr<Poder> CriarCorrelacao(Campo& campo) { return std::make_unique<Correlacao>(campo); }
}

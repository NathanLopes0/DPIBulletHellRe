//
// O malloc sem free (INF 110, o Andre) valendo na luta: quatro raspoes, e a memoria do professor comeca a
// vazar - por 8 s, ele perde um acerto por segundo. Cabem quatro vazamentos ao mesmo tempo.
//

#include "RaspaoEmCampo.h"

#include <algorithm>
#include <cmath>
#include <optional>

#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF110.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Malloc;

    /// Os blocos da memoria embaixo do professor: a distancia dele, o lado de cada um e o passo (px).
    constexpr float kAbaixo = 62.0f;
    constexpr float kBloco = 14.0f;
    constexpr float kPasso = 19.0f;
    /// O bloco que pinga: quanto cai (px) e em quanto tempo (s).
    constexpr float kCai = 60.0f;
    constexpr float kPinga = 0.9f;
    /// O clarao de cada acerto: quanto dura (s) e ate onde abre (px).
    constexpr float kVidaDoClarao = 0.3f;
    constexpr float kClarao = 44.0f;

    class Malloc final : public ACadaRaspoes {
    public:
        explicit Malloc(const Campo& campo) : ACadaRaspoes(campo, kRaspoes) {}

        void Desenhar(Campo& campo) override {
            const std::optional<Vector2> professor = campo.CentroDoProfessor(campo.Centro());
            if (!professor || mMemoria.Abertos() == 0) return;
            DrawLinhasComponent& l = campo.Linhas();
            Clarao(l, *professor, kClarao, mDesdeOAcerto / kVidaDoClarao, campo.Cor());
            // A memoria dele, em blocos: os que vazam, cheios, cada um pingando no seu tempo.
            const Vector2 meio(0.5f * kBloco, 0.5f * kBloco);
            for (int k = 0; k < kCabem; ++k) {
                const float x = kPasso * (static_cast<float>(k) - 0.5f * static_cast<float>(kCabem - 1));
                const Vector2 bloco = *professor + Vector2(x, kAbaixo);
                Retangulo(l, bloco - meio, bloco + meio, campo.Cor(k < mMemoria.Abertos() ? 230 : 90));
                if (k >= mMemoria.Abertos()) continue;
                l.Preencher(bloco - meio, bloco + meio, campo.Cor(110));
                const float u = std::fmod(campo.Relogio() / kPinga + 0.37f * static_cast<float>(k), 1.0f);
                const Vector2 gota = bloco + Vector2(0.0f, 0.5f * kBloco + kCai * u * u);
                l.Preencher(gota - Vector2(3.0f, 3.0f), gota + Vector2(3.0f, 3.0f), campo.Cor(static_cast<Uint8>(230.0f * (1.0f - u))));
            }
        }

    private:
        bool Agir(Campo& campo, const Aprendizados::Raspoes::TiroRente& /*rente*/) override {
            const std::optional<Vector2> professor = campo.CentroDoProfessor(campo.Centro());
            if (!professor) return false;
            mMemoria.Vazar();
            Carimbar(campo, "malloc()");
            campo.Tocar("toque.wav", 40);
            campo.Avisar(Campo::Feito::Vazou, *professor);
            return true;
        }

        void Andar(Campo& campo, const float deltaTime) override {
            mDesdeOAcerto += deltaTime;
            // Sem professor (entre duas fases), nada vaza.
            if (!campo.CentroDoProfessor(campo.Centro())) return;
            const int acertos = mMemoria.Andar(deltaTime);
            if (acertos <= 0) return;
            campo.Acertar(campo.Centro(), acertos);
            mDesdeOAcerto = 0.0f;
        }

        Memoria mMemoria;
        float mDesdeOAcerto = kVidaDoClarao;
    };
}

    std::unique_ptr<Poder> CriarMalloc(Campo& campo) { return std::make_unique<Malloc>(campo); }
}

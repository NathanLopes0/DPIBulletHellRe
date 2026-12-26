//
// Os desenhos que andam com o aluno (DesenhosPresos.h).
//

#include "DesenhosPresos.h"

#include <algorithm>
#include <cstddef>

namespace Aprendizados {

    namespace {
        bool Perto(const Vector2& a, const Vector2& b) { return (a - b).Length() <= DesenhosPresos::kParado; }

        /// Se 'p' esta dentro de 'lugar', com a folga.
        bool Dentro(const Vector2& p, const DesenhosPresos::Traco& lugar) {
            const auto [x0, x1] = std::minmax(lugar.de.x, lugar.ate.x);
            const auto [y0, y1] = std::minmax(lugar.de.y, lugar.ate.y);
            constexpr float f = DesenhosPresos::kFolga;
            return p.x >= x0 - f && p.x <= x1 + f && p.y >= y0 - f && p.y <= y1 + f;
        }
    }

    void DesenhosPresos::Ver(const Vector2& aluno, const std::vector<Traco>& tracos, const std::vector<Traco>& lugares) {
        // Os desenhos saem sempre na mesma ordem: o de numero k de agora e o de numero k do quadro passado. Quando um
        // entra ou sai do meio, os seguintes so recomecam a contar.
        const std::size_t antes = mVistos.size();
        mVistos.resize(tracos.size());
        for (std::size_t k = 0; k < tracos.size(); ++k) {
            const Traco t{tracos[k].de - aluno, tracos[k].ate - aluno};
            Visto& v = mVistos[k];
            if (k >= antes || !Perto(v.traco.de, t.de) || !Perto(v.traco.ate, t.ate)) {
                v = {t, aluno, Vector2::Zero, 0, false};
                continue;
            }
            const Vector2 foi = aluno - v.aluno;
            if (++v.quadros == 1) v.passo = foi;
            if ((foi - v.passo * static_cast<float>(v.quadros)).Length() >= kMudou) v.mudouDePasso = true;
            if (foi.Length() < kAndou || !v.mudouDePasso) continue;
            mViu = true;
            const bool noLugar = std::any_of(lugares.begin(), lugares.end(),
                                             [&](const Traco& l) { return Dentro(t.de, l) && Dentro(t.ate, l); });
            if (!noLugar && !mFora) mFora = t;
        }
    }
}

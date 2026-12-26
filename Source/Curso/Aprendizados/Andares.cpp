//
// Os andares em volta do aluno (Andares.h).
//

#include "Andares.h"

#include <algorithm>
#include <cstddef>

namespace Aprendizados {

    int Andares::Reservar(const float altura, const bool sempre) {
        return Por(altura, sempre ? Vez::Sempre : Vez::SoAoAgir);
    }

    int Andares::Colar(const float altura) { return Por(altura, Vez::Colado); }

    int Andares::Por(const float altura, const Vez vez) {
        mAndares.push_back({altura, vez});
        return static_cast<int>(mAndares.size()) - 1;
    }

    void Andares::Livrar(const float ate) { mComeca = std::max(mComeca, ate); }

    float Andares::Pe(const int andar) const {
        const auto este = static_cast<std::size_t>(andar);
        float pe = mComeca;
        for (std::size_t k = 0; k < mAndares.size() && este < mAndares.size(); ++k) {
            const bool antes = mAndares[k].vez == mAndares[este].vez ? k < este : mAndares[k].vez < mAndares[este].vez;
            if (antes) pe += mAndares[k].altura;
        }
        return pe;
    }

    float Andares::Topo() const {
        float topo = mComeca;
        for (const Andar& a : mAndares) topo += a.altura;
        return topo;
    }

    int Andares::Linha(const float agora, const float dura) {
        std::size_t k = 0;
        while (k < mTomadas.size() && mTomadas[k] > agora) ++k;
        if (k == mTomadas.size()) mTomadas.push_back(0.0f);
        mTomadas[k] = agora + dura;
        return static_cast<int>(k);
    }

    int Andares::Linhas(const float agora) const {
        std::size_t k = mTomadas.size();
        while (k > 0 && mTomadas[k - 1] <= agora) --k;
        return static_cast<int>(k);
    }
}

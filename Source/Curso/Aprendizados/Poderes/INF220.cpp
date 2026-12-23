//
// As regras dos poderes da INF 220, o Thiago (INF220.h).
//

#include "INF220.h"

#include <algorithm>
#include <cmath>

namespace Aprendizados {

    // ---- O SELECT ----

    bool Select::Consulta(const int n) {
        return n >= 0 && n % (kCasas + 1) == kCasas;
    }

    int Select::Cheias(const int n) {
        return n <= 0 ? 0 : n % (kCasas + 1);
    }

    bool Select::NaColuna(const float xAluno, const float x, const float raio) {
        return std::fabs(x - xAluno) <= kMeiaColuna + std::max(0.0f, raio);
    }

    // ---- O indice ----

    float Indice::Folha(const float x) {
        return std::floor(x / kEntreFolhas) * kEntreFolhas;
    }

    // ---- O ROLLBACK ----

    float Rollback::Resta(const float t) {
        const Recarga r = kRitmo.EmT(t);
        return r.agindo ? r.cheia : 0.0f;
    }

    // ---- O DISTINCT ----

    std::vector<Distinct::Par> Distinct::Repetidos(const std::vector<Vector2>& tiros, const float perto) {
        std::vector<Par> repetidos;
        std::vector<std::size_t> ficam;
        for (std::size_t i = 0; i < tiros.size(); ++i) {
            const auto igual = std::find_if(ficam.begin(), ficam.end(), [&](const std::size_t f) {
                return (tiros[f] - tiros[i]).LengthSq() < perto * perto;
            });
            if (igual == ficam.end()) ficam.push_back(i);
            else repetidos.push_back({*igual, i});
        }
        return repetidos;
    }

    // ---- O LIMIT ----

    int Limit::Passam(const int jaNoCampo, const int nascendo) {
        return std::clamp(kLimite - std::max(0, jaNoCampo), 0, std::max(0, nascendo));
    }
}

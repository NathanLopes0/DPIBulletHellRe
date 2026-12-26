//
// As regras dos poderes da INF 220, o Thiago (INF220.h).
//

#include "INF220.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace Aprendizados {

    // ---- O TRIGGER ----

    float Trigger::Onda(const int estrelas) {
        return kOnda + kPorEstrela * static_cast<float>(std::clamp(estrelas, 0, kEstrelas));
    }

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

    // ---- O ORDER BY ----

    float OrderBy::Coluna(const float x, const float aluno, const float raio) {
        const float lado = x < aluno ? -1.0f : 1.0f;
        const float maisPerto = std::floor(std::fabs(x - aluno) / kColuna);
        const float emQueCabe = std::ceil((raio + kDoAluno) / kColuna - 0.5f);
        return aluno + lado * (std::max(maisPerto, emQueCabe) + 0.5f) * kColuna;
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

    int Limit::Passam(const int andando, const int naFila) {
        return std::clamp(kLimite - std::max(0, andando), 0, std::max(0, naFila));
    }

    void Limit::Vazao::Comecar(const int naFila) {
        entre = std::min(kSaida, kEscoa / static_cast<float>(std::max(1, naFila)));
        resto = 0.0f;
    }

    int Limit::Vazao::Andar(const float dt) {
        resto += std::max(0.0f, dt);
        const int saem = static_cast<int>(std::floor(resto / entre + 1.0e-4f));
        resto = std::max(0.0f, resto - static_cast<float>(saem) * entre);
        return saem;
    }
}

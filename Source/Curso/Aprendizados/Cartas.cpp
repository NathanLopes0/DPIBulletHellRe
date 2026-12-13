//
// As cartas de cada escolha (Cartas.h).
//

#include "Cartas.h"

#include <algorithm>
#include <cstddef>

#include "../../Regras/Variacao.h"

namespace Aprendizados {

    std::vector<Id> Cartas(const Caderno& caderno, const std::string& materia, const std::uint32_t semente) {
        std::vector<Id> faltam;
        for (const Id id : DaMateria(materia)) {
            if (!caderno.Tem(id)) faltam.push_back(id);
        }
        if (static_cast<int>(faltam.size()) <= kCartas) return faltam;

        // O sorteio (D14): kCartas das que faltam, embaralhadas pelo Sorteio do jogo - o mesmo em
        // qualquer maquina -, e de volta na ordem do catalogo.
        std::vector<int> quais(faltam.size());
        for (size_t k = 0; k < quais.size(); ++k) quais[k] = static_cast<int>(k);
        Variacao::Sorteio sorteio(semente);
        sorteio.Embaralhar(quais);
        quais.resize(static_cast<size_t>(kCartas));
        std::sort(quais.begin(), quais.end());
        std::vector<Id> cartas;
        for (const int k : quais) cartas.push_back(faltam[static_cast<size_t>(k)]);
        return cartas;
    }
}

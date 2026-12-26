//
// O caderno do aluno (Caderno.h).
//

#include "Caderno.h"

#include <algorithm>
#include <cstddef>

namespace Aprendizados {

    bool Caderno::Tem(const Id id) const {
        return std::find(mItens.begin(), mItens.end(), id) != mItens.end();
    }

    bool Caderno::Aprender(const Id id) {
        if (Tem(id)) return false;
        mItens.push_back(id);
        return true;
    }

    std::string Chaves(const Caderno& caderno) {
        std::string chaves;
        for (const Id id : caderno.Itens()) {
            if (!chaves.empty()) chaves += ",";
            chaves += Da(id).chave;
        }
        return chaves;
    }

    Caderno LerChaves(const std::string& chaves, std::vector<std::string>* desconhecidas) {
        Caderno caderno;
        for (size_t de = 0; de < chaves.size();) {
            const size_t ate = std::min(chaves.find(',', de), chaves.size());
            const std::string chave = chaves.substr(de, ate - de);
            if (const auto id = DaChave(chave)) caderno.Aprender(*id);
            else if (!chave.empty() && desconhecidas) desconhecidas->push_back(chave);
            de = ate + 1;
        }
        return caderno;
    }
}

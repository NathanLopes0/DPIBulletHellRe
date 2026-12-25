//
// Os combos (Combos.h).
//

#include "Combos.h"

#include <algorithm>
#include <cstddef>

namespace Aprendizados {

    bool Combos::E(const Id id) {
        return id == Id::Compilacao || id == Id::OffByOne || id == Id::Redundancia || id == Id::Interrupcao ||
               id == Id::Overflow || id == Id::ModoKernel;
    }

    Id Combos::Do(const Tipo tipo) {
        switch (tipo) {
            case Tipo::Tiro:      return Id::Compilacao;
            case Tipo::Raspao:    return Id::OffByOne;
            case Tipo::Defesa:    return Id::Redundancia;
            case Tipo::Campo:     return Id::Interrupcao;
            case Tipo::PontoExtra: return Id::Overflow;
            case Tipo::Foco:      return Id::ModoKernel;
        }
        return Id::Compilacao;
    }

    int Combos::DaClasse(const Caderno& caderno, const Tipo tipo) {
        return static_cast<int>(std::count_if(caderno.Itens().begin(), caderno.Itens().end(), [tipo](const Id id) {
            return !E(id) && Da(id).tipo == tipo;
        }));
    }

    std::optional<Id> Combos::Fecha(const Caderno& caderno, const Id carta) {
        if (E(carta) || caderno.Tem(carta)) return std::nullopt;
        const Tipo tipo = Da(carta).tipo;
        if (DaClasse(caderno, tipo) + 1 != kParaCombo || caderno.Tem(Do(tipo))) return std::nullopt;
        return Do(tipo);
    }

    std::optional<Id> Combos::Aprender(Caderno& caderno, const Id carta) {
        const std::optional<Id> combo = Fecha(caderno, carta);
        caderno.Aprender(carta);
        if (combo) caderno.Aprender(*combo);
        return combo;
    }

    std::string Combos::Etiqueta(const Caderno& caderno, const Tipo tipo) {
        const int tem = std::min(DaClasse(caderno, tipo), kParaCombo);
        return NomeDoTipo(tipo) + " " + std::to_string(tem) + "/" + std::to_string(kParaCombo);
    }

    std::vector<Tipo> Combos::Possiveis(const std::vector<std::string>& codigos) {
        std::vector<Tipo> possiveis;
        for (const Tipo tipo : kTipos) {
            int oferecem = 0;
            // A ultima prova nao deixa escolha.
            for (size_t k = 0; k + 1 < codigos.size(); ++k) {
                const std::vector<Id> daMateria = DaMateria(codigos[k]);
                const bool oferece = std::any_of(daMateria.begin(), daMateria.end(),
                                                 [tipo](const Id id) { return Da(id).tipo == tipo; });
                if (oferece) ++oferecem;
            }
            if (oferecem >= kParaCombo) possiveis.push_back(tipo);
        }
        return possiveis;
    }
}

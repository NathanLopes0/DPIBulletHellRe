//
// As cartas de cada escolha (Cartas.h).
//

#include "Cartas.h"

#include <algorithm>
#include <cstddef>
#include <numeric>

#include "Combos.h"
#include "Conexoes.h"
#include "../../Regras/Variacao.h"

namespace Aprendizados {
namespace {

    /// Um indice de 'pesos' (nunca vazio), com a chance que o peso dele da.
    std::size_t Sortear(Variacao::Sorteio& sorteio, const std::vector<int>& pesos) {
        int sobra = sorteio.Inteiro(0, std::accumulate(pesos.begin(), pesos.end(), 0) - 1);
        std::size_t k = 0;
        while (sobra >= pesos[k]) sobra -= pesos[k++];
        return k;
    }
}

    int PesoDaCarta(const Caderno& caderno, const Id id, const std::vector<std::string>& aFrente) {
        int peso = Pesos::kBase;
        if (Combos::DaClasse(caderno, Da(id).tipo) > 0) peso += Pesos::kDaClasse;
        if (!Conexoes::Fecha(caderno, id).empty()) peso += Pesos::kFecha;
        // O par dela ainda pode sair: e de uma materia que vai dar carta, e o aluno nao o tem.
        const bool prepara = std::any_of(Conexoes::Lista().begin(), Conexoes::Lista().end(), [&](const auto& c) {
            if (c.a != id && c.b != id) return false;
            const Id par = c.a == id ? c.b : c.a;
            return std::any_of(aFrente.begin(), aFrente.end(), [&](const std::string& materia) {
                const std::vector<Id> dela = DaMateria(materia);
                return std::find(dela.begin(), dela.end(), par) != dela.end();
            });
        });
        if (prepara) peso += Pesos::kPrepara;
        return peso;
    }

    std::vector<Id> Cartas(const Caderno& caderno, const std::string& materia, const std::uint32_t semente,
                           const std::vector<std::string>& aFrente) {
        std::vector<Id> faltam;
        for (const Id id : DaMateria(materia)) {
            if (!caderno.Tem(id)) faltam.push_back(id);
        }
        if (static_cast<int>(faltam.size()) <= kCartas) return faltam;

        // O sorteio (D14, S13), pelo Sorteio do jogo - o mesmo em qualquer maquina: sem reposicao, as
        // primeiras por peso e a ultima, a vaga livre, com todas valendo o mesmo.
        Variacao::Sorteio sorteio(semente);
        std::vector<Id> resto(faltam);
        std::vector<Id> cartas;
        while (static_cast<int>(cartas.size()) < kCartas) {
            const bool livre = static_cast<int>(cartas.size()) >= Pesos::kPorPeso;
            std::vector<int> pesos;
            for (const Id id : resto) pesos.push_back(livre ? 1 : PesoDaCarta(caderno, id, aFrente));
            const std::size_t k = Sortear(sorteio, pesos);
            cartas.push_back(resto[k]);
            resto.erase(resto.begin() + static_cast<std::ptrdiff_t>(k));
        }

        // De volta na ordem do catalogo.
        std::vector<Id> emOrdem;
        for (const Id id : faltam) {
            if (std::find(cartas.begin(), cartas.end(), id) != cartas.end()) emOrdem.push_back(id);
        }
        return emOrdem;
    }

    std::optional<Id> CartaDaTroca(const Caderno& caderno, const std::string& materia, const std::uint32_t semente,
                                   const std::vector<Id>& naMesa, const std::vector<std::string>& aFrente) {
        std::vector<Id> faltam;
        std::vector<int> pesos;
        for (const Id id : DaMateria(materia)) {
            if (caderno.Tem(id) || std::find(naMesa.begin(), naMesa.end(), id) != naMesa.end()) continue;
            faltam.push_back(id);
            pesos.push_back(PesoDaCarta(caderno, id, aFrente));
        }
        if (faltam.empty()) return std::nullopt;
        Variacao::Sorteio sorteio(semente);
        return faltam[Sortear(sorteio, pesos)];
    }
}

//
// As cartas de cada escolha (Cartas.h).
//

#include "Cartas.h"

#include <algorithm>
#include <cstddef>

#include "Combos.h"
#include "Conexoes.h"
#include "../../Regras/Variacao.h"

namespace Aprendizados {

    namespace {
        /// Se o caderno ja tem algum poder de materia da classe de 'id'.
        bool DaClasseQueTem(const Caderno& caderno, const Id id) {
            return Combos::DaClasse(caderno, Da(id).tipo) > 0;
        }
    }

    std::vector<Id> Cartas(const Caderno& caderno, const std::string& materia, const std::uint32_t semente) {
        std::vector<Id> faltam;
        for (const Id id : DaMateria(materia)) {
            if (!caderno.Tem(id)) faltam.push_back(id);
        }
        if (static_cast<int>(faltam.size()) <= kCartas) return faltam;

        // As que fecham uma conexao com o que o aluno ja tem.
        std::vector<Id> conectoras;
        std::vector<Id> outras;
        for (const Id id : faltam) (Conexoes::Fecha(caderno, id).empty() ? outras : conectoras).push_back(id);

        Variacao::Sorteio sorteio(semente);
        if (conectoras.empty()) {
            // O sorteio (D14): kCartas das que faltam, embaralhadas pelo Sorteio do jogo - o mesmo em
            // qualquer maquina -, e de volta na ordem do catalogo.
            std::vector<int> quais(faltam.size());
            for (size_t k = 0; k < quais.size(); ++k) quais[k] = static_cast<int>(k);
            sorteio.Embaralhar(quais);
            quais.resize(static_cast<size_t>(kCartas));
            std::sort(quais.begin(), quais.end());
            std::vector<Id> cartas;
            for (const int k : quais) cartas.push_back(faltam[static_cast<size_t>(k)]);
            return cartas;
        }

        // Com conexao a fechar (Buildcraft, secao 4): uma carta de conexao, sorteada entre as que
        // fecham, e nao mais que uma; uma complementar, da classe que o aluno ja tem; e uma surpresa, de
        // classe que ele nao tem. E preferencia, e nao garantia: faltando uma das duas, completa pelo
        // sorteio. O aluno pode recusar a conexao.
        sorteio.Embaralhar(conectoras);
        sorteio.Embaralhar(outras);
        std::vector<Id> cartas{conectoras.front()};
        std::vector<Id> resto(outras);
        const auto pegar = [&](const bool complementar) {
            const auto it = std::find_if(resto.begin(), resto.end(), [&](const Id id) {
                return DaClasseQueTem(caderno, id) == complementar;
            });
            if (it == resto.end() || static_cast<int>(cartas.size()) >= kCartas) return;
            cartas.push_back(*it);
            resto.erase(it);
        };
        pegar(true);
        pegar(false);
        for (size_t k = 0; static_cast<int>(cartas.size()) < kCartas && k < resto.size(); ++k) cartas.push_back(resto[k]);
        // Se faltar carta sem conexao, as outras conectoras completam, por ultimo: nunca menos cartas
        // que antes, e mais de uma de conexao so quando nao ha outro jeito.
        for (size_t k = 1; static_cast<int>(cartas.size()) < kCartas && k < conectoras.size(); ++k) {
            cartas.push_back(conectoras[k]);
        }

        // De volta na ordem do catalogo.
        std::vector<Id> emOrdem;
        for (const Id id : faltam) {
            if (std::find(cartas.begin(), cartas.end(), id) != cartas.end()) emOrdem.push_back(id);
        }
        return emOrdem;
    }
}

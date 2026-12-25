//
// Os combos (S12, D15): tres da mesma classe dao o combo dela.
//

#pragma once

#include <optional>
#include <string>
#include <vector>

#include "Caderno.h"

namespace Aprendizados {

    /// O combo de cada classe e um aprendizado a mais do catalogo, sem materia e sem carta: vem junto
    /// com a carta que fecha a classe, entra no caderno logo depois dela e tem a sua barra na grade.
    namespace Combos {
        /// Quantos da mesma classe dao o combo.
        constexpr int kParaCombo = 3;
        /// Se 'id' e um combo, e nao um aprendizado de materia.
        bool E(Id id);
        /// O combo da classe 'tipo': a compilacao (tiro), o off-by-one (raspao), a redundancia (defesa),
        /// a interrupcao (campo), o overflow (Ponto Extra) e o modo kernel (Foco).
        Id Do(Tipo tipo);
        /// Quantos aprendizados de materia da classe 'tipo' o caderno tem: o combo nao conta.
        int DaClasse(const Caderno& caderno, Tipo tipo);
        /// O combo que vem junto se o aluno aprender 'carta' agora: ela e a kParaCombo-esima da classe
        /// dela. Sem nada se nao fecha - ele ja a tem, a classe fica com menos, ou ja fechou.
        std::optional<Id> Fecha(const Caderno& caderno, Id carta);
        /// O aluno aprende 'carta' e, se ela fecha a classe, o combo logo depois dela. Devolve o combo
        /// que veio junto.
        std::optional<Id> Aprender(Caderno& caderno, Id carta);
        /// A etiqueta da carta na escolha: a classe e quantos dela o aluno ja tem, ate kParaCombo
        /// ("TIRO 2/3").
        std::string Etiqueta(const Caderno& caderno, Tipo tipo);
        /// As classes que o plano de um semestre deixa fechar, pelo que o catalogo ja tem: as que ao
        /// menos kParaCombo das materias com escolha ('codigos', o codigo de cada prova, na ordem; a
        /// ultima nao deixa escolha) oferecem. Na ordem de Tipo. O sorteio das cartas ainda decide se a
        /// carta da classe sai em cada uma.
        std::vector<Tipo> Possiveis(const std::vector<std::string>& codigos);
    }
}

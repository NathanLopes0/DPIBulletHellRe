//
// As cartas de cada escolha do semestre.
//

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "Caderno.h"

namespace Aprendizados {

    /// As cartas da escolha depois de aprovar a materia 'materia' (o codigo), para quem tem 'caderno'
    /// (D8, D14, S4): 'quantas' sorteadas com 'semente' entre os aprendizados dela que ele ainda nao tem,
    /// e na ordem do catalogo. Com tantos ou menos, saem todos, e a semente nao muda nada; sem
    /// nenhum, vazio, e a escolha e pulada. A mesma semente da sempre as mesmas cartas.
    ///
    /// As primeiras Pesos::kPorPeso saem por peso (PesoDaCarta): o que o aluno ja tem puxa o sorteio, e
    /// nao o decide. A ultima e a vaga livre: qualquer das que sobraram, com a mesma chance. 'aFrente':
    /// as materias que ainda vao dar carta neste semestre (Semestre::MateriasAFrente). 'parceiro': na dupla,
    /// o caderno do outro aluno, com que as cartas tambem se conectam (Conexoes::FechaComOParceiro).
    constexpr int kCartas = 3;
    std::vector<Id> Cartas(const Caderno& caderno, const std::string& materia, std::uint32_t semente,
                           const std::vector<std::string>& aFrente = {}, int quantas = kCartas,
                           const Caderno* parceiro = nullptr);

    /// Os pesos do sorteio (requisitos-semestre.md, S13).
    namespace Pesos {
        constexpr int kPorPeso = 2;   ///< quantas cartas saem por peso
        constexpr int kBase = 2;      ///< toda carta
        constexpr int kDaClasse = 1;  ///< a mais: o aluno ja tem um poder da classe dela
        constexpr int kFecha = 6;     ///< a mais: ela fecha uma conexao agora, sozinha ou com o parceiro
        constexpr int kPrepara = 2;   ///< a mais: o par dela, numa conexao, e de uma materia a frente
    }
    /// A carta que entra no lugar de uma das 'naMesa', quando o aluno troca (S4): outra da mesma materia, que
    /// ele nao tem e que nao esta na mesa, por peso. Nada se nao sobrou nenhuma.
    std::optional<Id> CartaDaTroca(const Caderno& caderno, const std::string& materia, std::uint32_t semente,
                                   const std::vector<Id>& naMesa, const std::vector<std::string>& aFrente = {},
                                   const Caderno* parceiro = nullptr);
    int PesoDaCarta(const Caderno& caderno, Id id, const std::vector<std::string>& aFrente, const Caderno* parceiro = nullptr);
}

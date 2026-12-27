//
// O semestre guardado entre as provas, para quem sai do jogo continuar depois.
//

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "Materias.h"
#include "Semestre.h"

/// O semestre que ficou no meio, como dado e como texto (JSON). Um por quem joga: o de quem joga sozinho e o de
/// cada dupla. Quando ele e guardado e quando deixa de valer e com o Game (Game::GuardarSemestre): so a tela
/// entre as provas o guarda, e comecar a prova o apaga - menos a final, que o deixa marcado (Dados::naLuta). Quem fala
/// com o disco e o SemestreGuardadoArquivo.
namespace SemestreGuardado {

    struct Dados {
        std::uint32_t semente = 0;
        /// A sequencia de provas em que ele comecou (Semestre::Regras::sequencia): o recorde e dela, mesmo que o
        /// jogo tenha mudado no meio.
        int sequencia = 1;
        /// De quem ele e, na ordem de Retrato::alunos.
        std::vector<std::string> matriculas;
        Semestre::Retrato retrato;
        /// O codigo dele nos dados gerais (DadosDoSemestre::Diario::Codigo); vazio no guardado por uma versao de antes.
        std::string registro;
        /// A prova final comecou, e o jogo fechou antes de ela acabar: quem volta a perdeu, e so falta registrar isso.
        /// Nas outras provas o semestre some; este ja estava concluido, e o recorde dele espera a final se decidir.
        bool naLuta = false;
    };

    /// O nome do arquivo de quem joga: "semestre-12345.json", ou "semestre-12345-678.json" na dupla, a mesma em
    /// qualquer ordem. Nao e nome de ficha, que e so a matricula (FichaArquivo::ListarMatriculas). Vazio se
    /// alguem nao tem matricula: o visitante nao guarda.
    std::string NomeDoArquivo(const std::vector<std::string>& matriculas);

    /// As materias vao pelo codigo, e os poderes pela chave: a ordem do materias.json pode mudar.
    std::string Serializar(const Dados& dados, const Materias::Lista& materias);

    /// O contrario; vazio se o texto nao e um semestre em curso. Nunca lanca.
    std::optional<Dados> Desserializar(const std::string& texto, const Materias::Lista& materias);

    /// O mesmo semestre com os alunos na ordem de 'matriculas': a dupla pode voltar com os lados trocados, e
    /// cada um fica com o que e dele. Vazio se ele nao e dessas matriculas.
    std::optional<Dados> NaOrdemDe(const Dados& dados, const std::vector<std::string>& matriculas);
}

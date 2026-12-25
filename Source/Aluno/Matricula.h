//
// A matricula do aluno: o que e uma matricula valida e como ela e digitada.
//

#pragma once

#include <string>

/// Nao conhece Game, Scene, SDL nem arquivo: so transforma texto. A matricula so identifica.
namespace Matricula {

    /// A matricula da UFV tem no maximo seis digitos. Pode ter menos: 89384 tem
    /// cinco, 115849 tem seis.
    inline constexpr int kMaximoDeDigitos = 6;

    /// Por que uma matricula foi recusada. Enum em vez de bool porque a tela precisa dizer o que
    /// esta errado.
    enum class Erro {
        Nenhum,
        Vazia,          ///< nao digitou nada
        NaoSoNumeros,   ///< tem letra, pontuacao ou espaco no meio
        LongaDemais,    ///< mais de seis digitos
        Zero            ///< so zeros; ver a nota em Validar
    };

    struct Resultado {
        bool valida = false;

        /// A matricula sem zeros a esquerda. E por ela que a ficha e procurada no disco, entao
        /// "089384" e "89384" sao o mesmo aluno e nao dois.
        std::string canonica;

        Erro erro = Erro::Vazia;
    };

    /// Diz se o texto serve como matricula e devolve a forma canonica.
    Resultado Validar(const std::string& digitada);

    /// A frase que a tela mostra para cada erro. Vazia quando nao ha erro.
    std::string MensagemDeErro(Erro erro);

    /// Aplica uma tecla ao texto que esta sendo digitado. Toda a regra de digitacao mora aqui, e
    /// nao na tela: so digito entra, e nada entra depois do sexto.
    std::string Digitar(const std::string& atual, char tecla);

    /// Apaga o ultimo caractere. Texto vazio continua vazio.
    std::string Apagar(const std::string& atual);

    /// Como a matricula aparece na tela e nos arquivos. Hoje e a propria canonica.
    std::string ParaExibir(const std::string& canonica);

    /// Quantos digitos do fim ficam borrados quando a matricula e de OUTRO aluno.
    inline constexpr int kDigitosBorrados = 2;
    /// O que fica no lugar de cada um (U+2022, que as duas fontes do jogo desenham).
    inline const char* kBorrado = "\u2022";

    /// Como a matricula de OUTRO aluno aparece nas listas - os rankings, o rival da turma, a atracao
    /// e o mural dos formados: os dois ultimos digitos borrados, "893••". No gabinete a matricula e a
    /// unica identificacao, e quem copiava a do primeiro do ranking entrava na ficha dele. A do
    /// proprio aluno, no alto da tela, continua inteira (ParaExibir). Uma matricula de ate dois
    /// digitos fica toda borrada; o que nao e matricula (o visitante) passa como esta.
    std::string ParaOutros(const std::string& canonica);

    /// A matricula de quem desenvolve o jogo: a ficha dela tem tudo completo, para testar.
    inline const char* kDeDesenvolvimento = "1";

    /// Se a matricula fica fora de todos os rankings (os da materia, do curso, de semestres e da
    /// semana) e nao conta posicao para ninguem. A ficha dela continua gravando como as outras.
    bool ForaDoRanking(const std::string& canonica);

    /// O rotulo de quem escolheu jogar sem se identificar.
    inline const char* kVisitante = "visitante";
}

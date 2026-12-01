//
// A condicao de um experimento: as mecanicas que esta execucao desliga.
//

#pragma once

#include <string>
#include <vector>

/// Para comparar o jogo com e sem uma mecanica - os padroes de jogo como variavel do estudo, como
/// em Emmerich e Masuch -, o gabinete abre com --condicao, e cada tentativa grava a dela
/// (dados-das-tentativas.md). Sem --condicao, tudo ligado, como sempre. Desligar tira a mecanica do
/// jogo, e nao da medida: o que o aluno faz continua contado. Nao conhece Game nem SDL.
namespace Experimento {

    /// O que se pode desligar.
    enum class Mecanica {
        Brilho,      ///< o projetil que vai num aluno brilha na cor dele
        Cobertura,   ///< derrubar o que ia no parceiro paga inteiro - desligada, apaga o brilho junto
        Papeis,      ///< a mira vai em quem mais incomoda; desligada, os dois revezam
        Raspao,      ///< passar rente paga
        Perto,       ///< a duvida de perto vale mais
        Devolutiva,  ///< quem reprova ve onde a nota caiu e o que mais o acertou
        Sincronia,   ///< os dois Pontos Extras juntos soltam a onda
        Valeu,       ///< quem foi coberto solta um coracao na cor de quem cobriu
        Sinal,       ///< o Botao 3, na dupla, da um sinal na cor do aluno
        Toque,       ///< no resultado da dupla aprovada, o toca aqui com o Botao 3 dos dois
        Titulos,     ///< no resultado da dupla, cada aluno ganha um titulo pelo que mais fez
        Ajuste,      ///< quem vem reprovando ganha uma prova um pouco mais leve (Ajuste.h)
        Convite,     ///< na dupla, quem gasta o Ponto Extra acende o do parceiro: a sincronia vira resposta
        Medidor,     ///< na dupla, cada ajuda enche o medidor, e cheio ele solta o estudo em grupo
        Branco,      ///< na dupla, quem erra demais em pouco tempo da branco, e o parceiro explica
        Fio,         ///< na dupla, os dois em foco e perto: a linha entre eles desfaz o que a cruza
        Turma,       ///< na dupla, os dois de perto perguntam como turma: a Duvida maior, valendo mais
        Cadeado,     ///< na dupla, o professor fecha o cadeado duplo, que cada um abre pela sua metade
        Cerco,       ///< na dupla, a prova oral: o cerco que so o parceiro quebra
    };

    /// Todas, na ordem em que o nome da condicao as lista.
    constexpr Mecanica kTodas[] = {Mecanica::Brilho, Mecanica::Cobertura, Mecanica::Papeis,
                                   Mecanica::Raspao, Mecanica::Perto, Mecanica::Devolutiva,
                                   Mecanica::Sincronia, Mecanica::Valeu, Mecanica::Sinal,
                                   Mecanica::Toque, Mecanica::Titulos, Mecanica::Ajuste,
                                   Mecanica::Convite, Mecanica::Medidor, Mecanica::Branco,
                                   Mecanica::Fio, Mecanica::Turma, Mecanica::Cadeado, Mecanica::Cerco};

    /// O nome na linha de comando, sem o "sem-": "brilho", "cobertura"...
    const char* Nome(Mecanica m);

    /// O que esta execucao desliga.
    class Condicao {
    public:
        void Desligar(Mecanica m) { mDesligadas |= Bit(m); }

        /// A mecanica vale nesta execucao? O brilho cai junto com a cobertura: ele prometeria o
        /// que nao paga.
        [[nodiscard]] bool Ligada(const Mecanica m) const {
            if (m == Mecanica::Brilho && (mDesligadas & Bit(Mecanica::Cobertura))) return false;
            return (mDesligadas & Bit(m)) == 0;
        }

        /// O que vai na coluna 'condicao': "sem-brilho+sem-papeis", na ordem de kTodas; "normal"
        /// com tudo ligado.
        [[nodiscard]] std::string Nome() const;

    private:
        static unsigned Bit(const Mecanica m) { return 1u << static_cast<unsigned>(m); }
        unsigned mDesligadas = 0;
    };

    /// Le o texto de --condicao: "normal", ou nomes com "sem-" separados por virgula ou "+"
    /// ("sem-brilho,sem-papeis"). O que nao se reconhece vai para 'problemas' e e ignorado.
    Condicao Ler(const std::string& texto, std::vector<std::string>* problemas = nullptr);
}

//
// As datas do ano em que o jogo se enfeita: o que cai em cada dia, o chapeu e a frase de cada uma.
//

#pragma once

#include <optional>
#include <string>
#include <vector>

#include "Natal.h"

/// O Natal (Natal.h) abriu o caminho, e as outras datas seguem a mesma regra: so enfeite, sem mexer em
/// regra, colisao ou sorteio, e desligado na simulacao. As datas fixas saem de uma tabela; o Carnaval e a
/// Pascoa, de uma conta a partir do ano. Nao conhece SDL nem o relogio: quem diz que dia e hoje e o Game.
namespace DatasDoAno {

    struct Dia {
        int ano = 0;
        int mes = 0;   ///< 1 a 12
        int dia = 0;   ///< 1 a 31
    };
    inline bool operator==(const Dia& a, const Dia& b) { return a.ano == b.ano && a.mes == b.mes && a.dia == b.dia; }

    /// "2027-02-09"; vazio se nao for um dia que existe.
    std::optional<Dia> Ler(const std::string& texto);

    /// Os dias corridos desde um dia fixo: a diferenca de dois dias e a dos numeros deles.
    int Numero(const Dia& d);
    /// 'd' mais 'dias' (ou menos, se negativo).
    Dia Somar(const Dia& d, int dias);
    /// 1 no primeiro de janeiro, 365 ou 366 no ultimo de dezembro.
    int DoAno(const Dia& d);

    /// O domingo de Pascoa do ano, no calendario gregoriano (a conta de Meeus, Jones e Butcher).
    Dia Pascoa(int ano);

    enum class Festa {
        AnoNovo,           ///< 31/12 a 6/1
        Carnaval,          ///< da sexta antes do fim de semana anterior ate a quarta de cinzas
        Pascoa,            ///< do Domingo de Ramos ao de Pascoa
        PrimeiroDeAbril,
        FestaJunina,       ///< junho inteiro
        Turing,            ///< 23/6, o dia em que Alan Turing nasceu: junto com a festa junina
        Ufv,               ///< a semana de 28/8, o aniversario da UFV
        Programador,       ///< o dia 256 do ano
        Professor,         ///< a semana de 15/10
        Halloween,         ///< as duas ultimas semanas de outubro
        Natal,             ///< dezembro
    };

    /// As festas do dia, a principal primeiro: e dela o chapeu e a frase. Quase sempre uma ou nenhuma; duas
    /// quando uma data de um dia so cai dentro de outra (o Turing em junho, o 1o de abril na Pascoa).
    std::vector<Festa> Do(const Dia& hoje);

    /// Um relogio de antes de o jogo existir esta errado (o do gabinete, sem a pilha, volta no tempo): sem enfeite.
    constexpr int kPrimeiroAno = 2026;

    /// As festas com o jogo aberto em 'hoje'. 'pedido': o dia veio da linha de comando (--dia), e vale ate na
    /// simulacao, que sem ele fica sem enfeite. 'natal': o --natal (so o Natal, em qualquer dia) ou o
    /// --sem-natal (as outras continuam).
    std::vector<Festa> Ativas(const Dia& hoje, bool pedido, std::optional<bool> natal, bool simulando);

    /// O nome dela, para o log.
    const char* Nome(Festa festa);

    /// O chapeu dos professores e do D do titulo.
    const Natal::Chapeu& Chapeu(Festa festa);

    /// A saudacao do menu e da tela de atracao. O Ano-Novo diz o ano que comeca; a UFV e o Turing, quantos
    /// anos fazem.
    std::string Frase(Festa festa, const Dia& hoje);

    /// O ano que se festeja: o de 'hoje', e em dezembro ja o proximo.
    int AnoQueComeca(const Dia& hoje);
    /// A UFV foi inaugurada em 28/8/1926 (a ESAV), e Alan Turing nasceu em 23/6/1912.
    constexpr int kAnoDaUfv = 1926;
    constexpr int kAnoDoTuring = 1912;
}

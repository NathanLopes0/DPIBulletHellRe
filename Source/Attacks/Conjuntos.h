//
// Os conjuntos do Pascal na fase 2 do Luizinho.
//

#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "Fase.h"
#include "../Regras/Dificuldade.h"
#include "../Regras/Variacao.h"

/// A fase 2 do Luizinho e o Pascal, a linguagem favorita do professor, no que ela tem de mais seu: o
/// conjunto escrito no codigo, com o "in", as operacoes + - * e os intervalos; o vetor que comeca em
/// qualquer indice, e o de letras; e o tipo que e so um pedaco de outro. O campo e um vetor de nove
/// colunas, o x do codigo e a coluna em que o aluno esta, e chove nas colunas em que a condicao vale.
/// As condicoes e o erro 201 foram conferidos no Free Pascal 3.2.2.
namespace Conjuntos {

    /// Os nomes que o codigo e os dados dividem. Um teste confere cada um.
    constexpr const char* kFaseDosConjuntos = "StateTwo";
    constexpr const char* kGatilhoDaChuva = "chuva";
    constexpr const char* kGatilhoDaAtribuicao = "atribuicao";

    // ---- O vetor ----

    constexpr int kColunas = 9;

    /// O tipo do indice: 1..9, 'a'..'i' ou 60..68. Nenhum e negativo: o Pascal aceita o vetor
    /// array[-4..4], mas o Turbo e o Free Pascal nao aceitam o conjunto de -4..4.
    enum class Indice { Numeros, Letras, Notas };
    constexpr int kIndices = 3;

    /// O indice da coluna 'i' (de 0 a 8) como o codigo o escreve: 4, 'd', 63.
    std::string Escrito(Indice t, int i);
    /// A cara do chip que cai na coluna 'i', sem as aspas da letra: "Numero4", "LetraD", "Nota63".
    std::string Cara(Indice t, int i);

    // ---- A condicao ----

    /// Um pedaco do vetor, com as duas pontas dentro. O de uma coluna so escreve so ela.
    struct Intervalo {
        int de = 0;
        int ate = 0;
    };
    std::string Escrito(Indice t, const Intervalo& i);

    enum class Forma {
        Pertence,      ///< x in ['a'..'c', 'g'..'i']
        Uniao,         ///< x in [1..3] + [7..9]
        Diferenca,     ///< x in [1..9] - [4..6]
        Intersecao,    ///< x in [1..6] * [3..9]
        Negacao,       ///< not (x in [4..6])
        Subintervalo   ///< var x: 4..6; - fora dele, o Runtime error 201
    };
    constexpr int kFormas = 6;

    /// Um comando: os dois intervalos dele. A negacao e o subintervalo so usam o 'a'.
    struct Comando {
        Forma forma = Forma::Pertence;
        Indice indice = Indice::Numeros;
        Intervalo a;
        Intervalo b;
    };

    /// As colunas em que chove: as que cumprem a condicao - e, no subintervalo, as de fora dele.
    using Colunas = std::array<bool, kColunas>;
    Colunas Avaliar(const Comando& c);

    /// A condicao, como o codigo a escreve.
    std::string Condicao(const Comando& c);

    /// A linha que roda: "if x in [1..3, 7..9] then nota := nota - 1;". No subintervalo, a declaracao com o
    /// {$R+} que liga a conferencia e, quando chove, o erro dela.
    std::string Linha(const Comando& c, bool choveu);

    // ---- O sorteio ----

    /// O que todo comando cumpre: chove onde o aluno esta; chove em kMenosColunas a kMaisColunas; todo
    /// abrigo tem pelo menos kMenorAbrigo colunas juntas; e o mais perto fica a ate kMaisLonge delas.
    constexpr int kMenosColunas = 4;
    constexpr int kMaisColunas = 7;
    constexpr int kMenorAbrigo = 2;
    constexpr int kMaisLonge = 2;
    bool Vale(const Colunas& chove, int colunaDoAluno);

    /// Um comando da forma dada para o aluno em 'colunaDoAluno', sorteado entre os que valem. Perto
    /// da borda nenhuma intersecao vale, e vem uma negacao.
    Comando Proximo(Forma f, Indice t, int colunaDoAluno, std::uint32_t sorteio);

    /// As formas da luta: o conjunto escrito abre, o subintervalo fecha, e as do meio se embaralham.
    std::vector<Forma> OrdemDaLuta(Variacao::Sorteio& s);
    /// O indice de cada comando: um na primeira metade da fase e outro na segunda.
    std::vector<Indice> IndicesDaLuta(Variacao::Sorteio& s);

    // ---- O campo ----

    /// A coluna em que um x do campo cai, e o meio dela, num campo de 'largura'.
    int ColunaDe(float x, float largura);
    float MeioDaColuna(int i, float largura);

    /// Os x de uma linha da chuva na coluna, contados do meio dela: kPorLinha chips a kEntreChips um do
    /// outro, e as linhas impares deslocadas. O chip cabe na coluna, e o abrigo do lado fica inteiro.
    std::vector<float> DesviosDaLinha(int linha);
    constexpr int kPorLinha = 2;
    constexpr float kEntreChips = 60.0f;
    constexpr float kDeslocamento = 15.0f;
    constexpr float kLadoDoChip = 28.0f;
    /// De onde a chuva cai.
    constexpr float kTopoDaChuva = 70.0f;

    /// O professor: nesta altura, balancando kBalanco para cada lado do meio a cada kPeriodoDoBalanco.
    constexpr float kYDoProfessor = 160.0f;
    constexpr float kBalanco = 260.0f;
    constexpr float kPeriodoDoBalanco = 5.0f;

    // ---- O relogio ----

    /// Cada comando: as colunas acendem, kAviso depois chove em kLinhas linhas, uma a cada kEntreLinhas,
    /// e, num comando sim e noutro nao, o professor atira o ":=" num leque mirado, kAtribuicao depois de
    /// acender.
    constexpr int kComandos = 8;
    constexpr float kPrimeiro = 0.5f;
    constexpr float kPorComando = (Fase::kDuracao - kPrimeiro) / static_cast<float>(kComandos);
    constexpr float kAviso = 1.0f;
    constexpr int kLinhas = 2;
    constexpr float kEntreLinhas = 0.16f;
    constexpr float kAtribuicao = 1.3f;

    /// Se o comando k tem o ":=": o segundo, o quarto...
    constexpr bool TemAtribuicao(const int k) { return k % 2 == 1; }

    /// Quando cada comando comeca: o primeiro em kPrimeiro, e cada outro ate kFolgaDoHorario antes ou
    /// depois do ritmo de kPorComando, nunca menos de kMenorIntervalo depois do anterior.
    std::vector<float> Horarios(std::uint32_t sorteio);
    constexpr float kFolgaDoHorario = 0.4f;
    constexpr float kMenorIntervalo = 2.0f;

    /// As velocidades sao as dos ataques em fases.json (um teste confere).
    constexpr float kVelocidadeDaChuva = 480.0f;
    constexpr float kVelocidadeDaAtribuicao = 240.0f;
    /// O leque do ":=": quantos tiros, e a abertura dele em graus.
    constexpr int kTirosDaAtribuicao = 3;
    constexpr float kAberturaDaAtribuicao = 32.0f;

    /// O que o Dificil muda: a chuva e o ":=" saem 10% mais rapidos. O numero de tiros e o mesmo: com o respiro
    /// curto do Dificil depois de um acerto, dois a mais no leque dobravam os acertos da fase.
    struct Degrau {
        float rapidez = 1.0f;
    };
    Degrau DegrauDo(Dificuldade::Nivel n);
}

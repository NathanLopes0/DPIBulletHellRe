//
// O catalogo dos aprendizados do Modo Semestre: quais existem, de que materia e de que classe, e o
// texto de cada carta (requisitos-semestre.md, secao 5.2).
//

#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace Aprendizados {

    /// O que o poder mexe no jogo: a etiqueta da carta. O de Ponto Extra e o de Foco tambem os liberam: no
    /// semestre, o aluno comeca sem os dois (Estrelas.h, Foco.h).
    enum class Tipo { Tiro, Raspao, Defesa, Campo, PontoExtra, Foco };
    /// Todas as classes, na ordem delas.
    constexpr std::array<Tipo, 6> kTipos{Tipo::Tiro,  Tipo::Raspao,     Tipo::Defesa,
                                         Tipo::Campo, Tipo::PontoExtra, Tipo::Foco};

    /// Os aprendizados do catalogo, na ordem da secao 5.2: os sete de cada materia facil, os das medias, os
    /// das dificeis e, no fim, os combos (S12), um por classe, na ordem de Tipo.
    enum class Id {
        Select, OrderBy, Rollback, Distinct, Limit, Trigger, Join,
        ArvoreDeBusca, Avl, Lista, Heap, Pilha, VetorDinamico, Recursao,
        Pipeline, Predicao, Overclock, Ecc, Hlt, Dma, Simd,
        Turing, Kleene, NaoDeterminismo, Rejeita, EstadoMorto, Bombeamento, PalavraVazia,
        Divisao, Guloso, FechoConvexo, NRainhas, Particao, Mochila, BuscaBinaria,
        Css, Promise, Bolha, NaoEncontrado, Redirecionado, LocalStorage, Polling,
        Preguicosa, DuckTyping, TryCatch, ColetorDeLixo, Escopo, Sobrecarga, Gerador,
        Return, Ponteiro, Malloc, Breakpoint, ErroDeCompilacao, Acumulador, While,
        Fork, Rpc, Deadlock, CondicaoDeCorrida, Semaforo, Produtor, Mutex,
        Agentes, Retropropagacao, Neuronio, Guardrails, Alucinacao, Reforco, Lote,
        Regressao, Correlacao, Outlier, KMedias, Histograma, Bootstrap, Amostragem,
        Observer, BalaDePrata, CasoDeBorda, Testes, Kanban, EntregaContinua, CodeFreeze,
        Swap, Chmod, Snapshot, Kill9, RoundRobin, Overcommit, Sleep,
        Compilacao, OffByOne, Redundancia, Interrupcao, Overflow, ModoKernel
    };

    /// O que um numero da carta conta: cada um tem o seu desenho (DrawIconeDoPoderComponent).
    enum class Icone {
        Espera,    ///< de quanto em quanto tempo ele age
        Duracao,   ///< por quanto tempo
        Raspao,    ///< quantos raspoes o disparam
        Duvida,    ///< quais Duvidas do aluno, ou quantas
        Acerto,    ///< quantos acertos no professor
        Tiro,      ///< quantos tiros do professor
        Escudo,    ///< quantos tiros ele barra ou desfaz
        Estrela,   ///< a estrela do Ponto Extra
        Foco       ///< de quanto em quanto, ou por quanto tempo, com o foco segurado
    };
    /// Um numero da carta: o desenho e o texto curto embaixo dele ("a cada 12 s").
    struct Numero {
        Icone icone = Icone::Espera;
        std::string texto;
    };
    /// Quantos numeros cabem na carta, e quantas letras tem o texto de um deles pelo tanto que a carta mostra.
    constexpr int kNumeros = 3;
    constexpr int LetrasDoNumero(const int quantos) { return quantos >= 3 ? 14 : quantos == 2 ? 20 : 26; }
    /// Quantas letras tem a frase da carta: tres linhas dela.
    constexpr int kLetrasDaFrase = 80;

    struct Descricao {
        Id id = Id::Overclock;
        std::string chave;     ///< "overclock": o nome na linha de comando (--aprendizados)
        std::string materia;   ///< "INF250": o codigo da materia de onde ele vem; vazio no combo
        std::string nome;      ///< "overclock": o nome na carta
        std::string curto;     ///< "árvore": o nome na grade do canto da luta (S8), que tem pouco lugar
        Tipo tipo = Tipo::Raspao;
        std::string linha;     ///< o que ele faz, em lingua de quem nao cursa Computacao: ate kLetrasDaFrase
        std::vector<Numero> numeros;   ///< de quanto em quanto tempo, por quanto, quantos: ate kNumeros; vazio no combo
    };

    /// Todos, na ordem do catalogo: os de cada materia juntos, pela classe - os de tiro, o de
    /// raspao, os de defesa, os de campo, o de Ponto Extra e o de Foco -, e os combos no fim.
    const std::vector<Descricao>& Catalogo();
    const Descricao& Da(Id id);
    /// Os aprendizados da materia de codigo 'codigo' ("INF420"), na ordem do catalogo; vazio se ela
    /// ainda nao tem nenhum. O combo nao e de materia nenhuma.
    std::vector<Id> DaMateria(const std::string& codigo);
    /// O aprendizado de chave 'chave' ("overclock"), se existe.
    std::optional<Id> DaChave(const std::string& chave);
    /// "TIRO", "RASPÃO", "DEFESA", "CAMPO", "PONTO EXTRA", "FOCO": a etiqueta da carta.
    std::string NomeDoTipo(Tipo tipo);
}

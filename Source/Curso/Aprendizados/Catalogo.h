//
// O catalogo dos aprendizados do Modo Semestre: quais existem, de que materia e de que classe, e o
// texto de cada carta (requisitos-semestre.md, secao 5.2).
//

#pragma once

#include <optional>
#include <string>
#include <vector>

namespace Aprendizados {

    /// O que o poder mexe no jogo: a etiqueta da carta. O de Ponto Extra tambem o libera: no semestre, o
    /// aluno comeca sem ele (Estrelas.h).
    enum class Tipo { Tiro, Raspao, Defesa, Campo, PontoExtra };

    /// Os aprendizados do catalogo, na ordem da secao 5.2: os seis de cada materia facil, os das medias, os
    /// das dificeis e, no fim, os combos (S12), um por classe, na ordem de Tipo.
    enum class Id {
        Select, OrderBy, Rollback, Distinct, Limit, Trigger,
        ArvoreDeBusca, Avl, Lista, Heap, Pilha, VetorDinamico,
        Pipeline, Predicao, Overclock, Ecc, Hlt, Dma,
        Turing, Kleene, NaoDeterminismo, Rejeita, EstadoMorto, Bombeamento,
        Divisao, Guloso, FechoConvexo, NRainhas, Particao, Mochila,
        Css, Promise, Bolha, NaoEncontrado, Redirecionado, LocalStorage,
        Preguicosa, DuckTyping, TryCatch, ColetorDeLixo, Escopo, Sobrecarga,
        Return, Ponteiro, Malloc, Breakpoint, ErroDeCompilacao, Acumulador,
        Fork, Rpc, Deadlock, CondicaoDeCorrida, Semaforo, Produtor,
        Agentes, Retropropagacao, Neuronio, Guardrails, Alucinacao, Reforco,
        Regressao, Correlacao, Outlier, KMedias, Histograma, Bootstrap,
        Observer, BalaDePrata, CasoDeBorda, Testes, Kanban, EntregaContinua,
        Swap, Chmod, Snapshot, Kill9, RoundRobin, Overcommit,
        Compilacao, OffByOne, Redundancia, Interrupcao, Overflow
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
        Estrela    ///< a estrela do Ponto Extra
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
    /// raspao, os de defesa, os de campo e o de Ponto Extra -, e os combos no fim.
    const std::vector<Descricao>& Catalogo();
    const Descricao& Da(Id id);
    /// Os aprendizados da materia de codigo 'codigo' ("INF420"), na ordem do catalogo; vazio se ela
    /// ainda nao tem nenhum. O combo nao e de materia nenhuma.
    std::vector<Id> DaMateria(const std::string& codigo);
    /// O aprendizado de chave 'chave' ("overclock"), se existe.
    std::optional<Id> DaChave(const std::string& chave);
    /// "TIRO", "RASPÃO", "DEFESA", "CAMPO", "PONTO EXTRA": a etiqueta da carta.
    std::string NomeDoTipo(Tipo tipo);
}

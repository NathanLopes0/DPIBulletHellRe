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
    enum class Tipo { Tiro, Movimento, Defesa, Campo, PontoExtra };

    /// Os aprendizados do catalogo, na ordem da secao 5.2: os seis de cada materia facil, os das medias, os
    /// das dificeis e, no fim, os combos (S12), um por classe, na ordem de Tipo.
    enum class Id {
        Select, Indice, Rollback, Distinct, Limit, Trigger,
        ArvoreDeBusca, FilaCircular, Lista, Heap, Pilha, VetorDinamico,
        Pipeline, Predicao, Overclock, Ecc, Hlt, Dma,
        Turing, Kleene, NaoDeterminismo, Rejeita, EstadoMorto, Bombeamento,
        Divisao, Guloso, Amortizada, NRainhas, Particao, Mochila,
        Css, Promise, Transition, NaoEncontrado, Redirecionado, LocalStorage,
        Preguicosa, Despacho, TryCatch, ColetorDeLixo, Escopo, Sobrecarga,
        Return, Ponteiro, Goto, Breakpoint, ErroDeCompilacao, Acumulador,
        Fork, Rpc, Balanceamento, CondicaoDeCorrida, Semaforo, Produtor,
        Agentes, Retropropagacao, Gradiente, Guardrails, Alucinacao, Reforco,
        Regressao, Pca, Outlier, KMedias, Histograma, Bootstrap,
        Observer, BalaDePrata, Sprint, Testes, Kanban, EntregaContinua,
        Swap, TrocaDeContexto, Snapshot, Kill9, RoundRobin, Overcommit,
        Compilacao, Cache, Redundancia, Interrupcao, Overflow
    };

    struct Descricao {
        Id id = Id::Overclock;
        std::string chave;     ///< "overclock": o nome na linha de comando (--aprendizados)
        std::string materia;   ///< "INF250": o codigo da materia de onde ele vem; vazio no combo
        std::string nome;      ///< "overclock": o nome na carta
        std::string curto;     ///< "árvore": o nome na grade do canto da luta (S8), que tem pouco lugar
        Tipo tipo = Tipo::Movimento;
        std::string linha;     ///< o que ele faz, numa frase
        std::string conta;     ///< os numeros dele: de quanto em quanto tempo, por quanto, quantos
    };

    /// Todos, na ordem do catalogo: os de cada materia juntos, pela classe - os de tiro, o de
    /// movimento, os de defesa, os de campo e o de Ponto Extra -, e os combos no fim.
    const std::vector<Descricao>& Catalogo();
    const Descricao& Da(Id id);
    /// Os aprendizados da materia de codigo 'codigo' ("INF420"), na ordem do catalogo; vazio se ela
    /// ainda nao tem nenhum. O combo nao e de materia nenhuma.
    std::vector<Id> DaMateria(const std::string& codigo);
    /// O aprendizado de chave 'chave' ("overclock"), se existe.
    std::optional<Id> DaChave(const std::string& chave);
    /// "TIRO", "MOVIMENTO", "DEFESA", "CAMPO", "PONTO EXTRA": a etiqueta da carta.
    std::string NomeDoTipo(Tipo tipo);
}

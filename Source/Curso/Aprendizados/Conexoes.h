//
// As conexoes (Documento de design do Buildcraft, secao 3): dois aprendizados certos, de classes
// diferentes - menos as duas do foco, que juntam dois dele -, que juntos mudam o jeito de um agir. Todo
// aprendizado e peca de ao menos uma. Vem sozinha quando o caderno tem os dois, sem carta e sem gastar
// escolha, e nao entra no caderno: sai dele.
//

#pragma once

#include <cstdint>
#include <deque>
#include <string>
#include <vector>

#include "Caderno.h"

namespace Aprendizados {

    /// As conexoes, na ordem da lista. Cada uma e um par curado: nao ha uma para cada par possivel.
    enum class Conexao {
        /// guardrails (defesa) + 301 (campo): o tiro que a grade barra volta contra o professor.
        Desvio,
        /// o automato rejeita (campo) + retropropagacao (tiro): o que o automato rejeita alimenta o
        /// proximo backward().
        DadosDeTreino,
        /// HLT (campo) + Promise (tiro): as Duvidas atiradas com o clock parado resolvem juntas.
        Await,
        /// Turing (tiro) + neuronio (raspao): o disparo do neuronio adianta a cabeca da fita.
        TesteDeTuring,
        /// SELECT (tiro) + particao (campo): a consulta le tambem as bordas do corredor.
        TabelaParticionada,
        /// ORDER BY (raspao) + predicao (tiro): com os tiros em ordem, as proximas Duvidas preveem.
        VetorOrdenado,
        /// pilha (campo) + guloso (tiro): os pops vao primeiro nos derrubaveis.
        PopGuloso,
        /// malloc sem free (raspao) + swap (tiro): sem memoria, o disco descarrega.
        Thrashing,
        /// DISTINCT (campo) + outlier (defesa): os desviados que ficam juntos sao repetidos.
        LimpezaDeDados,
        /// divisao (tiro) + breakpoint (defesa): o tiro parado vira derrubavel.
        PassoAPasso,
        /// retropropagacao (tiro) + snapshot (defesa): a restauracao tambem ensina.
        Restauracao,
        /// event bubbling (raspao) + observer (tiro): a bolha que chega notifica os olhos.
        AddEventListener,
        // As de baixo sao so dados (Conexoes::Regra): quando uma peca age, a outra responde.
        PressaoDeMemoria,      ///< ColetorDeLixo + Malloc
        ProcessoZumbi,         ///< Fork + Kill9
        BuildQuebrado,         ///< ErroDeCompilacao + Testes
        DeployDesfeito,        ///< Rollback + EntregaContinua
        Webhook,               ///< Trigger + Kanban
        BibliotecaPadrao,      ///< VetorDinamico + Malloc
        EntradaESaida,         ///< Dma + RoundRobin
        ForkBomb,              ///< Bombeamento + Fork
        FilaDePrioridade,      ///< Heap + Mochila
        GravacaoEmDisco,       ///< LocalStorage + Swap
        OperadorSeta,          ///< Sobrecarga + Ponteiro
        Concatenacao,          ///< Kleene + Acumulador
        Contrapressao,         ///< Limit + Produtor
        Recompensa,            ///< Reforco + CasoDeBorda
        DozeColunas,           ///< Css + Bootstrap
        AlocacaoPreguicosa,    ///< Preguicosa + Overcommit
        Backtracking,          ///< ArvoreDeBusca + NRainhas
        Superescalar,          ///< Pipeline + Semaforo
        Finally,               ///< TryCatch + Return
        NovaTentativa,         ///< NaoEncontrado + Rpc
        Sudo,                  ///< Agentes + Chmod
        SobreajusteDoModelo,   ///< Alucinacao + Regressao
        TiroDeMisericordia,    ///< EstadoMorto + BalaDePrata
        BalanceamentoDeCarga,  ///< Avl + Histograma
        HyperThreading,        ///< Overclock + Fork
        FronteiraDeDecisao,    ///< FechoConvexo + KMedias
        PatosEmFila,           ///< Lista + DuckTyping
        DetectorDeDeadlock,    ///< Deadlock + Kill9
        CorrelacaoEspuria,     ///< Alucinacao + Correlacao
        CodigoDeHamming,       ///< Ecc + Kleene
        TesteInstavel,         ///< NaoDeterminismo + CasoDeBorda
        EventoConcorrente,     ///< CondicaoDeCorrida + Observer
        PonteiroPendente,      ///< Escopo + Ponteiro
        RedeProfunda,          ///< Neuronio + Regressao
        MaquinaUniversal,      ///< Overclock + Turing
        ProxyReverso,          ///< Redirecionado + Rpc
        MapReduce,             ///< Divisao + KMedias
        EscalonadorGuloso,     ///< Guloso + RoundRobin
        InjecaoDeSql,          ///< Select + Bolha
        PromiseRace,           ///< Promise + CondicaoDeCorrida
        CopiaDeSeguranca,      ///< EntregaContinua + Snapshot
        Watchpoint,            ///< Breakpoint + Observer
        // As da classe Foco: cada poder dela e peca de uma, com um de outra classe...
        Indice,                ///< Avl + Join
        MergeSort,             ///< Recursao + Divisao
        Gpu,                   ///< Simd + Neuronio
        EntradaVazia,          ///< PalavraVazia + CasoDeBorda
        GitBisect,             ///< BuscaBinaria + Testes
        IaGenerativa,          ///< Gerador + Agentes
        LoopInfinito,          ///< While + Kill9
        TesteAB,               ///< Amostragem + EntregaContinua
        VersaoEstavel,         ///< CodeFreeze + Snapshot
        // ...e as duas que juntam dois do foco.
        Barreira,              ///< Mutex + Lote
        LongPolling            ///< Polling + Sleep
    };

    namespace Conexoes {

        /// Quando a regra dispara.
        enum class Quando {
            Propria,   ///< a conexao tem codigo so dela na luta, e nao uma regra
            Agiu,      ///< a cada vez que o 'gatilho' age
            Serviu,    ///< so quando a vez dele foi util: apagou, capturou ou devolveu alguma coisa
            Gastou     ///< o aluno gastou um Ponto Extra (o 'gatilho' e a peca da classe)
        };
        /// O que a regra faz, com a forca 'quanto'.
        enum class Efeito {
            Agir,       ///< a outra peca age na hora; se ja esta na vez dela, outra comeca quando essa acabar
            Encher,     ///< a outra peca enche 'quanto' (0 a 1) da recarga
            Notificar,  ///< os olhos do observer atiram
            Retornar,   ///< o retorno que espera no campo volta para o aluno; sem nenhum, sai uma chamada
            Estrela,    ///< 'quanto' acertos a mais na conta da proxima estrela
            Rajada,     ///< tantas Duvidas no professor, uma atras da outra
            Leque,      ///< tantas Duvidas de uma vez, abertas em volta do rumo do professor
            Grade,      ///< tantas Duvidas para cima, uma por coluna do campo
            Acertar,    ///< tantos acertos no professor, sem voo
            Abrir       ///< tantos tiros perto do aluno viram derrubaveis
        };
        struct Regra {
            Quando quando = Quando::Propria;
            /// A peca que dispara; a outra e a que responde. Na Propria, so diz em quem a conexao vale quando
            /// ela e da dupla (EntreOsDois): no aluno da peca que responde.
            Id gatilho = Id::Guardrails;
            Efeito efeito = Efeito::Agir;
            float quanto = 1.0f;
            /// No maximo 'vezes' a cada 'janela' s (Cota).
            int vezes = 1;
            float janela = 1.0f;
            std::string carimbo;           ///< o que aparece em cima do aluno
        };
        /// O alcance do Efeito::Abrir (px), e o tempo entre as Duvidas da Rajada (s).
        constexpr float kAlcanceDoAbrir = 320.0f;
        constexpr float kEntreDaRajada = 0.07f;
        /// O que separa uma Duvida da outra no Leque (graus).
        constexpr float kGrausDoLeque = 9.0f;

        struct Descricao {
            Conexao id = Conexao::Desvio;
            Id a = Id::Guardrails;   ///< as duas pecas, na ordem do catalogo
            Id b = Id::Redirecionado;
            std::string nome;        ///< "desvio 301": o nome na carta e no caderno
            std::string linha;       ///< o que muda, em lingua de quem joga, numa frase
            std::string conta;       ///< os limites: quantos, de quanto em quanto tempo
            Regra regra{};           ///< o que ela faz na luta, se nao tem codigo so dela
            /// A peca que responde ao gatilho da regra.
            [[nodiscard]] Id Alvo() const { return regra.gatilho == a ? b : a; }
        };

        /// Todas, na ordem de Conexao: a lista explicita, sem registro sozinho.
        const std::vector<Descricao>& Lista();
        const Descricao& Da(Conexao id);
        /// As que o caderno ja tem inteiras, na ordem da lista.
        std::vector<Conexao> Ativas(const Caderno& caderno);
        /// As que a carta 'carta' fecha agora: o caderno tem a outra peca, e nao tem esta.
        std::vector<Conexao> Fecha(const Caderno& caderno, Id carta);
        /// As que a carta 'carta' deixa pela metade, e que ainda podem fechar neste semestre: a outra peca
        /// e de uma das materias 'aFrente' (Semestre::MateriasAFrente), e o caderno nao a tem.
        std::vector<Conexao> Prepara(const Caderno& caderno, Id carta, const std::vector<std::string>& aFrente);

        // ---- Entre os dois alunos da dupla ----

        /// As mesmas conexoes, com uma peca em cada caderno: quando a carta de um age, a do outro responde.
        /// As que o 'um' e o 'outro' fecham juntos, na ordem da lista. A que um deles ja tem inteira e so
        /// dele (Ativas), e nao vale de novo aqui.
        std::vector<Conexao> EntreOsDois(const Caderno& um, const Caderno& outro);
        /// As que a carta 'carta' fecha agora com o caderno do parceiro: ele tem a outra peca, e o aluno nao.
        std::vector<Conexao> FechaComOParceiro(const Caderno& caderno, const Caderno& parceiro, Id carta);
        /// Se 'id' e peca de alguma conexao.
        bool Peca(Id id);

        /// Um limite de vezes por janela de tempo: no maximo 'maximo' vezes em quaisquer 'janela' s.
        /// O que a conexao faz passa por aqui, para nao virar chuva nem cadeia sem fim.
        class Cota {
        public:
            Cota(int maximo, float janela) : mMaximo(maximo), mJanela(janela) {}
            /// Gasta uma vez aos 't' s, se cabe. Devolve se gastou.
            bool Gastar(float t);
            /// Quantas ainda cabem aos 't' s.
            [[nodiscard]] int Restam(float t) const;

        private:
            int mMaximo;
            float mJanela;
            std::deque<float> mVezes;
        };

        // ---- O desvio 301 (guardrails + 301) ----
        namespace Desvio {
            /// Cada tiro barrado sai como uma Duvida no professor; no maximo tantas por janela (s). A
            /// grade barra tres por subida, a cada 15 s: a cota so pesa se outra coisa a levantar.
            constexpr int kMaximo = 3;
            constexpr float kJanela = 5.0f;
        }

        // ---- Os dados de treino (o automato rejeita + retropropagacao) ----
        namespace DadosDeTreino {
            /// Cada tiro rejeitado guarda um dado, ate kTeto; o proximo backward() solta uma Duvida a
            /// mais por dado guardado, e os gasta. Sem backward(), eles esperam: nao somam alem do teto.
            constexpr int kTeto = 3;
            /// Quantos dados ficam guardados depois de somar 'novos' aos 'tem'.
            int Guardar(int tem, int novos);
        }

        // ---- O await (HLT + Promise) ----
        namespace Await {
            /// Com o clock parado, as Duvidas novas do aluno voam kVoo (s) e esperam, ate kMaximo; quando ele
            /// volta, todas saem no professor, kFator vezes mais rapidas e valendo kVale.
            constexpr int kMaximo = 6;
            constexpr float kVoo = 0.12f;
            constexpr float kFator = 2.0f;
            /// Cada uma que esperou vale por tantas: o professor congelado levaria as de sempre na hora, e a
            /// espera sozinha so as atrasava.
            constexpr float kVale = 2.0f;
        }

        // ---- O teste de Turing (Turing + neuronio) ----
        namespace TesteDeTuring {
            /// Cada disparo do neuronio faz a cabeca ler kCasas da fita na hora; no maximo um por janela (s).
            constexpr int kCasas = 4;
            constexpr float kJanela = 2.0f;
        }

        // ---- A tabela particionada (SELECT + particao) ----
        namespace TabelaParticionada {
            /// Com o corredor aberto, a consulta le as duas bordas dele: ate kLinhas derrubaveis por corredor,
            /// e cada um volta como uma Duvida no professor. O professor numa das bordas tambem leva.
            constexpr int kLinhas = 8;
        }

        // ---- O vetor ordenado (ORDER BY + predicao) ----
        namespace VetorOrdenado {
            /// Depois do ORDER BY, as proximas kDuvidas preveem: num vetor ordenado, a predicao de desvio acerta
            /// quase sempre. No maximo uma vez por janela (s).
            constexpr int kDuvidas = 5;
            constexpr float kJanela = 2.0f;
        }

        // ---- O thrashing (malloc sem free + swap) ----
        namespace Thrashing {
            /// Cada malloc() que comeca a vazar descarrega o disco inteiro; um por janela (s).
            constexpr float kJanela = 3.0f;
        }

        // ---- A limpeza de dados (DISTINCT + outlier) ----
        namespace LimpezaDeDados {
            /// No fim do outlier, os desviados a menos de kPerto (px) um do outro sao repetidos; somem ate
            /// kMaximo.
            constexpr float kPerto = 40.0f;
            constexpr int kMaximo = 8;
        }

        // ---- A restauracao (retropropagacao + snapshot) ----
        namespace Restauracao {
            /// O acerto que o snapshot desfaz solta kDuvidas de onde ele pegou, uma a cada kEntre (s); no maximo
            /// uma vez por janela (s).
            constexpr int kDuvidas = 3;
            constexpr float kEntre = 0.1f;
            constexpr float kJanela = 8.0f;
        }

        // ---- O addEventListener (event bubbling + observer) ----
        namespace AddEventListener {
            /// Cada bolha que chega ao professor notifica os olhos; no maximo uma por janela (s).
            constexpr float kJanela = 1.0f;
        }
    }
}

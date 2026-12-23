//
// As conexoes (Documento de design do Buildcraft, secao 3): dois aprendizados certos, de classes
// diferentes, que juntos mudam o jeito de um agir. Vem sozinha quando o caderno tem os dois, sem
// carta e sem gastar escolha, e nao entra no caderno: sai dele.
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
        /// Turing (tiro) + analise amortizada (movimento): a moeda gasta adianta a cabeca da fita.
        FitaPaga,
        /// SELECT (tiro) + particao (campo): a consulta le tambem as bordas do corredor.
        TabelaParticionada,
        /// predicao (tiro) + transition (movimento): a meia-volta faz as proximas Duvidas preverem.
        DesvioPrevisto,
        /// pilha (campo) + guloso (tiro): os pops vao primeiro nos derrubaveis.
        PopGuloso,
        /// transition (movimento) + swap (tiro): a meia-volta depois do raspao descarrega o disco.
        WriteBack,
        /// DISTINCT (campo) + outlier (defesa): os desviados que ficam juntos sao repetidos.
        LimpezaDeDados,
        /// divisao (tiro) + breakpoint (defesa): o tiro parado vira derrubavel.
        PassoAPasso,
        /// retropropagacao (tiro) + snapshot (defesa): a restauracao tambem ensina.
        Restauracao,
        /// fila circular (movimento) + observer (tiro): dar a volta notifica os olhos.
        NotificacaoCircular
    };

    namespace Conexoes {

        struct Descricao {
            Conexao id = Conexao::Desvio;
            Id a = Id::Guardrails;   ///< as duas pecas, na ordem do catalogo
            Id b = Id::Redirecionado;
            std::string nome;        ///< "desvio 301": o nome na carta e no caderno
            std::string linha;       ///< o que muda, em lingua de quem joga, numa frase
            std::string conta;       ///< os limites: quantos, de quanto em quanto tempo
        };

        /// Todas, na ordem de Conexao: a lista explicita, sem registro sozinho.
        const std::vector<Descricao>& Lista();
        const Descricao& Da(Conexao id);
        /// As que o caderno ja tem inteiras, na ordem da lista.
        std::vector<Conexao> Ativas(const Caderno& caderno);
        /// As que a carta 'carta' fecha agora: o caderno tem a outra peca, e nao tem esta.
        std::vector<Conexao> Fecha(const Caderno& caderno, Id carta);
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
            /// volta, todas saem no professor, kFator vezes mais rapidas.
            constexpr int kMaximo = 6;
            constexpr float kVoo = 0.12f;
            constexpr float kFator = 2.0f;
        }

        // ---- A fita paga (Turing + analise amortizada) ----
        namespace FitaPaga {
            /// Cada moeda gasta faz a cabeca ler kCasas da fita na hora; no maximo kMaximo moedas por janela
            /// (s): a conta inteira, uma vez.
            constexpr int kCasas = 2;
            constexpr int kMaximo = 4;
            constexpr float kJanela = 4.0f;
        }

        // ---- A tabela particionada (SELECT + particao) ----
        namespace TabelaParticionada {
            /// Com o corredor aberto, a consulta le as duas bordas dele: ate kLinhas derrubaveis por corredor,
            /// e cada um volta como uma Duvida no professor. O professor numa das bordas tambem leva.
            constexpr int kLinhas = 8;
        }

        // ---- O desvio previsto (predicao + transition) ----
        namespace DesvioPrevisto {
            /// Depois da meia-volta, as proximas kDuvidas preveem; no maximo uma meia-volta por janela (s).
            constexpr int kDuvidas = 3;
            constexpr float kJanela = 2.0f;
        }

        // ---- O write-back (transition + swap) ----
        namespace WriteBack {
            /// A meia-volta ate kLogo (s) depois de um tiro ir para o disco o descarrega; uma por janela (s).
            constexpr float kLogo = 0.5f;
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

        // ---- A notificacao circular (fila circular + observer) ----
        namespace NotificacaoCircular {
            /// Uma volta por janela (s) notifica: ir e vir na borda nao vira chuva.
            constexpr float kJanela = 1.0f;
        }
    }
}

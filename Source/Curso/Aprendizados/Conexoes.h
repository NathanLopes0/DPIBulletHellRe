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
        DadosDeTreino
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
    }
}

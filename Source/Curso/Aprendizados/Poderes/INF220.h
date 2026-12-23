//
// As regras puras dos poderes da INF 220 (o Thiago): o SELECT, o indice, o ROLLBACK, o DISTINCT, o
// LIMIT e o TRIGGER. O lado SDL de cada um esta em Scenes/Battle/PoderesDoAluno/, e a previa da carta em
// Previas/INF220.cpp.
//

#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "../../../Motor/Math.h"
#include "../Ritmo.h"

namespace Aprendizados {

    // ---- O SELECT (INF 220, o Thiago): a cada oito Duvidas, a proxima e a coluna inteira ----
    namespace Select {
        /// As casas da linha da tabela que enchem embaixo do aluno: uma por Duvida.
        constexpr int kCasas = 8;
        /// Se a Duvida de numero 'n' (0, 1, 2... das que o aluno lancou) e a consulta: a que vem
        /// depois de kCasas cheias.
        bool Consulta(int n);
        /// Quantas casas estao cheias depois de 'n' Duvidas: de 0 a kCasas.
        int Cheias(int n);
        /// A meia largura da coluna (px): a do aluno.
        constexpr float kMeiaColuna = 22.0f;
        /// Se um corpo em 'x', de raio 'raio', esta na coluna do aluno em 'xAluno'.
        bool NaColuna(float xAluno, float x, float raio);
        /// A coluna acende e se apaga de cima para baixo neste tempo (s).
        constexpr float kVidaDaColuna = 0.45f;
    }

    // ---- O indice (INF 220): por onde o aluno passou entra nele, e voltar la e rapido ----
    namespace Indice {
        /// O campo vira kColunas colunas. A que o aluno deixa leva kIndexar (s) para entrar no indice; voltar a
        /// uma indexada da o impulso - kFator vezes a velocidade de sempre, por kImpulso (s) - e gasta a entrada.
        constexpr int kColunas = 8;
        constexpr float kIndexar = 3.5f;
        constexpr float kFator = 1.5f;
        constexpr float kImpulso = 0.5f;
        /// A coluna de 'x' no campo de 'esquerda' a 'direita' (0 a kColunas - 1).
        int Coluna(float x, float esquerda, float direita);
        /// As entradas, uma por coluna.
        class Tabela {
        public:
            Tabela() { mFalta.fill(kFora); }
            /// Mais 'dt' s, com o aluno na 'coluna'. Devolve se ele acabou de entrar numa indexada.
            bool Andar(int coluna, float dt);
            /// Quanto da entrada da 'coluna' ja esta gravado: 1, pronta; 0, fora do indice.
            [[nodiscard]] float Gravada(int coluna) const;
            [[nodiscard]] int Prontas() const;

        private:
            static constexpr float kFora = -1.0f;
            /// Quanto falta (s) para a entrada de cada uma; zero, pronta.
            std::array<float, kColunas> mFalta{};
            int mOnde = -1;
        };
    }

    // ---- O ROLLBACK (INF 220): a transacao em volta do aluno; se a nota cair, ela volta ----
    namespace Rollback {
        /// A cada 20 s, por 5 s.
        constexpr Ritmo kRitmo{8.0f, 20.0f, 5.0f};
        /// Quanto da transacao ainda falta aos 't' s (1 no BEGIN, 0 no fim; 0 fora dela).
        float Resta(float t);
        /// A moldura tracejada: a meia largura (px) e o traco.
        constexpr float kMeiaMoldura = 40.0f;
        constexpr float kTraco = 8.0f;
    }

    // ---- O DISTINCT (INF 220): de cada par de tiros colados, um some ----
    namespace Distinct {
        /// A cada 8 s; a vez e o risco dos repetidos sumindo.
        constexpr Ritmo kRitmo{4.0f, 8.0f, 0.5f};
        /// Mais perto que isto (px), dois tiros sao o mesmo.
        constexpr float kPerto = 28.0f;
        /// Um repetido: o que fica e o que sai, pelos indices em 'tiros'.
        struct Par {
            std::size_t fica = 0;
            std::size_t sai = 0;
        };
        /// Os repetidos de 'tiros', na ordem: cada um fica se nao ha outro que ficou a menos de
        /// 'perto', e sai se ha - fica um de cada grupo.
        std::vector<Par> Repetidos(const std::vector<Vector2>& tiros, float perto = kPerto);
    }

    // ---- O LIMIT (INF 220): o professor nao passa de tantos tiros no campo ----
    namespace Limit {
        /// A cada 12 s, por 3 s.
        constexpr Ritmo kRitmo{9.0f, 12.0f, 3.0f};
        constexpr int kLimite = 16;
        /// Quantos dos 'naFila' tiros - os que esperam e os que nascem - saem, com 'andando' no campo: ate o
        /// limite. Os outros esperam parados onde nasceram.
        int Passam(int andando, int naFila);
        /// No fim da vez, a fila que sobrou sai aos poucos: toda em ate kEscoa (s) - antes da proxima vez -, com o
        /// mesmo tempo entre um e outro, e nunca mais que kSaida (s).
        constexpr float kEscoa = 8.0f;
        constexpr float kSaida = 0.2f;
        struct Vazao {
            float entre = kSaida;
            float resto = 0.0f;
            void Comecar(int naFila);
            /// Quantos saem nestes 'dt' s.
            int Andar(float dt);
        };
    }

    // ---- O TRIGGER (INF 220): pegar uma estrela apaga os tiros em volta ----
    namespace Trigger {
        /// AFTER INSERT OR DELETE ON bolso: a cada estrela que entra, e a cada uma que o aluno gasta, uma onda
        /// curta ate tantos px dele.
        constexpr float kAlcance = 200.0f;
    }
}

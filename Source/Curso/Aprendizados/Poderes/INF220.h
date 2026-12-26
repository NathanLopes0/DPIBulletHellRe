//
// As regras puras dos poderes da INF 220 (o Thiago): o SELECT, o ORDER BY, o ROLLBACK, o DISTINCT, o
// LIMIT, o JOIN e o TRIGGER. O lado SDL de cada um esta em Scenes/Battle/PoderesDoAluno/, e a previa da
// carta em Previas/INF220.cpp.
//

#pragma once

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

    // ---- O ORDER BY (INF 220): os tiros em volta se arrumam em colunas, com o aluno entre duas ----
    namespace OrderBy {
        constexpr int kRaspoes = 5;
        /// ORDER BY x: cada tiro a ate kAlcance (px) vai para a coluna mais perto dele, em kArruma (s), e cai reto,
        /// a pelo menos kCai (px/s). As colunas ficam a kColuna (px) uma da outra, e o aluno, no meio de duas:
        /// parado, ele so leva raspao delas.
        constexpr float kAlcance = 300.0f;
        constexpr float kColuna = 64.0f;
        constexpr float kArruma = 0.3f;
        constexpr float kCai = 140.0f;
        /// O lugar do aluno (px, para cada lado): o tiro grande vai para a primeira coluna em que nao encosta nele.
        constexpr float kDoAluno = 8.0f;
        /// As colunas ficam desenhadas por tanto (s): o tempo de os tiros passarem pelo aluno.
        constexpr float kVez = 2.0f;
        /// A coluna do tiro de raio 'raio' em 'x', com o aluno em 'aluno' (px): do lado em que o tiro esta.
        float Coluna(float x, float aluno, float raio);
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

    // ---- O JOIN (INF 220): no foco, dois tiros viram uma linha so, e ela e do aluno ----
    namespace Join {
        /// A cada kEntre s com o foco segurado, os dois tiros mais perto do aluno, a ate kAlcance (px), se
        /// juntam no meio do caminho entre eles, em kJunta (s), e saem dali como uma Duvida no professor.
        constexpr float kEntre = 1.5f;
        constexpr float kAlcance = 260.0f;
        constexpr float kJunta = 0.2f;
    }

    // ---- O TRIGGER (INF 220): pegar uma estrela apaga os tiros em volta ----
    namespace Trigger {
        /// AFTER INSERT OR DELETE ON bolso: a cada estrela que entra, e a cada uma que o aluno gasta, uma onda.
        /// Ela vai a kOnda px do aluno, e mais kPorEstrela por estrela no bolso, ate kEstrelas: com a que entrou,
        /// e com a que esta saindo. O bolso de sempre tem 3; com o vetor dinamico (INF213.h), 6.
        constexpr float kOnda = 100.0f;
        constexpr float kPorEstrela = 50.0f;
        constexpr int kEstrelas = 6;
        float Onda(int estrelas);
    }
}

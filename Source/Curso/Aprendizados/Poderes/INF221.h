//
// As regras puras dos poderes da INF 221 (a Maria Lucia): o observer, a bala de prata, a sprint, os
// testes e o Kanban. O lado SDL de cada um esta em Scenes/Battle/PoderesDoAluno/, e a previa da carta em
// Previas/INF221.cpp.
//

#pragma once

#include <cstddef>
#include <vector>

#include "../../../Motor/Math.h"
#include "../Ritmo.h"

namespace Aprendizados {

    // ---- O observer (INF 221, a Maria Lucia): olhos inscritos no professor atiram quando ele vira ----
    namespace Observer {
        /// A cada tantas Duvidas que acertam o professor, um olho se inscreve; ate kMaximo.
        constexpr int kCadaQuantos = 15;
        constexpr int kMaximo = 3;
        /// Quantos olhos 'acertos' Duvidas no professor ja inscreveram.
        int Olhos(int acertos);
        /// O professor muda de direcao quando vira mais que tanto (graus), e notifica no maximo uma vez a
        /// cada kEntre (s). Mais devagar que kParado (px/s), ele nao tem direcao.
        constexpr float kVirada = 60.0f;
        constexpr float kEntre = 0.4f;
        constexpr float kParado = 20.0f;
        /// Se andar a 'agora' e mudar de direcao de quem andava a 'antes': os dois andando, e o angulo
        /// entre eles maior que kVirada.
        bool Mudou(Vector2 antes, Vector2 agora);
    }

    // ---- A bala de prata (INF 221): quatro Duvidas juntas, que acertam como quatro ----
    namespace BalaDePrata {
        /// A cada 10 s; a vez e so o anel em volta dela.
        constexpr Ritmo kRitmo{5.0f, 10.0f, 0.6f};
        /// Quantas Duvidas juntas, e o tamanho dela (vezes o de uma Duvida, no desenho).
        constexpr int kVale = 4;
        constexpr float kEscala = 1.8f;
    }

    // ---- A sprint (INF 221): anda e atira mais rapido ----
    namespace Sprint {
        /// A cada 12 s, por 3 s; a espera corre no relogio do poder.
        constexpr Ritmo kRitmo{6.0f, 12.0f, 3.0f};
        /// Tantas vezes mais rapido; e cada Duvida do gatilho sai com outra a tanto (px) do lado.
        constexpr float kFator = 1.3f;
        constexpr float kAoLado = 14.0f;
    }

    // ---- Os testes (INF 221): o acerto que viria quebra um teste ----
    namespace Testes {
        /// A cada tanto (s) sem levar tiro, um teste passa; ate kMaximo.
        constexpr float kEspera = 8.0f;
        constexpr int kMaximo = 3;
        /// Depois de quebrar, um pouco sem levar tiro (s): o tiro que encostou nao acerta de novo.
        constexpr float kProtecao = 0.5f;
        /// A suite: quantos passam, e ha quanto tempo o aluno nao leva tiro.
        struct Suite {
            int passando = 0;
            float semTiro = 0.0f;
            /// 'dt' s sem tiro: a cada kEspera, mais um passa (ate kMaximo; cheia, a espera nao conta).
            void Andar(float dt);
            /// O acerto que viria: com um passando, ele quebra, a espera recomeca e devolve verdadeiro.
            bool Quebrar();
            /// O aluno levou o tiro: a espera recomeca.
            void Apanhou() { semTiro = 0.0f; }
            /// Quanto da espera do proximo ja passou (0 a 1); cheia, 1.
            [[nodiscard]] float Fracao() const;
        };
    }

    // ---- O Kanban (INF 221): o professor tem limite de trabalho em andamento ----
    namespace Kanban {
        /// O limite de tiros dele em campo; na interrupcao, por um instante, kLimiteNoIrq.
        constexpr int kLimite = 40;
        constexpr int kLimiteNoIrq = 30;
        /// O limite nao se cumpre sozinho: cada kAcertos acertos no professor, ou um projetil derrubado,
        /// concluem um cartao, e cada cartao cancela ate kPorCartao dos mais velhos acima do limite. Sem
        /// passar do limite, os cartoes esperam, ate kMaximo.
        constexpr int kAcertos = 10;
        constexpr int kPorCartao = 6;
        constexpr int kMaximo = 3;
        /// O quadro: os cartoes prontos, e os acertos do que esta sendo feito.
        struct Quadro {
            int cartoes = 0;
            int acertos = 0;
            void Acertou();
            void Derrubou();
            /// Usa um cartao, se ha.
            bool Puxar();
        };
        /// Os cancelados, pelos indices em 'idades' (o tempo de vida de cada tiro): os mais velhos, ate
        /// sobrar 'limite', e no maximo 'quantos'. No empate, o de indice menor primeiro.
        std::vector<std::size_t> Cancelados(const std::vector<float>& idades, int limite, int quantos);
    }
}

//
// As regras puras dos poderes da INF 221 (a Maria Lucia): o observer, a bala de prata, o caso de borda, os
// testes, o Kanban, a entrega continua e o code freeze. O lado SDL de cada um esta em
// Scenes/Battle/PoderesDoAluno/, e a previa da carta em Previas/INF221.cpp.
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

    // ---- A bala de prata (INF 221): cinco Duvidas juntas, que acertam como cinco ----
    namespace BalaDePrata {
        /// Ela sai quando kCarga acertos no professor a carregam; levar um tiro tira metade da carga.
        constexpr int kCarga = 16;
        struct Carga {
            int acertos = 0;
            void Acertou();
            void Apanhou() { acertos /= 2; }
            /// Cheia, devolve verdadeiro e esvazia: ela sai.
            bool Sair();
            [[nodiscard]] float Fracao() const;
        };
        /// Quantas Duvidas juntas, e o tamanho dela (vezes o de uma Duvida, no desenho).
        constexpr int kVale = 5;
        constexpr float kEscala = 1.8f;
    }

    // ---- O caso de borda (INF 221): raspar e testar a borda, e nela mora o defeito que ninguem testou ----
    namespace CasoDeBorda {
        /// Os tres testes de um limite: um a menos, ele, e um a mais.
        constexpr int kRaspoes = 3;
        /// O teste de numero 'n' (1 a kRaspoes), no carimbo.
        const char* Teste(int n);
        /// Achado o defeito, as proximas kDuvidas do gatilho valem kPeso acertos cada uma.
        constexpr int kDuvidas = 8;
        constexpr float kPeso = 2.0f;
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

    // ---- A entrega continua (INF 221): sem levar tiro, uma estrela e entregue ao lado do aluno ----
    namespace EntregaContinua {
        /// O pipeline inteiro leva kEntre s sem levar tiro, em kEtapas partes iguais; levar tiro quebra o
        /// build, e ele recomeca do zero.
        constexpr float kEntre = 20.0f;
        constexpr int kEtapas = 3;
        /// Gastar e um hotfix: uma onda curta, ate tantos px do aluno.
        constexpr float kAlcance = 240.0f;
        /// O nome da etapa 'k': "build", "test", "deploy".
        const char* Etapa(int k);
        /// A etapa em curso com 'sem' s sem levar tiro (0 a kEtapas - 1).
        int EtapaEm(float sem);
        /// A estrela nasce a tantos px do aluno, para o lado de dentro do campo de 'esquerda' a 'direita', e um
        /// pouco acima: ela cai na altura dele.
        constexpr float kAoLado = 90.0f;
        constexpr float kAcima = 60.0f;
        Vector2 Lugar(Vector2 aluno, float esquerda, float direita);
    }

    // ---- O code freeze (INF 221): na vespera do prazo, nada mais muda ----
    namespace CodeFreeze {
        /// Com o foco segurado, os tiros que estao a ate kRaio (px) do aluno param, e os que entram tambem, por
        /// kDura (s). Acabado o tempo, ou solto o foco, todos quebram. A area abre em kAbre (s).
        constexpr float kRaio = 170.0f;
        constexpr float kDura = 1.5f;
        constexpr float kAbre = 0.25f;
        /// Depois de quebrar, quanto ate poder congelar de novo (s).
        constexpr float kRecarga = 10.0f;
    }
}

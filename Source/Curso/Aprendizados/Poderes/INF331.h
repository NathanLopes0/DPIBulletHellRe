//
// As regras puras dos poderes da INF 331 (o Vladimir): a maquina de Turing, o fecho de Kleene, o
// nao-determinismo, o automato que rejeita, o estado morto, o lema do bombeamento e a palavra vazia. O lado
// SDL de cada um esta em Scenes/Battle/PoderesDoAluno/, e a previa da carta em Previas/INF331.cpp.
//

#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "../../../Motor/Math.h"
#include "../Raspoes.h"
#include "../Ritmo.h"

namespace Aprendizados {

    // ---- A maquina de Turing (INF 331, o Vladimir): a fita embaixo do aluno, e cada 1 lido sai ----
    namespace Turing {
        /// A fita: tantas casas de tanto (px), embaixo do aluno. A cabeca anda uma casa a cada kPasso
        /// (s), de uma ponta a outra e de volta - uma volta sem repetir as pontas.
        constexpr int kCasas = 8;
        constexpr float kCasa = 14.0f;
        constexpr float kPasso = 0.2f;
        constexpr int kPassosPorVolta = 2 * (kCasas - 1);
        /// Quanto acima do centro do aluno fica o meio da fita (px): embaixo nao cabe, que o aluno vive
        /// no fundo do campo.
        constexpr float kAcima = 50.0f;
        /// A casa da cabeca no passo 'passo' (0, 1, 2...): vai e volta na fita.
        int Cabeca(int passo);
        /// Quantos 1 a fita tem na volta 'volta' (0, 1, 2...): o castor ocupado escreve um a mais a cada
        /// volta, e com a fita cheia ela e apagada e o programa recomeca.
        int Uns(int volta);
        /// Se a casa 'casa' e 1 com 'uns' escritos: os 1 se escrevem do meio para as pontas.
        bool Um(int casa, int uns);
        /// O estado da maquina no passo 'passo' (o q do rotulo): a volta, de 0 a kCasas - 1.
        int Estado(int passo);
    }

    // ---- O fecho de Kleene (INF 331): cada raspao e uma letra, e a palavra vira uma rajada ----
    namespace Kleene {
        /// (a|b)*: o tiro que passa pela esquerda e um a; o que passa pela direita, um b. Sem raspar nada por kPausa
        /// (s), ou com kMaximo letras, a palavra acaba: cada letra vira uma Duvida - com kDobra letras ou mais,
        /// duas -, uma a cada kEntre (s). Levar tiro rejeita a palavra. Depois da aceita, o automato descansa
        /// (Raspoes::kDescanso), e nao le nada.
        constexpr float kPausa = 1.5f;
        constexpr int kMaximo = 10;
        constexpr int kDobra = 5;
        constexpr float kEntre = 0.05f;
        /// Quantas Duvidas a palavra de 'letras' vale.
        int Vale(int letras);
        class Palavra {
        public:
            /// O combo da classe (o off-by-one): cada palavra ja comeca com uma letra a mais.
            void ComecarDeUm() { mDeGraca = true; }
            /// Mais um raspao, pelo 'lado' (-1 a esquerda, 1 a direita).
            void Ler(int lado);
            /// Mais 'dt' s. Devolve quantas letras tinha a palavra que acabou agora; zero, nenhuma acabou.
            int Andar(float dt);
            /// Devolve se havia palavra para rejeitar.
            bool Rejeitar();
            [[nodiscard]] const std::string& Letras() const { return mLetras; }
            /// Quanto falta da pausa que acaba a palavra (1 a 0).
            [[nodiscard]] float Resta() const { return mLetras.empty() ? 0.0f : mResta / kPausa; }
            /// A barra: enche ate a palavra que vale em dobro; depois da aceita, a do descanso.
            [[nodiscard]] Recarga NaGrade() const;

        private:
            std::string mLetras;
            float mResta = 0.0f;
            bool mDeGraca = false;
            Raspoes::Descanso mDescanso;
        };
    }

    // ---- O nao-determinismo (INF 331): o aluno em dois estados, ele e o espelho ----
    namespace NaoDeterminismo {
        /// A cada 12 s, por 2 s, o ramo: o espelho anda espelhado do outro lado do campo e atira junto.
        constexpr Ritmo kRitmo{6.0f, 12.0f, 2.0f};
        /// O espelho acerta como o aluno: um circulo deste raio (px).
        constexpr float kRaio = 12.0f;
        /// O espelho de 'aluno' no campo de 'esquerda' a 'direita' (px): do outro lado do meio, na mesma
        /// altura.
        Vector2 Espelho(Vector2 aluno, float esquerda, float direita);
    }

    // ---- O automato rejeita (INF 331): os tiros perto do aluno sao rejeitados e voltam como Duvida ----
    namespace Rejeita {
        /// A cada 10 s; a vez e o diagrama aberto.
        constexpr Ritmo kRitmo{5.0f, 10.0f, 0.6f};
        /// O alcance da leitura (px), e no maximo tantos tiros por vez.
        constexpr float kAlcance = 160.0f;
        constexpr int kMaximo = 8;
        /// Os tiros lidos, pelos indices em 'tiros': os de ate kAlcance de 'aluno', do mais perto ao mais
        /// longe, ate kMaximo.
        std::vector<std::size_t> Lidos(Vector2 aluno, const std::vector<Vector2>& tiros);
    }

    // ---- O estado morto (INF 331): a palavra do aluno leva o professor ao estado de onde nada sai ----
    namespace EstadoMorto {
        /// O aluno escreve andando: cada virada e uma letra, depois de kLetra px para o lado novo. Com
        /// kPalavra letras em kPrazo s, o automato do professor nao tem para onde ir: por kDuracao s, nenhum
        /// tiro dele nasce. Le pela primeira vez aos kPrimeiro s, e de novo kEspera s depois de cada palavra.
        constexpr float kLetra = 40.0f;
        constexpr int kPalavra = 3;
        constexpr float kPrazo = 2.0f;
        constexpr float kDuracao = 1.5f;
        constexpr float kPrimeiro = 4.0f;
        constexpr float kEspera = 12.0f;
        /// O que o automato leu ate agora: para onde o aluno anda (Rumo::Direcao) e quantos px andou para
        /// esse lado; o lado da ultima letra, e ha quantos segundos cada uma foi escrita, da mais velha a mais
        /// nova. O primeiro lado nao e letra: ainda nao houve virada.
        struct Leitura {
            int lado = 0;
            float andou = 0.0f;
            int ultimo = 0;
            std::vector<float> letras;
        };
        /// Mais 'dt' s, com o aluno a 'velocidade' (px/s). Devolve se a palavra se completou; as letras dela
        /// se apagam.
        bool Ler(Leitura& leitura, Vector2 velocidade, float dt);
        /// A barra aos 't' s: acesa por kDuracao desde 'comecou' (negativo: nunca); enchendo ate 'le', quando
        /// ele volta a ler; cheia, lendo.
        Recarga EmT(float t, float comecou, float le);
    }

    // ---- O lema do bombeamento (INF 331): o Ponto Extra gasto se repete ----
    namespace Bombeamento {
        /// Cada gasto solta uma onda na hora e mais kVezes, uma a cada kEntre s, de onde o aluno estiver, ate
        /// kAlcance px dele: a palavra uvwxy com o meio bombeado.
        constexpr int kVezes = 2;
        constexpr float kEntre = 1.0f;
        constexpr float kAlcance = 300.0f;
        /// A palavra com o meio 'i' vezes: "uvwxy" com uma, "uvvwxxy" com duas.
        std::string Palavra(int i);
        /// Quantas das repetidas ja sairam 'desde' s depois do gasto (0 a kVezes).
        int Sairam(float desde);
    }

    // ---- A palavra vazia (INF 331): a unica de tamanho zero ----
    namespace PalavraVazia {
        /// Com o foco segurado, o raio da hitbox do aluno cai a kRaio (px), menos da metade do de sempre, em
        /// kAbre (s), e volta no mesmo tanto quando ele solta. Menor que isso, desviar deixava de importar.
        constexpr float kRaio = 3.0f;
        constexpr float kAbre = 0.25f;
        /// O raio dela, com 'aberta' (0 a 1) do encolher feito e o de sempre 'inteiro' (px). O que ja nao
        /// passa de kRaio nao encolhe.
        float Raio(float inteiro, float aberta);
        /// Se o tiro a 'distancia' (px, entre os centros), de raio 'raio', acertaria a hitbox de sempre e passa
        /// pela de agora: foi ela que salvou o aluno.
        bool Salvou(float distancia, float raio, float inteiro, float agora);
    }
}

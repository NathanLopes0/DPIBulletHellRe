//
// As regras puras dos poderes da INF 331 (o Vladimir): a maquina de Turing, o fecho de Kleene, o
// nao-determinismo, o automato que rejeita, o estado morto e o lema do bombeamento. O lado SDL de cada um
// esta em Scenes/Battle/PoderesDoAluno/, e a previa da carta em Previas/INF331.cpp.
//

#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "../../../Motor/Math.h"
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

    // ---- O fecho de Kleene (INF 331): andando para o mesmo lado, a palavra cresce e o aluno arranca ----
    namespace Kleene {
        /// Uma letra a cada tanto (s) andando para o mesmo lado; com kParaArrancar letras, o aluno anda
        /// kFator vezes mais rapido ate virar ou parar. A palavra para de crescer em kMaximo.
        constexpr float kLetra = 0.4f;
        constexpr int kParaArrancar = 4;
        constexpr int kMaximo = 8;
        constexpr float kFator = 1.4f;
        /// Abaixo disto (px/s), o aluno esta parado.
        constexpr float kParado = 20.0f;
        /// Parado ou para outro lado por menos que isto (s), a palavra segue: um toque solto no teclado,
        /// ou a diagonal de passagem, nao a zera.
        constexpr float kTolerancia = 0.12f;
        /// O lado para onde o aluno anda: 0 parado, e de 1 a 8 as oito direcoes, a cada 45 graus.
        int Direcao(Vector2 velocidade);
        /// A palavra lida ate agora: a direcao, as letras, o tempo desde a ultima (s) e ha quanto tempo
        /// o aluno esta fora do lado dela (s).
        struct Palavra {
            int direcao = 0;
            int letras = 0;
            float tempo = 0.0f;
            float fora = 0.0f;
        };
        /// A palavra depois de 'dt' s andando para 'direcao': a mesma soma uma letra a cada kLetra;
        /// outra, ou parado, por kTolerancia zera - e a palavra nova e do lado novo.
        Palavra Ler(Palavra palavra, int direcao, float dt);
        bool Arranca(const Palavra& palavra);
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
        /// O que o automato leu ate agora: para onde o aluno anda (Kleene::Direcao) e quantos px andou para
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
}

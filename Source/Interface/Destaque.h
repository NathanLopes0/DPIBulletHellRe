//
// O movimento das telas de escolha: o foco, a entrada dos cartoes e a trilha das provas do semestre.
//

#pragma once

#include <vector>

/// Como um cartao das telas de escolha se mexe: cresce e pulsa em foco, entra em fila quando a tela
/// abre, e, na faixa do Modo Semestre, as provas em miniatura acendem uma a uma. Tudo e funcao do
/// tempo, e nada segura o botao: quem ja sabe o que quer confirma no primeiro quadro, com a tela
/// ainda se mexendo. Puro: so numeros. Quem desenha sao o DrawCartaoComponent e o
/// DrawTrilhaDoSemestreComponent.
namespace Destaque {

    // ---- Os poucos quadros ----
    //
    // O movimento e de fliperama: em vez de deslizar, cada coisa passa por poucas posicoes, em pixels de
    // kPixel. As funcoes daqui ja devolvem o valor assim.

    /// O lado de um pixel das telas de escolha (Components/DrawComponents/Pixels.h).
    constexpr int kPixel = 4;
    /// 'x' (0 a 1; fora disso, a ponta mais perto) no mais perto de 'passos' degraus iguais.
    float EmPassos(float x, int passos);
    /// Qual dos 'quantos' quadros de uma animacao que se repete esta na tela aos 't' segundos.
    int QuadroEm(float t, float porSegundo, int quantos);

    /// 0 a 1, suave nas pontas; fora disso, a ponta mais perto.
    float Suave(float x);
    /// 0 a 1, passando um pouco do lugar e voltando: quem chega estalando. A maior passada e de
    /// kPassada.
    float Estalo(float x);
    constexpr float kPassada = 0.1f;

    // ---- O foco ----

    /// Quanto o foco leva para chegar a um cartao, e para sair dele (s).
    constexpr float kFoco = 0.14f;
    /// O foco de um cartao (0 a 1) um quadro depois: anda para 1 com o cursor nele, e para 0 sem.
    float Andar(float foco, bool comOCursor, float deltaTime);
    /// Quanto o cartao em foco cresce para cada lado (px).
    constexpr int kCresce = 2 * kPixel;
    /// Em quantos passos ele cresce.
    constexpr int kPassosDoFoco = 2;
    /// A moldura em foco pulsa: de 0 a 1 e de volta, uma vez a cada kPulso segundos.
    constexpr float kPulso = 1.6f;
    float Pulso(float t);
    /// O cursor de um menu, 't' segundos depois de chegar numa opcao: a quantos pixels (de kPixel) do lugar
    /// ele esta. Chega de fora em tres quadros, e depois vai e volta um pixel.
    int FolgaDoCursor(float t);

    // ---- A entrada ----

    /// Os cartoes entram um depois do outro: o primeiro parte em kAtrasoDaEntrada (a tela ainda se
    /// revela, Transicao.h), e cada um kEntreEntradas depois do anterior.
    constexpr float kAtrasoDaEntrada = 0.12f;
    constexpr float kEntreEntradas = 0.08f;
    constexpr float kDuracaoDaEntrada = 0.26f;
    /// O andamento da entrada do cartao 'k' (0, 1, 2...), 't' segundos depois de a tela abrir: 0
    /// antes de partir, 1 no lugar.
    float Entrada(float t, int k);
    /// De quantos pixels de baixo o cartao vem, com a entrada em 'andamento' (Estalo).
    constexpr float kDescida = 48.0f;
    float DeslocamentoDaEntrada(float andamento);

    // ---- A trilha da faixa do Modo Semestre ----

    /// As provas em miniatura acendem uma a cada kEntrePassos, ficam todas acesas por kTrilhaAcesa, e
    /// apagam juntas em kTrilhaApaga. Depois, de novo.
    constexpr float kEntrePassos = 0.32f;
    constexpr float kTrilhaAcesa = 1.4f;
    constexpr float kTrilhaApaga = 0.5f;
    /// Quanto dura uma volta com 'quantos' passos.
    float VoltaDaTrilha(int quantos);
    /// Um passo da trilha: quanto esta aceso (0 a 1), e o estalo de quem acabou de acender (1 no
    /// instante em que acende, 0 pouco depois).
    struct Passo {
        float aceso = 0.0f;
        float estalo = 0.0f;
    };
    Passo PassoDaTrilha(float t, int k, int quantos);

    /// O reflexo que atravessa a faixa a cada kEntreReflexos: onde ele esta, de 0 (a beirada
    /// esquerda) a 1 (a direita). Negativo entre um e outro: sem reflexo agora.
    constexpr float kEntreReflexos = 3.6f;
    constexpr float kDuracaoDoReflexo = 0.9f;
    float Reflexo(float t);

    // ---- A carta do aprendizado ----

    /// As cartas chegam de costas, uma kEntreCartas depois da outra, e viram no caminho: na primeira
    /// metade o verso estreita, na segunda a frente abre.
    constexpr float kEntreCartas = 0.13f;
    constexpr float kDuracaoDaVirada = 0.46f;
    /// O andamento (0 a 1) da carta 'k', 't' segundos depois de a tela abrir.
    float AndamentoDaVirada(float t, int k);
    struct Virada {
        bool frente = false;
        float largura = 1.0f;   ///< a da carta, de 0 (de lado) a 1
        float descida = 0.0f;   ///< de quantos pixels de baixo ela ainda vem
    };
    Virada ViradaEm(float andamento);

    /// Escolhida uma, as outras se desfazem em blocos (0 a 1), e ela fica em destaque ate voar para o
    /// caderno do aluno. O voo parte devagar e chega kPousado antes do fim do anuncio de 'anuncio'
    /// segundos: o caderno mostra o que entrou antes de a tela trocar.
    constexpr float kDesfaz = 0.32f;
    float Desfeita(float desdeAEscolha);
    constexpr float kVoo = 0.42f;
    constexpr float kPousado = 0.16f;
    float Voo(float desdeAEscolha, float anuncio);
    /// O tamanho da carta no voo: de 1 ao que cabe na linha do caderno.
    constexpr float kEscalaNoCaderno = 0.08f;
    float EscalaNoVoo(float voo);

    /// As ondas de quem fechou um combo ou uma conexao: kOndas molduras que abrem em volta da carta,
    /// uma atras da outra. 'folga' e quanto a onda ja se afastou da carta (px).
    constexpr int kOndas = 3;
    constexpr float kVidaDaOnda = 0.8f;
    constexpr float kEntreOndas = 0.18f;
    constexpr float kAlcanceDaOnda = 190.0f;
    struct Onda {
        float folga = 0.0f;
        float opacidade = 0.0f;   ///< 0: ela ainda nao saiu, ou ja sumiu
    };
    Onda OndaDaCarta(float desdeAEscolha, int k);

    /// Em dupla cada aluno tem metade da tela, e nela so cabe uma carta inteira: a do cursor. As outras
    /// ficam encolhidas ao lado dela, na mesma ordem. O cursor passa de uma para outra e a fila nao muda de
    /// largura: o que uma cresce, a outra encolhe.
    constexpr float kEncolhida = 0.4f;
    constexpr float kVaoDaFila = 8.0f;
    struct NaFila {
        float x = 0.0f;        ///< o meio da carta, contado do meio da fila (px)
        float escala = 1.0f;
    };
    /// Uma por foco (0 a 1, Andar), com a carta inteira medindo 'largura'.
    std::vector<NaFila> Fila(const std::vector<float>& focos, float largura);
}

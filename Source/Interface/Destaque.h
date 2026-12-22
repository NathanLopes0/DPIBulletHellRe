//
// O movimento das telas de escolha: o foco, a entrada dos cartoes e a trilha das seis provas.
//

#pragma once

/// Como um cartao das telas de escolha se mexe: cresce e pulsa em foco, entra em fila quando a tela
/// abre, e, na faixa do Modo Semestre, as provas em miniatura acendem uma a uma. Tudo e funcao do
/// tempo, e nada segura o botao: quem ja sabe o que quer confirma no primeiro quadro, com a tela
/// ainda se mexendo. Puro: so numeros. Quem desenha sao o DrawCartaoComponent e o
/// DrawTrilhaDoSemestreComponent.
namespace Destaque {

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
    constexpr int kCresce = 7;
    /// A moldura em foco pulsa: de 0 a 1 e de volta, uma vez a cada kPulso segundos.
    constexpr float kPulso = 1.6f;
    float Pulso(float t);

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
    constexpr float kDescida = 46.0f;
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
}
